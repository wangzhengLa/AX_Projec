
#define _W_SS_ENABLE_FLV_   (0)

#include "w_ss_media.h"
#include "w_ss_audio.h"
#include "w_ss_video.h"
#include "w_ss_queue.h"
#include "w_ss_frame_queue.h"
#include "w_log.h"
#include "ax_sys_api.h"
#include "ax_venc_api.h"       // 如果需要直接调用底层 VENC
#include "ax_vin_api.h"         // 如果需要直接调用底层 VI
#include "ax_isp_api.h"        // 如果需要直接调用底层 ISP
#include "ax_ivps_api.h"
#include "ax_ives_api.h"
#include "common_venc.h"
#include "ax_comm_aio.h"
#include "AXRtspWrapper.h"
#include "w_conf.h"
#include "w_conf_comm.h"


// #include "mi_ai.h"
// #include "mi_venc_datatype.h"
// #include "mi_common_datatype.h"
// #include "mi_ai_datatype.h"
// #include "ss_rtsp_c_wrapper.h"
#include <functional>
#if _W_SS_ENABLE_FLV_
#include "flv-reader.h"
#include "flv-writer.h"
#include "flv-demuxer.h"
#include "flv-muxer.h"
#include "flv-proto.h"
#include "mpeg4-avc.h"
#include "mpeg4-hevc.h"
#include <assert.h>
#include <map>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <iostream>

#include "hv/hv.h"
#include "hv/HttpServer.h"
#include "hv/hthread.h"
#include "hv/hasync.h"     // import hv::async
#include "hv/requests.h"   // import requests::async
#endif

#include <errno.h>



typedef struct W_SS_AudioStreamInfo_st
{
    AX_AUDIO_SOUND_MODE_E    enSoundMode;
    AX_AUDIO_SAMPLE_RATE_E   enSampleRate;
    unsigned char           sample_width;
    W_S32                   s32EnFormat;
}W_SS_AudioStreamInfo_t;

typedef struct W_SS_VideoStreamInfo_st
{
    AX_PAYLOAD_TYPE_E       eType;
    VENC_CHN                VencChn;
    AX_U32                  u32Width;
    AX_U32                  u32Height;
    AX_U32                  u32FrameRate;
}W_SS_VideoStreamInfo_t;



W_ST_VidEncCfg g_pStMainCfg;
W_ST_VidEncCfg g_pStSubCfg;
W_ST_AudEncCfg g_pStACfg;
W_BOOL			g_rtspNeedRestart=W_FALSE;
W_SS_RtspSrvInfo_t g_rtspHandler;


static W_SS_RtspInfo_t g_stRtspInfo[2];
extern W_BOOL W_SS_Video_FrameConsume(size_t cid, W_S32 s32VideoChn, std::function<void(FramePacketPtr&)> callback);
extern W_BOOL W_SS_Audio_FrameConsume(size_t cid, W_S32 s32Chn, std::function<void(FramePacketPtr&)> callback);
extern AX_S32 SampleRtspInit(AX_S32 nChnNum);



extern SAMPLE_EXTERN_PARAM_T gExternParam; 

static W_BOOL W_SS_Media_LoadUserPasswd()
{
    char acUserName[sizeof(g_rtspHandler.acUserName)] = {0};
    char acPassword[sizeof(g_rtspHandler.acPassword)] = {0};

    if (OVO_CONF_OK != OVOConfReadStrFromFile((char *)WDZWEB_CONF_FILE, WDZWEB_SEG_ACCOUNT,
            WDZWEB_KEY_USER, acUserName, sizeof(acUserName))) {
        W_LOGW("read RTSP username from %s failed.\n", WDZWEB_CONF_FILE);
        return W_FALSE;
    }

    if (OVO_CONF_OK != OVOConfReadStrFromFile((char *)WDZWEB_CONF_FILE, WDZWEB_SEG_ACCOUNT,
            WDZWEB_KEY_PASSWORD, acPassword, sizeof(acPassword))) {
        W_LOGW("read RTSP password from %s failed.\n", WDZWEB_CONF_FILE);
        return W_FALSE;
    }

    memset(g_rtspHandler.acUserName, 0, sizeof(g_rtspHandler.acUserName));
    memset(g_rtspHandler.acPassword, 0, sizeof(g_rtspHandler.acPassword));
    strncpy(g_rtspHandler.acUserName, acUserName, sizeof(g_rtspHandler.acUserName) - 1);
    strncpy(g_rtspHandler.acPassword, acPassword, sizeof(g_rtspHandler.acPassword) - 1);

    return W_TRUE;
}
static void *W_SS_Rtsp_AudioReadStream(void *args)
{
    W_SS_RtspInfo_t *pstRtspInfo = (W_SS_RtspInfo_t *)args;
    char acThreadName[64]={0};
    snprintf(acThreadName, sizeof(acThreadName)-1, "RTSP_A_%p", pstRtspInfo);
    pthread_setname_np(pthread_self(), acThreadName);
    while (!pstRtspInfo->bAudioThreadExit)
    {
        pstRtspInfo->audioBeatCntNow++;
        if(gExternParam.pRtspHandle!=nullptr)
        {
            W_SS_Audio_FrameConsume(pstRtspInfo->audioCid, pstRtspInfo->Chn, [pstRtspInfo](FramePacketPtr &sptrFrame) {
                if(sptrFrame != nullptr)
                {
                    AX_U64 nPts = sptrFrame->stamp.tv_sec * 1000000ULL + sptrFrame->stamp.tv_usec;
                    AX_Rtsp_SendAudio(gExternParam.pRtspHandle, 
                                     pstRtspInfo->streamIndex, 
                                     (AX_U8*)sptrFrame->data, 
                                     sptrFrame->size, 
                                     nPts);
                }
            });
            usleep(2*1000);
        }
    }
    W_LOGI("rtsp audio thread exit, stream=%d.\n", pstRtspInfo->streamIndex);
    W_LOGI("exit.\n");
    pthread_exit(NULL);
}


static void *W_SS_Rtsp_VideoReadStream(void *args)
{
    W_SS_RtspInfo_t *pstRtspInfo = (W_SS_RtspInfo_t *)args;

    while (!pstRtspInfo->bVideoThreadExit)
    {
        pstRtspInfo->videoBeatCntNow++;

        if (gExternParam.pRtspHandle == nullptr) {
            usleep(50 * 1000);
            continue;
        }
        W_SS_Video_FrameConsume(
            pstRtspInfo->videoCid,
            pstRtspInfo->videoChn,
            [pstRtspInfo](FramePacketPtr &sptrFrame) {
                if (!sptrFrame || !sptrFrame->data || sptrFrame->size <= 0) {
                    return;
                }

                AX_U64 pts =
                    (AX_U64)sptrFrame->stamp.tv_sec * 1000000ULL +
                    (AX_U64)sptrFrame->stamp.tv_usec;

                AX_Rtsp_SendNalu(
                    gExternParam.pRtspHandle,
                    pstRtspInfo->streamIndex,
                    (AX_U8 *)sptrFrame->data,
                    sptrFrame->size,
                    pts,
                    sptrFrame->bIFrame);
            });

        usleep(1 * 1000);
    }

    return NULL;
}



static W_BOOL W_SS_Rtsp_Start(W_ST_VidEncCfg *pStMainCfg, W_ST_VidEncCfg *pStSubCfg, W_ST_AudEncCfg *pStACfg)
{
    memset(&g_stRtspInfo, 0, sizeof(g_stRtspInfo));
    memcpy(&g_pStMainCfg, pStMainCfg, sizeof(W_ST_VidEncCfg));
    memcpy(&g_pStSubCfg, pStSubCfg, sizeof(W_ST_VidEncCfg));
    memcpy(&g_pStACfg, pStACfg, sizeof(W_ST_AudEncCfg));

    if (gExternParam.bEnable && gExternParam.pRtspHandle == NULL) {
        AX_S32 s32Ret = SampleRtspInit(2);
        if (s32Ret != 0) {
            W_LOGE("SampleRtspInit fail, ret:0x%x\n", s32Ret);
            return W_FALSE;
        }
    }

    for (int i = 0; i < 2; i++)
    {
        g_stRtspInfo[i].streamIndex = i;
        g_stRtspInfo[i].Chn = 0;
        g_stRtspInfo[i].videoChn = i;
        g_stRtspInfo[i].audioCid = (size_t)-1;
        g_stRtspInfo[i].videoCid = (size_t)-1;
    }

    for(int i=0;i<2;i++){
         g_stRtspInfo[i].audioCid = W_SS_Audio_Subscribe(g_stRtspInfo[i].Chn);
        if ((long long)g_stRtspInfo[i].audioCid < 0) {
            W_LOGE("audio subscribe failed, stream=%d\n", i);
        }

        g_stRtspInfo[i].videoCid = W_SS_Video_Subscribe(g_stRtspInfo[i].videoChn);
        if ((long long)g_stRtspInfo[i].videoCid < 0) {
            W_LOGE("video subscribe failed, stream=%d\n", i);
        }

        g_stRtspInfo[i].bAudioThreadExit = AX_FALSE;
        if (pthread_create(&g_stRtspInfo[i].audioTid, NULL,
                           W_SS_Rtsp_AudioReadStream, &g_stRtspInfo[i]) != 0) {
            W_LOGE("create audio thread failed, stream=%d\n", i);
        }
        g_stRtspInfo[i].bAudioStarted = AX_TRUE;

        g_stRtspInfo[i].bVideoThreadExit = AX_FALSE;
        if (pthread_create(&g_stRtspInfo[i].videoTid, NULL,
                           W_SS_Rtsp_VideoReadStream, &g_stRtspInfo[i]) != 0) {
            W_LOGE("create video thread failed, stream=%d\n", i);
        }
        g_stRtspInfo[i].bVideoStarted = AX_TRUE;
    }
    return W_TRUE;

}

static W_BOOL W_SS_Rtsp_Stop()
{
    for (int i = 0; i < 2; i++)
    {
        if (g_stRtspInfo[i].bVideoStarted) {
            g_stRtspInfo[i].bVideoThreadExit = AX_TRUE;
            pthread_join(g_stRtspInfo[i].videoTid, NULL);
            W_SS_Video_Unsubscribe(g_stRtspInfo[i].videoCid, g_stRtspInfo[i].videoChn);
            g_stRtspInfo[i].videoCid = (size_t)-1;
            g_stRtspInfo[i].bVideoStarted = AX_FALSE;
        }

        if (g_stRtspInfo[i].bAudioStarted) {
            g_stRtspInfo[i].bAudioThreadExit = AX_TRUE;
            pthread_join(g_stRtspInfo[i].audioTid, NULL);
            W_SS_Audio_Unsubscribe(g_stRtspInfo[i].audioCid, g_stRtspInfo[i].Chn);
            g_stRtspInfo[i].audioCid = (size_t)-1;
            g_stRtspInfo[i].bAudioStarted = AX_FALSE;
        }

    }

    if (gExternParam.pRtspHandle) {
        AX_Rtsp_Stop(gExternParam.pRtspHandle);
        AX_Rtsp_Deinit(gExternParam.pRtspHandle);
        gExternParam.pRtspHandle = NULL;
    }
    W_LOGI("RTSP Server stopped and resources released.\n");
    return W_TRUE;
}

W_BOOL W_SS_Media_Start(W_ST_VidEncCfg *pStMainCfg, W_ST_VidEncCfg *pStSubCfg, W_ST_AudEncCfg *pStACfg)
{
    if(W_SS_Rtsp_Start(pStMainCfg, pStSubCfg, pStACfg) != W_TRUE)
    {
        W_LOGE("start rtsp server fail.\n");
        return W_FALSE;
    }

    return W_TRUE;
}

W_BOOL W_SS_Media_Stop()
{

    W_SS_Rtsp_Stop();

    return W_TRUE;
}

W_BOOL W_SS_Media_IsAlive()
{
    W_BOOL bRet = W_TRUE;

    for (int i = 0; i < 2; i++)
    {
        W_SS_RtspInfo_t *pstRtspInfo = &g_stRtspInfo[i];

        if (pstRtspInfo->bAudioStarted)
        {
            if (pstRtspInfo->audioBeatCntNow == pstRtspInfo->audioBeatCntPre) {
                W_LOGE("RTSP audio thread not alive, stream=%d\n", i);
                bRet = W_FALSE;
            }
            pstRtspInfo->audioBeatCntPre = pstRtspInfo->audioBeatCntNow;
        }

        if (pstRtspInfo->bVideoStarted)
        {
            if (pstRtspInfo->videoBeatCntNow == pstRtspInfo->videoBeatCntPre) {
                W_LOGE("RTSP video thread not alive, stream=%d\n", i);
                bRet = W_FALSE;
            }
            pstRtspInfo->videoBeatCntPre = pstRtspInfo->videoBeatCntNow;
        }
    }

    return bRet;
}

W_BOOL W_SS_Media_GetUserPasswd(char *user, size_t userSize, char *passwd, size_t passwdSize)
{
    if (!user || !passwd || userSize == 0 || passwdSize == 0) {
        return W_FALSE;
    }
    memset(user, 0, userSize);
    memset(passwd, 0, passwdSize);

    if (g_rtspHandler.acUserName[0] == '\0' || g_rtspHandler.acPassword[0] == '\0') {
        if (W_SS_Media_LoadUserPasswd() != W_TRUE) {
            return W_FALSE;
        }
    }

    strncpy(user, g_rtspHandler.acUserName, userSize - 1);
    strncpy(passwd, g_rtspHandler.acPassword, passwdSize - 1);
    return W_TRUE;
}
