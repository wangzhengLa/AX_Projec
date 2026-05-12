
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <pthread.h>
#include <signal.h>


extern "C"{
    #include "ax_ai_api.h"
    #include "ax_sys_api.h"
    #include "ax_base_type.h"
    #include "ax_audio_process.h"
    #include "ax_aenc_api.h"
}

// #include "AudioProcess.h"
// #include "mi_sys.h"
// #include "mi_ai.h"
// #include "ss_rtsp_c_wrapper.h"
// #include "st_common_audio.h"
// #include "st_common.h"

#include "w_ss.h"
#include "w_log.h"
#include "w_ss_audio.h"
#include "w_ss_queue.h"
#include "w_ss_frame_queue.h"
#include "w_ss_video.h"

typedef struct W_SS_Audio_State{
    W_S32                       audioBeatCntPre;
    W_S32                       audioBeatCntNow;
    W_S32                       audioDataFormat;
    W_S32                       audioSampleRate;
    W_S32                       audioSampleSize;
    W_BOOL                      audioDataExit;
    W_BOOL                      bEnableANR;     //是否开启降噪模式
    ProducerConsumer<FramePacketPtr> *pcQueue;
    AX_POOL                     audioPoolId;
    pthread_t                   audioDataPid;
    struct timeval              audioTimeStamp;
}W_SS_AUDIO_STATE_ST;

typedef struct W_SS_Audio_Anr_st{
    //char *              pcAnrWorkingBuffer;
    AX_VOID*          pVqeHandler;
    AX_AP_UPTALKVQE_ATTR_T stVqeAttr; // 保存创建时的属性配置
    unsigned int        sampleSize;
    AX_S32      eSampleRate;
}W_SS_AUDIO_ANR_STATE_ST;

W_SS_AUDIO_STATE_ST g_stAudioState;

// [0~100] => [-63.5 ~ 12, 0.5db/step], 实测 [-60 ~ 30]
static W_BOOL volume2Gain(W_S32 volume, AX_S16 *pS16Gain)
{
    // [0~100] => [-60 ~ 30]
    W_BOOL bRet = W_FALSE;
    AX_S16 s16Gain;
    if( volume>=0 && volume <= 100)
    {
        s16Gain = volume - 60;
        bRet =  W_TRUE;
    }

    s16Gain = s16Gain>30 ? 30 : s16Gain;
    s16Gain = s16Gain<-60 ? -60 : s16Gain;
    *pS16Gain = s16Gain;

    return bRet;
}

#define SIGN_BIT    (0x80)      /* Sign bit for a A-law byte. */
#define QUANT_MASK  (0xf)       /* Quantization field mask. */
#define NSEGS       (8)     /* Number of A-law segments. */
#define SEG_SHIFT   (4)     /* Left shift for segment number. */
#define SEG_MASK    (0x70)      /* Segment field mask. */
#define BIAS        (0x84)      /* Bias for linear code. */
#define CLIP        (8159)
extern SAMPLE_EXTERN_PARAM_T gExternParam; 

static short seg_aend[8] = {0x1F, 0x3F, 0x7F, 0xFF,
			    0x1FF, 0x3FF, 0x7FF, 0xFFF};
static short seg_uend[8] = {0x3F, 0x7F, 0xFF, 0x1FF,
			    0x3FF, 0x7FF, 0xFFF, 0x1FFF};


static unsigned int gChannels = 2;
static unsigned int gEncodeRate = 16000;
static unsigned int gBits = 16;
static AX_AI_LAYOUT_MODE_E gLayoutMode = AX_AI_INTERNAL_MIC_NULL;
static unsigned int gPeriodSize = 160;
static unsigned int gPeriodCount = 8;
static AX_S32 gVqeSampleRate = 16000;
static AX_S32 gVqeFrameSample = 160;
static AX_S16 gMsInSndCardBuf = 0;
static int gResample = 0;
static AX_F64 gVqeVolume = 1.0;
AENC_CHN aeChn = 0; // 默认使用通道 0

static AX_AEC_CONFIG_T gAecCfg = {
    .enAecMode = AX_AEC_MODE_DISABLE,
};
static AX_NS_CONFIG_T gNsCfg = {
    .bNsEnable = AX_TRUE,
    .enAggressivenessLevel = AX_AGGRESSIVENESS_LEVEL_HIGH,
};
static AX_AGC_CONFIG_T gAgcCfg = {
    .bAgcEnable = AX_TRUE,
    .enAgcMode = AX_AGC_MODE_FIXED_DIGITAL,
    .s16TargetLevel = -3,
    .s16Gain = 9,
};
static AX_VAD_CONFIG_T gVadCfg = {
    .bVadEnable = AX_FALSE,
    .u32VadLevel = 2,
};

AX_POOL PoolId=AX_INVALID_POOLID;
int BitsToFormat(unsigned int bits, AX_AUDIO_BIT_WIDTH_E* format)
{
    switch (bits) {
    case 32:
        *format = AX_AUDIO_BIT_WIDTH_32;
        break;
    case 24:
        *format = AX_AUDIO_BIT_WIDTH_24;
        break;
    case 16:
        *format = AX_AUDIO_BIT_WIDTH_16;
        break;
    default:
        fprintf(stderr, "%u bits is not supported.\n", bits);
        return -1;
    }

    return 0;
}
int IsUpTalkVqeEnabled(const AX_AP_UPTALKVQE_ATTR_T *pstVqeAttr)
{
    int ret = ((pstVqeAttr->stAecCfg.enAecMode != AX_AEC_MODE_DISABLE) ||
        (pstVqeAttr->stNsCfg.bNsEnable != AX_FALSE) ||
        (pstVqeAttr->stAgcCfg.bAgcEnable != AX_FALSE) ||
        (pstVqeAttr->stVadCfg.bVadEnable != AX_FALSE));

    return ret;
}

static W_BOOL W_AudioSampleRateToAx(W_S32 sampleRate, AX_AUDIO_SAMPLE_RATE_E *penSampleRate, AX_S32 *pActualSampleRate)
{
    if (!penSampleRate || !pActualSampleRate) {
        return W_FALSE;
    }

    switch (sampleRate) {
    case W_IPCSS_AU_SAMPERATE_8000:
    case 8000:
        *penSampleRate = AX_AUDIO_SAMPLE_RATE_8000;
        *pActualSampleRate = 8000;
        return W_TRUE;
    case W_IPCSS_AU_SAMPERATE_16000:
    case 16000:
        *penSampleRate = AX_AUDIO_SAMPLE_RATE_16000;
        *pActualSampleRate = 16000;
        return W_TRUE;
    case W_IPCSS_AU_SAMPERATE_32000:
    case 32000:
        *penSampleRate = AX_AUDIO_SAMPLE_RATE_32000;
        *pActualSampleRate = 32000;
        return W_TRUE;
    case W_IPCSS_AU_SAMPERATE_48000:
    case 48000:
        *penSampleRate = AX_AUDIO_SAMPLE_RATE_48000;
        *pActualSampleRate = 48000;
        return W_TRUE;
    default:
        W_LOGE("unsupported sampleRate param: %d\n", sampleRate);
        return W_FALSE;
    }
}

static void *AencRecvThread(void *arg){
    AX_S32 ret;
    char acThreadName[32];
    W_SS_AUDIO_STATE_ST *pstAudioState = (W_SS_AUDIO_STATE_ST *)&g_stAudioState;
    snprintf(acThreadName, sizeof(acThreadName), "AX_AencRead_%d", aeChn);
    pthread_setname_np(pthread_self(), acThreadName);
    

    
    while(g_stAudioState.audioDataExit!= W_TRUE){
        pstAudioState->audioBeatCntNow++;
        AX_AUDIO_STREAM_T pstStream;
        ret = AX_AENC_GetStream(aeChn, &pstStream, -1);
        if (ret) {
            W_LOGE("AX_AENC_GetStream audio_failed: %x\n", ret);
            break;
        }

        if (pstAudioState->pcQueue->subscribe_is_empty())
        {
            W_LOGD("AudioEncoder Stream_Task%d subscribe_is_empty.\n", aeChn);
            AX_AENC_ReleaseStream(aeChn, &pstStream);
            continue;
        }
        w_frame_packet *frame_packet = new w_frame_packet;
        frame_packet->size =  pstStream.u32Len;
        frame_packet->data = (char *)malloc(pstStream.u32Len); //s16_le,每个采样点两个字节, 编码后一个字节
        if(frame_packet->data)
        {
             // 拷贝码流数据
            memcpy(frame_packet->data, pstStream.pStream, pstStream.u32Len);
                
            // 转换硬件微秒时间戳到 timeval
            frame_packet->stamp.tv_sec = pstStream.u64TimeStamp / 1000000ULL;
            frame_packet->stamp.tv_usec = pstStream.u64TimeStamp % 1000000ULL;

            // 4. 构造智能指针入队 (使用 Lambda 自动释放内存)
            FramePacketPtr sptrFrame(frame_packet, [](w_frame_packet *p) {
                if (p) {
                    if (p->data) free(p->data);
                    delete p;
                }
            });
                // --- 生产数据 ---
            pstAudioState->pcQueue->produce(sptrFrame);
        }else{
            W_LOGE("malloc for audio frame data failed!\n");
            delete frame_packet;
        }
        ret=AX_AENC_ReleaseStream(aeChn, &pstStream);
        if (AX_SUCCESS != ret) {
            W_LOGE("CHN[%d] AX_AENC_ReleaseStream failed!", aeChn);
        }
    }
    W_LOGI("Aenc exit.\n");
    pstAudioState->pcQueue->shutdown();
    delete pstAudioState->pcQueue;
    pstAudioState->pcQueue = nullptr;
}
W_S32 W_SS_Audio_Start(W_S32 encType, W_S32 sampleRate, W_S32 encVolume){
    int ret = 0;
    unsigned int card = W_SS_AENC_DEV_ID;
    unsigned int device = W_SS_AENC_CHN_GRP_ID;
    AX_AUDIO_BIT_WIDTH_E format;
    AX_AUDIO_SAMPLE_RATE_E enSampleRate;
    AX_S32 s32ActualSampleRate = 0;

    if (!W_AudioSampleRateToAx(sampleRate, &enSampleRate, &s32ActualSampleRate)) {
        return W_FAIL;
    }

    if(gBits!=16){
        W_LOGE("%u bits is not supported.\n", gBits);
        return -1;
    }
    if (BitsToFormat(gBits, &format))
        return -1;

    gPeriodSize = s32ActualSampleRate / 100;
    gVqeSampleRate = s32ActualSampleRate;
    gVqeFrameSample = gPeriodSize;
    gVqeVolume = (AX_F64)encVolume / 100.0;

    ret=AX_SYS_Init();
    if(ret!=AX_SUCCESS){
        W_LOGE("AX_SYS_Init audio_failed! Error Code:0x%X\n", ret);
    }
    AX_POOL_CONFIG_T stPoolConfig;
    memset(&stPoolConfig, 0, sizeof(AX_POOL_CONFIG_T));
    stPoolConfig.AlignSize = 64;
    stPoolConfig.MetaSize = 128;
    stPoolConfig.BlkSize = 15360;  /*FAAC, double mic need 8192 (1024*4*2rx) */
    stPoolConfig.BlkCnt = 33;
    stPoolConfig.IsMergeMode = AX_FALSE;
    stPoolConfig.CacheMode = AX_POOL_CACHE_MODE_NONCACHE;
    strcpy((char *)stPoolConfig.PartitionName, "anonymous");
    PoolId = AX_POOL_CreatePool(&stPoolConfig);
    if (PoolId == AX_INVALID_POOLID) {
        W_LOGE("AX_POOL_CreatePool audio_failed!\n");
    }

    AX_MOD_INFO_T Ai_Mod = {AX_ID_AI, card, device};
    AX_MOD_INFO_T Aenc_Mod = {AX_ID_AENC, 0, 0};
    ret = AX_SYS_Link(&Ai_Mod, &Aenc_Mod);
    if (ret) {
        W_LOGE("AX_SYS_Link audio_failed! Error Code:0x%X\n", ret);
    }
    ret = AX_AI_Init();
    if (ret) {
        W_LOGE("AX_AI_Init audio_failed! Error Code:0x%X\n", ret);
    }
    AX_AI_ATTR_T stAttr;
    stAttr.enBitwidth = format;
    stAttr.enLinkMode = AX_LINK_MODE;
    stAttr.enSamplerate = enSampleRate;
    stAttr.enLayoutMode = gLayoutMode;
    stAttr.U32Depth = 30;
    stAttr.u32PeriodSize = gPeriodSize;
    stAttr.u32PeriodCount = gPeriodCount;
    stAttr.u32ChnCnt = gChannels;
    ret = AX_AI_SetPubAttr(card,device,&stAttr);
    if(ret){
        W_LOGE("AX_AI_SetPubAttr audio_failed! ret = %x\n", ret);
    }
    ret = AX_AI_AttachPool(card,device,PoolId);
    if(ret){
        W_LOGE("AX_AI_AttachPool audio_failed! ret = %x", ret);
    }
     gEncodeRate = stAttr.enSamplerate;
    AX_AP_UPTALKVQE_ATTR_T stVqeAttr;
    memset(&stVqeAttr, 0, sizeof(stVqeAttr));
    stVqeAttr.s32SampleRate = gVqeSampleRate;
    stVqeAttr.u32FrameSamples = gVqeFrameSample;
    memcpy(&stVqeAttr.stNsCfg, &gNsCfg, sizeof(AX_NS_CONFIG_T));
    memcpy(&stVqeAttr.stAgcCfg, &gAgcCfg, sizeof(AX_AGC_CONFIG_T));
    memcpy(&stVqeAttr.stAecCfg, &gAecCfg, sizeof(AX_AEC_CONFIG_T));
    memcpy(&stVqeAttr.stVadCfg, &gVadCfg, sizeof(AX_VAD_CONFIG_T));
    if (IsUpTalkVqeEnabled(&stVqeAttr)) {
        ret = AX_AI_SetUpTalkVqeAttr(card,device, &stVqeAttr);
        if(ret){
            W_LOGE("AX_AI_SetUpTalkVqeAttr audio_failed! ret = %x \n",ret);

        }
        gEncodeRate = stVqeAttr.s32SampleRate;
    }

    ret = AX_AI_EnableDev(card,device);
    if(ret){
        W_LOGE("AX_AI_EnableDev audio_failed! ret = %x", ret);
    }

    if (gResample) {
        AX_AUDIO_SAMPLE_RATE_E enOutSampleRate = AX_AUDIO_SAMPLE_RATE_32000;
        ret = AX_AI_EnableResample(card, device, enOutSampleRate);
        if(ret){
            W_LOGE("AX_AI_EnableResample audio_failed! ret = %x,\n",ret);

        }
        gEncodeRate = enOutSampleRate;
    }

    ret = AX_AI_SetVqeVolume(card, device, gVqeVolume);
    if(ret){
        W_LOGE("AX_AI_SetVqeVolume audio_failed! ret = %x\n", ret);
    }

    ret = AX_AENC_Init();
    if (ret) {
        W_LOGE("AX_AENC_Init audio_failed: %x\n", ret);
    }
      // 1. 配置 AENC 通道属性 (G.711a)

    // 2. 创建编码通道
    AX_AENC_CHN_ATTR_T stAencAttr;
    memset(&stAencAttr, 0, sizeof(stAencAttr));
    stAencAttr.enType = (AX_PAYLOAD_TYPE_E)encType;
    stAencAttr.u32BufSize = 8;
    stAencAttr.enLinkMode = AX_LINK_MODE;
    stAencAttr.u32PtNumPerFrm = gPeriodSize;
    stAencAttr.pValue = NULL;
    ret = AX_AENC_CreateChn(aeChn, &stAencAttr);
    if (ret) {
        W_LOGE("AX_AENC_CreateChn audio_failed: %x\n", ret);
        return -1;
    }
    g_stAudioState.audioDataExit=W_FALSE;
    g_stAudioState.audioBeatCntNow = 0;
    g_stAudioState.audioBeatCntPre = 0;

    g_stAudioState.audioDataFormat = encType;
    g_stAudioState.audioSampleRate = s32ActualSampleRate;
    g_stAudioState.audioSampleSize = gBits;

    g_stAudioState.pcQueue = new ProducerConsumer<FramePacketPtr>;
    if (nullptr == g_stAudioState.pcQueue)
    {
        W_LOGE("new ProducerConsumer fail\n");
        return NULL;
    }
    if(pthread_create(&g_stAudioState.audioDataPid, NULL, AencRecvThread, NULL) != 0)
    {
        W_LOGE("W_SS_Audio_ReadStream fail.\n");
        W_SS_Audio_Stop();
        return W_FAIL;
    }
    W_LOGI("AX Audio Start Success, encType:%d sampleRate:%d volume:%d\n", encType, s32ActualSampleRate, encVolume);
    return W_SUCC;
}


W_BOOL W_SS_Audio_FrameConsume(size_t cid, W_S32 s32Chn, std::function<void(FramePacketPtr&)> callback)
{
    W_SS_AUDIO_STATE_ST *pstAudioState = (W_SS_AUDIO_STATE_ST *)&g_stAudioState;

    if (nullptr == pstAudioState->pcQueue)
    {
        W_LOGE("Audio_Task%d no ProducerConsumer Queue\n", s32Chn);
        return W_FALSE;
    }

    /* 消费 */
    FramePacketPtr sptrFrame = pstAudioState->pcQueue->consume(cid, callback);
    if (nullptr ==  sptrFrame)
    {
        W_LOGE("Audio_Task%d consume fail\n", s32Chn);
        return W_FALSE;
    }

    return W_TRUE;
}

size_t W_SS_Audio_Subscribe(W_S32 s32Chn)
{
    W_SS_AUDIO_STATE_ST *pstAudioState = (W_SS_AUDIO_STATE_ST *)&g_stAudioState;

    if (nullptr == pstAudioState->pcQueue)
    {
        W_LOGE("Stream_Task%d no ProducerConsumer Queue\n", s32Chn);
        return -1;
    }

    /* 订阅 */
    return pstAudioState->pcQueue->subscribe();
}

W_VOID W_SS_Audio_Unsubscribe(size_t cid, W_S32 s32Chn)
{
    W_SS_AUDIO_STATE_ST *pstAudioState = (W_SS_AUDIO_STATE_ST *)&g_stAudioState;

    if (nullptr == pstAudioState->pcQueue)
    {
        W_LOGE("Stream_Task%d no ProducerConsumer Queue\n", s32Chn);
        return;
    }

    /* 取消订阅 */
    pstAudioState->pcQueue->unsubscribe(cid);
}

W_S32 W_SS_Audio_Stop(void)
{
    AX_S32 ret;
    g_stAudioState.audioDataExit = W_TRUE;
    pthread_join(g_stAudioState.audioDataPid, NULL);
    // 2. 断开 AI 和 AENC 的 Link 关系
    // 必须使用与 Start 时完全一致的 ModID
    AX_MOD_INFO_T Ai_Mod = {AX_ID_AI, W_SS_AENC_DEV_ID, W_SS_AENC_CHN_GRP_ID};
    AX_MOD_INFO_T Aenc_Mod = {AX_ID_AENC, 0, 0}; // 假设 aeChn 为 0
    ret = AX_SYS_UnLink(&Ai_Mod, &Aenc_Mod);
    if (ret) {
        W_LOGE("AX_SYS_UnLink audio_failed! ret = %x\n", ret);
    }

    // 3. 销毁 AENC 通道并反初始化
    // 注意：aeChn 建议也保存到全局变量中
    ret = AX_AENC_DestroyChn(0); 
    if (ret) {
        W_LOGE("AX_AENC_DestroyChn failed! ret = %x\n", ret);
    }
    AX_AENC_DeInit();

    // 4. 停止 AI 设备并反初始化
    AX_AI_DisableDev(W_SS_AENC_DEV_ID, W_SS_AENC_CHN_GRP_ID);
    
    // 5. 解绑内存池并销毁
    // PoolId 必须在 Start 时保存到全局变量 g_stAxAudioCtx.PoolId
    ret = AX_AI_DetachPool(W_SS_AENC_DEV_ID, W_SS_AENC_CHN_GRP_ID);
    if (ret) {
        W_LOGE("AX_AI_DetachPool failed! ret = %x\n", ret);
    }
    
    if (PoolId != AX_INVALID_POOLID) {
        AX_POOL_DestroyPool(PoolId);
        PoolId = AX_INVALID_POOLID;
    }

    AX_AI_DeInit();
    W_LOGI("W_SS_Audio_Stop exit succ.\n");
    return W_SUCC;
}


W_BOOL W_SS_Audio_IsAlive()
{
    if (g_stAudioState.audioBeatCntNow == g_stAudioState.audioBeatCntPre) {
        W_LOGE("audioPre:%d, audioNow:%d\n",
            g_stAudioState.audioBeatCntPre, g_stAudioState.audioBeatCntNow);
        return W_FALSE;
    }

    g_stAudioState.audioBeatCntPre = g_stAudioState.audioBeatCntNow;

    return W_TRUE;
}