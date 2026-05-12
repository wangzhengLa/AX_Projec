
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>

#include <fstream>
#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <iostream>


#include "osd_server.h"
#include "w_log.h"
#include "w_sys.h"
#include "w_ss_cfg.h"
#include "w_ss_isp.h"
#include "w_ss_video.h"
#include "w_ss_media.h"
#include "w_ss_queue.h"
#include "w_ss_frame_queue.h"
#include "w_queue.h"
#include "json.hpp"
// #include "hv/hloop.h"
// #include "hv/hbase.h"
// #include "hv/hsocket.h"
#include "ax_sys_api.h"
#include "ax_venc_api.h"
#include "ax_ivps_api.h"
#include "ax_vin_api.h"
#include "ax_isp_api.h"
#include "ax_ives_api.h"
#include "comm_venc.h"
#include "comm/common_vin.h"
#include "comm/common_sys.h"
#include "comm/common_cam.h"
#include "comm/common_isp.h"
#include "comm/common_nt.h"
#define MAIN_STREAM_WIDTH  2560
#define MAIN_STREAM_HEIGHT 1440
#define SUB_STREAM_WIDTH   1280
#define SUB_STREAM_HEIGHT  720
#define ENABLE_SUB_STREAM  (1)
#define ENABLE_VENC_JPEG  (1)
#define SNR_VIF_FPS  (30)
#define DST_FPS  (25)
#define JPEG_FPS  (1)

#define SCL_PORT_FOR_JPEG (1)
#define JPEG_IVPS_GRP (0)
#define JPEG_IVPS_CHN (2)
#define W_MAX_JPEG_FILE_SIZE        (2*1024*1024)


#define ENABLE_SS_MD        (0)

#define W_VENC_CVBR_SHORT_TERM_MAX_BITRATE_NUM          (1)
#define W_VENC_CVBR_SHORT_TERM_STATS_TIME               (60)    //秒, [1,120]
#define W_VENC_CVBR_LONG_TERM_STATS_TIME                (60)    //分钟, [1,1440]
#define W_VENC_CVBR_LONG_TERM_MAX_BITRATE_NUM           (1)
#define W_VENC_CVBR_LONG_TERM_MIN_BITRATE_DEN           (3)

#if ENABLE_SS_MD
#define MD_RESULT_QUEUE_CAP (16)
#define SCL_PORT_FOR_MD     (2)
#define MD_STREAM_WIDTH     (640)
#define MD_STREAM_HEIGHT    (360)
#define MD_CHN_NO           (0)
#define MD_IVPS_GRP         (0)
#define MD_IVPS_CHN         (3)
#define MD_REGION_MAX       (32)
#define MD_DRAW_RESULT      (0)
#define W_ONVIF_SRV_HOST    "/var/run/w_onvif_srv.sock"
#define W_ONVIF_SRV_PORT    -1
#endif
SAMPLE_EXTERN_PARAM_T gExternParam;
extern W_ST_AudEncCfg g_pStACfg;

static AX_U32 W_SS_RtspAudioSampleRate(W_S32 sampleRate)
{
    switch (sampleRate) {
    case W_IPCSS_AU_SAMPERATE_8000:
    case 8000:
        return 8000;
    case W_IPCSS_AU_SAMPERATE_16000:
    case 16000:
        return 16000;
    case W_IPCSS_AU_SAMPERATE_32000:
    case 32000:
        return 32000;
    case W_IPCSS_AU_SAMPERATE_48000:
    case 48000:
        return 48000;
    default:
        return 16000;
    }
}

static AX_PAYLOAD_TYPE_E W_SS_RtspAudioPayloadType(W_S32 encType)
{
    switch (encType) {
    case W_PT_G711A:
        return PT_G711A;
    case W_PT_G711U:
        return PT_G711U;
    case W_PT_G726:
        return PT_G726;
    case W_PT_AAC:
        return PT_AAC;
    case W_PT_AACLC:
        return PT_AACLC;
    default:
        W_LOGW("unsupported RTSP audio encType=%d, fallback to G711A\n", encType);
        return PT_G711A;
    }
}
static AX_PAYLOAD_TYPE_E W_SS_VideoPayloadType(W_S32 encType)
{
    switch (encType) {
    case W_PT_H265:
    case W_PT_H265_PLUS:
        return PT_H265;
    case W_PT_H264:
    default:
        return PT_H264;
    }
}
static AX_U8 W_SS_RtspAudioChannelCount(AX_PAYLOAD_TYPE_E eAudioPt)
{
    switch (eAudioPt) {
    case PT_AAC:
    case PT_AACLC:
        return 2;
    case PT_G711A:
    case PT_G711U:
    case PT_G726:
    default:
        return 1;
    }
}

typedef struct W_SS_Video_State{
    W_S32                       videoFrameRate;
    W_S32                       videoBeatCntPre;
    W_S32                       videoBeatCntNow;
    W_S32                       videoDataFormat;
    AX_S32                      videoDataVencChn;
    W_BOOL                      videoDataExit;
    ProducerConsumer<FramePacketPtr> *pcQueue;
    pthread_t                   videoDataPid;
    struct timeval              videoTimeStamp;
}W_SS_Video_STATE_ST;

typedef struct W_SS_Md_Rect{
    W_U32   u32X;
    W_U32   u32Y;
    W_U16   u16PicW;
    W_U16   u16PicH;
}W_SS_MD_RECT_ST;

typedef struct W_SS_Md_Rect_List_st
{
    W_SS_MD_RECT_ST *pstRect;
    int nRectNum;
} W_SS_MD_RECT_LIST_ST;

typedef struct W_SS_Md_State{
    W_S32                       mdProducerBeatCntPre;
    W_S32                       mdProducerBeatCntNow;
    W_S32                       mdConsumerBeatCntPre;
    W_S32                       mdConsumerBeatCntNow;
    AX_MD_CHN_ATTR_T            mdChnAttr;
    pthread_t                   mdProducerPid;
    pthread_t                   mdConsumerPid;
    W_BOOL                      mdExit;
    W_ST_AlarmCfg               mdAlarmCfg;
    pthread_mutex_t             mdMutex;
    Queue *                     pMdQueue;
}W_SS_MD_STATE_ST;

typedef struct W_SS_Jpeg_State{
    pthread_mutex_t             jpegMutex;
}W_SS_JPEG_STATE_ST;
static AX_BOOL g_bJpegVencChnInited = AX_FALSE;
static AX_BOOL g_bSnapshotPipelineReady = AX_FALSE;
static AX_BOOL g_bFirstSnapshotDone = AX_FALSE;
static AX_CAMERA_T gCams[MAX_CAMERAS] = {0};
SAMPLE_VIN_PARAM_T tVinParam = {
    CAM_SMARTSENS_SC4336P,
    COMMON_VIN_SENSOR,
    AX_SNS_LINEAR_MODE,
    LOAD_RAW_NONE,
    AX_FALSE,
    .nOutChnNum=4,
    .eDataFlowMode = AX_MOD_DATA_FLOW_SW_LOW_MEM,
};

static AX_IVPS_PIPELINE_ATTR_T gPipelineAttr = {
     .nOutChnNum = 4,
     .nOutFifoDepth = {0, 2, 2, 2, 2},
     .tFilter = {
         {
             /* group filter0 */
             {
                 .bEngage = AX_TRUE,
                 .eEngine = AX_IVPS_ENGINE_GDC,
                 .bCrop = AX_FALSE,
                 .nDstPicWidth = 2560,
                 .nDstPicHeight = 1440,
                 .nDstPicStride = 2560,
                 .eDstPicFormat = AX_FORMAT_YUV420_SEMIPLANAR,
             },
         },
         {
             /* channel 0 filter0 */
             {
                 .bEngage = AX_TRUE,
                 .eEngine = AX_IVPS_ENGINE_SCL,
                 .bCrop = AX_FALSE,
                 .nDstPicWidth = 2560,
                 .nDstPicHeight = 1440,
                 .nDstPicStride = 2560,
                 .eDstPicFormat = AX_FORMAT_YUV420_SEMIPLANAR,
             },
         },
         {
             /* channel 1 filter0 */
             {
                 .bEngage = AX_TRUE,
                 .eEngine = AX_IVPS_ENGINE_SCL,
                 .bCrop = AX_FALSE,
                 .tCropRect = {
                     .nX = 0,
                     .nY = 0,
                     .nW = 0,
                     .nH = 0,
                 },
                 .nDstPicWidth = 1280,
                 .nDstPicHeight = 720,
                 .nDstPicStride = 1280,
                 .eDstPicFormat = AX_FORMAT_YUV420_SEMIPLANAR,
                 .tCompressInfo = {
                     .enCompressMode = AX_COMPRESS_MODE_LOSSY,
                     .u32CompressLevel = 4,
                 },
             },
             /* channel 1 filter1 */
             {
                 .bEngage = AX_TRUE,
                 .eEngine = AX_IVPS_ENGINE_VGP,
                 .bCrop = AX_FALSE,
                 
                 .tCropRect = {
                     .nX = 0,
                     .nY = 0,
                     .nW = 0,
                     .nH = 0,
                 },
                 .nDstPicWidth = 1280,
                 .nDstPicHeight = 720,
                 .nDstPicStride = 1280,
                 .eDstPicFormat = AX_FORMAT_YUV420_SEMIPLANAR,
                 .tCompressInfo = {
                     .enCompressMode = AX_COMPRESS_MODE_LOSSY,
                     .u32CompressLevel = 4,
                 },
                 .bInplace = AX_TRUE,
             },
         },
         {
             /* channel 2 filter0 */
             {
                 .bEngage = AX_TRUE,
                 .eEngine = AX_IVPS_ENGINE_SCL,
                 .bCrop = AX_FALSE,
                 .tCropRect = {
                     .nX = 0,
                     .nY = 0,
                     .nW = 0,
                     .nH = 0,
                 },
                 .nDstPicWidth = 1280,
                 .nDstPicHeight = 720,
                 .nDstPicStride = 1280,
                 .eDstPicFormat = AX_FORMAT_YUV420_SEMIPLANAR,
                 .tCompressInfo = {
                     .enCompressMode = AX_COMPRESS_MODE_LOSSY,
                     .u32CompressLevel = 4,
                 },
             },
             /* channel 2 filter1 */
             {
                 .bEngage = AX_TRUE,
                 .eEngine = AX_IVPS_ENGINE_VGP,
                 .bCrop = AX_FALSE,
                 .tCropRect = {
                     .nX = 0,
                     .nY = 0,
                     .nW = 0,
                     .nH = 0,
                 },
                 .nDstPicWidth = 1280,
                 .nDstPicHeight = 720,
                 .nDstPicStride = 1280,
                 .eDstPicFormat = AX_FORMAT_YUV420_SEMIPLANAR,
                 .tCompressInfo = {
                     .enCompressMode = AX_COMPRESS_MODE_LOSSY,
                     .u32CompressLevel = 4,
                 },
                 .bInplace = AX_TRUE,
             },
         }, {
             /* channel 3 filter0 */
             {
                 .bEngage = AX_TRUE,
                 .eEngine = AX_IVPS_ENGINE_SCL,
                 .bCrop = AX_FALSE,
                 .tCropRect = {
                     .nX = 0,
                     .nY = 0,
                     .nW = 0,
                     .nH = 0,
                 },
                 .nDstPicWidth = 640,
                 .nDstPicHeight = 360,
                 .nDstPicStride = 640,
                 .eDstPicFormat = AX_FORMAT_YUV420_SEMIPLANAR,
             },
         }, {
             /* channel 4 filter0 */
             {
                 .bEngage = AX_FALSE,
                  .eEngine = AX_IVPS_ENGINE_SCL,
                 .bCrop = AX_FALSE,
                 .tCropRect = {
                     .nX = 0,
                     .nY = 0,
                     .nW = 0,
                     .nH = 0,
                 },
                 .nDstPicWidth = 256,
                 .nDstPicHeight = 144,
                 .nDstPicStride = 256,
                 .eDstPicFormat = AX_FORMAT_YUV420_SEMIPLANAR,
             },
         },
     },
 };

W_ST_VidEncCfg                          g_stVideoCfg[2];
static W_SS_Video_STATE_ST              g_stVideoState[W_MAX_VENC_NUM];
#if ENABLE_SS_MD
W_SS_MD_STATE_ST                        g_stMdState;
static AX_BOOL                          g_bMdIvesInited = AX_FALSE;
static AX_BOOL                          g_bMdAlgoInited = AX_FALSE;
static AX_BOOL                          g_bMdChnCreated = AX_FALSE;
#endif

#if ENABLE_VENC_JPEG
W_SS_JPEG_STATE_ST                      g_stJpegState;
#endif

using json = nlohmann::json;


static int W_SS_Jpeg_SaveFile(char *jpeg_name)
{
    int ret = -1;
    AX_S32 s32Ret = AX_SUCCESS;
    AX_VENC_STREAM_T stStream;
    AX_VENC_RECV_PIC_PARAM_T stRecvParam;
    FILE *fp=NULL;
    AX_BOOL bStreamAcquired = AX_FALSE;
    AX_U32 u32DiscardTarget = g_bFirstSnapshotDone == AX_TRUE ? 1 : 3;
    AX_U32 u32DiscardedFrames = 0;

     if (jpeg_name == NULL) {
        W_LOGE("jpeg_name is null");
        return -1;
    }
    memset(&stStream, 0, sizeof(stStream));
    memset(&stRecvParam, 0, sizeof(stRecvParam));

    s32Ret = AX_VENC_StopRecvFrame(W_VENC_CHNID_JPEG);
    if (s32Ret != AX_SUCCESS &&
        s32Ret != AX_ERR_VENC_NOT_PERMIT &&
        s32Ret != AX_ERR_VENC_UNEXIST) {
        W_LOGE("AX_VENC_StopRecvFrame jpeg chn failed: 0x%X\n", s32Ret);
        return -1;
    }

    stRecvParam.s32RecvPicNum = u32DiscardTarget + 1;
    s32Ret = AX_VENC_StartRecvFrame(W_VENC_CHNID_JPEG, &stRecvParam);
   
    if (s32Ret != AX_SUCCESS) {
        W_LOGE("AX_VENC_StartRecvFrame grp:%d chn:%d failed: 0x%X\n", JPEG_IVPS_GRP, JPEG_IVPS_CHN, s32Ret);
        return -1;
    }
    usleep(150 * 1000);
    s32Ret = AX_FAILURE;
    for (int i = 0; i < 24; ++i) {
        memset(&stStream, 0, sizeof(stStream));
        s32Ret = AX_VENC_GetStream(W_VENC_CHNID_JPEG, &stStream, 500);
        if (s32Ret == AX_SUCCESS) {
            if (u32DiscardedFrames < u32DiscardTarget) {
                AX_VENC_ReleaseStream(W_VENC_CHNID_JPEG, &stStream);
                u32DiscardedFrames++;
                usleep(80 * 1000);
                continue;
            }
            bStreamAcquired = AX_TRUE;
            break;
        }
        if (s32Ret == AX_ERR_VENC_SIGNAL_INTERRUPTED ||
            s32Ret == AX_ERR_VENC_TIMEOUT ||
            s32Ret == AX_ERR_VENC_NO_STREAM) {
            usleep(100 * 1000);
            continue;
        }
        break;
    }    
    if (s32Ret != AX_SUCCESS) {
        W_LOGE("AX_VENC_GetStream jpeg chn failed: 0x%X\n", s32Ret);
        AX_VENC_StopRecvFrame(W_VENC_CHNID_JPEG);
        return -1;
    }


    fp = fopen(jpeg_name, "wb");
    if (fp == NULL) {
        W_LOGE("Failed to open file %s\n", jpeg_name);
        goto EXIT_RELEASE_STREAM;
    }

    fwrite(stStream.stPack.pu8Addr, 1, stStream.stPack.u32Len, fp);
    fflush(fp);
    fclose(fp);
    fp = NULL;
    g_bFirstSnapshotDone = AX_TRUE;
    W_LOGI("JPEG stream saved: %s (%u bytes)\n", jpeg_name, stStream.stPack.u32Len);    
    ret = 0;



EXIT_RELEASE_STREAM:
    if (bStreamAcquired == AX_TRUE) {
        AX_VENC_ReleaseStream(W_VENC_CHNID_JPEG, &stStream);
    }    AX_VENC_StopRecvFrame(W_VENC_CHNID_JPEG);
    return ret;
}

static W_BOOL W_SS_Video_WaitSnapshotReady(void)
{
    if (g_bSnapshotPipelineReady == AX_TRUE) {
        return W_TRUE;
    }

    const int timeoutMs = 6000;
    const int sleepMs = 100;
    W_BOOL bIspReady = W_FALSE;
    W_BOOL bOsdReady = W_FALSE;

    for (int waitedMs = 0; waitedMs <= timeoutMs; waitedMs += sleepMs) {
        if (bIspReady == W_FALSE && W_SS_ISP_IsAlive() == W_TRUE) {
            bIspReady = W_TRUE;
        }
        if (bOsdReady == W_FALSE && W_SS_OSD_IsJpegReady() == W_TRUE) {
            bOsdReady = W_TRUE;
        }

        if (bIspReady == W_TRUE && bOsdReady == W_TRUE) {
            g_bSnapshotPipelineReady = AX_TRUE;
            return W_TRUE;
        }

        usleep(sleepMs * 1000);
    }

    W_LOGW("snapshot wait ready timeout, ispReady:%d, osdReady:%d\n", bIspReady, bOsdReady);
    return W_FALSE;
}


#if ENABLE_VENC_JPEG

static W_BOOL W_SS_Jpeg_Start(void)
{
    if(pthread_mutex_init(&g_stJpegState.jpegMutex, NULL) != 0)
    {
        W_LOGE("could not initialize jpeg mutex variable.\n");
        return W_FALSE;
    }

    return W_TRUE;
}

static W_BOOL W_SS_Jpeg_Stop(void)
{
    pthread_mutex_destroy(&g_stJpegState.jpegMutex);
    return W_TRUE;
}
#endif

#if ENABLE_SS_MD

static AX_VOID W_SS_Md_GetDefaultChnAttr(AX_MD_CHN_ATTR_T *pstAttr)
{
    memset(pstAttr, 0, sizeof(*pstAttr));
    pstAttr->mdChn = MD_CHN_NO;
    pstAttr->enAlgMode = AX_MD_MODE_REF;
    pstAttr->stRefParam.stMbSize.u32W = 8;
    pstAttr->stRefParam.stMbSize.u32H = 8;
    pstAttr->stRefParam.stArea.u32X = 0;
    pstAttr->stRefParam.stArea.u32Y = 0;
    pstAttr->stRefParam.stArea.u32W = MD_STREAM_WIDTH;
    pstAttr->stRefParam.stArea.u32H = MD_STREAM_HEIGHT;
    pstAttr->stRefParam.u8ThrY = 6;
}
static AX_S32 W_SS_Md_ModuleInit(AX_VOID)
{
    AX_S32 s32Ret = AX_SUCCESS;

    W_SS_Md_GetDefaultChnAttr(&g_stMdState.mdChnAttr);

    s32Ret = AX_IVES_Init();
    if (s32Ret != AX_SUCCESS) {
        W_LOGE("AX_IVES_Init failed, ret:0x%x", s32Ret);
        return s32Ret;
    }
    g_bMdIvesInited = AX_TRUE;

    s32Ret = AX_IVES_MD_Init();
    if (s32Ret != AX_SUCCESS) {
        W_LOGE("AX_IVES_MD_Init failed, ret:0x%x", s32Ret);
        AX_IVES_DeInit();
        g_bMdIvesInited = AX_FALSE;
        return s32Ret;
    }
    g_bMdAlgoInited = AX_TRUE;

    s32Ret = AX_IVES_MD_CreateChn(MD_CHN_NO, &g_stMdState.mdChnAttr);
    if (s32Ret != AX_SUCCESS) {
        W_LOGE("AX_IVES_MD_CreateChn failed, ret:0x%x", s32Ret);
        AX_IVES_MD_DeInit();
        g_bMdAlgoInited = AX_FALSE;
        AX_IVES_DeInit();
        g_bMdIvesInited = AX_FALSE;
        return s32Ret;
    }

    g_bMdChnCreated = AX_TRUE;
    W_LOGI("MD module ready: mdChn=%d, ivps=%d:%d, area=%ux%u, mb=%ux%u\n",
           MD_CHN_NO, MD_IVPS_GRP, MD_IVPS_CHN,
           g_stMdState.mdChnAttr.stRefParam.stArea.u32W, g_stMdState.mdChnAttr.stRefParam.stArea.u32H,
           g_stMdState.mdChnAttr.stRefParam.stMbSize.u32W, g_stMdState.mdChnAttr.stRefParam.stMbSize.u32H);
    return AX_SUCCESS;
}

static AX_VOID W_SS_Md_ModuleDeInit(AX_VOID)
{
    if (g_bMdChnCreated) {
        AX_IVES_MD_DestoryChn(MD_CHN_NO);
        g_bMdChnCreated = AX_FALSE;
    }

    if (g_bMdAlgoInited) {
        AX_IVES_MD_DeInit();
        g_bMdAlgoInited = AX_FALSE;
    }

    if (g_bMdIvesInited) {
        AX_IVES_DeInit();
        g_bMdIvesInited = AX_FALSE;
    }
}
static AX_S32 W_SS_Md_DrawCcblob(AX_VIDEO_FRAME_T *pFrame, const AX_IVES_CCBLOB_T *pBlob)
{
    if (!pFrame || !pBlob || pBlob->u32RegionNum == 0) {
        return AX_SUCCESS;
    }

    AX_IVPS_RGN_CANVAS_INFO_T canvas;
    memset(&canvas, 0, sizeof(canvas));
    canvas.nPhyAddr = pFrame->u64PhyAddr[0];
    canvas.pVirAddr = AX_POOL_GetBlockVirAddr(pFrame->u32BlkId[0]);
    canvas.nUVOffset = pFrame->u32PicStride[0] * pFrame->u32Height;
    canvas.nStride = pFrame->u32PicStride[0];
    canvas.nW = pFrame->u32Width;
    canvas.nH = pFrame->u32Height;
    canvas.eFormat = pFrame->enImgFormat;

    if (canvas.pVirAddr == NULL) {
        W_LOGE("AX_POOL_GetBlockVirAddr failed for md frame block:0x%x", pFrame->u32BlkId[0]);
        return AX_FAILURE;
    }

    AX_IVPS_GDI_ATTR_T tAttr;
    memset(&tAttr, 0, sizeof(tAttr));
    tAttr.nColor = 0x00FF00FF;
    tAttr.nAlpha = 0xFF;
    tAttr.nThick = 4;
    tAttr.bSolid = AX_FALSE;

    for (AX_U32 i = 0; i < pBlob->u32RegionNum && i < MD_REGION_MAX; ++i) {
        AX_IVPS_RECT_T tRect;
        memset(&tRect, 0, sizeof(tRect));
        tRect.nX = pBlob->arrRegion[i].u16Left;
        tRect.nY = pBlob->arrRegion[i].u16Top;
        tRect.nW = pBlob->arrRegion[i].u16Right - pBlob->arrRegion[i].u16Left;
        tRect.nH = pBlob->arrRegion[i].u16Bottom - pBlob->arrRegion[i].u16Top;

        if (tRect.nW <= 0 || tRect.nH <= 0) {
            continue;
        }

        AX_S32 s32Ret = AX_IVPS_DrawRect(&canvas, tAttr, tRect);
        if (s32Ret != AX_SUCCESS) {
            W_LOGE("AX_IVPS_DrawRect failed, ret:0x%x, idx:%u", s32Ret, i);
            return s32Ret;
        }
    }

    return AX_SUCCESS;
}

// 计算两个矩形框的重叠比率:  重叠面积占area1的比率
// 参数：x、y为矩阵左下角坐标值，h、w为矩形的高和宽
static float W_SS_Md_OverlapRate(int x1, int y1, int h1, int w1, int x2, int y2, int h2, int w2)
{
    int endx = std::max(x1 + w1, x2 + w2);
    int startx = std::min(x1, x2);
    int width = w1 + w2 - (endx - startx);  // 重叠部分宽
    int endy = std::max(y1 + h1, y2 + h2);
    int starty = std::min(y1, y2);
    int height = h1 + h2 - (endy - starty);  // 重叠部分高
    if (width > 0 && height > 0) {
        int area = width * height;  // 重叠部分面积
        int area1 = w1 * h1;
        return (float)area / area1;
    } else {
        // 不重叠：算出来的width或height小于等于0
        return 0.0;
    }
}

static int W_SS_Md_AlarmJudge(const W_DEV_MD_CFG_S *pstMdCfg, const W_SS_MD_RECT_LIST_ST *pstRectList, float ratioThr)
{
    float ratio = 0.0;
    for (int i = 0; i < pstMdCfg->u32RectNum; i++) {
        float maxOneratio = 0.0;
        for (int j = 0; j < pstRectList->nRectNum; j++) {
            ratio += W_SS_Md_OverlapRate(
                    pstMdCfg->struRect[i].u32X, pstMdCfg->struRect[i].u32Y,
                    pstMdCfg->struRect[i].u32Height, pstMdCfg->struRect[i].u32Width,
                    pstRectList->pstRect[j].u32X, pstRectList->pstRect[j].u32Y,
                    pstRectList->pstRect[j].u16PicH, pstRectList->pstRect[j].u16PicW);

            if (ratio > maxOneratio) {
                maxOneratio = ratio;
            }
        }
        if (maxOneratio > ratioThr) {
            return 1;
        }
    }
    return 0;
}



static void *W_SS_Md_WriteResultRoutine(void *arg)
{
    W_ST_AlarmCfg *pstAlarmCfg = &g_stMdState.mdAlarmCfg;
    void* data_out;
    int ret = 0;
    W_SS_MD_RECT_LIST_ST *pstRectList = NULL;
    char sJson[128] = {0};
    int alarmType = 0; // 1: alarm on, 2: alarm off
    int prevAlarmType = 0; // 1: alarm on, 2: alarm off
    uint32_t silenceTime = 0;
    uint32_t silenceTimeThr = 5000;
    char acThreadName[64]={0};
    snprintf(acThreadName, sizeof(acThreadName)-1, "Md-Write");
    pthread_setname_np(pthread_self(), acThreadName);

    while( g_stMdState.mdExit == W_FALSE)
    {
        g_stMdState.mdConsumerBeatCntNow++;
        ret = dequeue(g_stMdState.pMdQueue, &data_out, 200);
        if (ret != 0) {
            if (silenceTime == 0) {
                silenceTime = W_SysGetMsec();
            } else {
                if (prevAlarmType == 1 && W_SysGetPassedTime(silenceTime) > silenceTimeThr) {
                    alarmType = 2;
                    W_LOGI("ALARM");
                    goto ALARM;
                }
            }
            usleep(10 * 1000);
            continue;
        }

        if (data_out == NULL) {
            break;
        }

        alarmType = 0;
        pstRectList = (W_SS_MD_RECT_LIST_ST *)data_out;
        ret = W_SS_Md_AlarmJudge(&pstAlarmCfg->stMdCfg, pstRectList, 0.1f);
        if (ret) {
            if (prevAlarmType != 1) {
                alarmType = 1;
            }
        } else {
            if (silenceTime == 0) {
                silenceTime = W_SysGetMsec();
            } else {
                if (prevAlarmType == 1 && W_SysGetPassedTime(silenceTime) > silenceTimeThr) {
                    alarmType = 2;
                }
            }
        }
        free(pstRectList->pstRect);
        free(pstRectList);

ALARM:
        if (alarmType == 1) {
            memset(sJson, 0, sizeof(sJson));
            W_LOGI("before Initialized\n");
            sprintf(sJson, "{\"cmd\":\"MD\",\"data\":\"Initialized\"}");
            // jrpcc_write(W_ONVIF_SRV_HOST, W_ONVIF_SRV_PORT, sJson);
            W_LOGI("after Initialized\n");
            prevAlarmType = 1;
            silenceTime = 0;
        } else if (alarmType == 2) {
            memset(sJson, 0, sizeof(sJson));
            W_LOGI("before Deleted\n");
            sprintf(sJson, "{\"cmd\":\"MD\",\"data\":\"Deleted\"}");
            // jrpcc_write(W_ONVIF_SRV_HOST, W_ONVIF_SRV_PORT, sJson);
            W_LOGI("after Deleted\n");
            prevAlarmType = 2;
            silenceTime = 0;
        }
    }

    pthread_exit(NULL);
}

static void *W_SS_Md_ReadResultRoutine(void *arg)
{
    AX_S32 s32Ret = AX_SUCCESS;
    AX_VIDEO_FRAME_T  stVFrame;
    AX_IVES_CCBLOB_T stBlob;
    W_SS_MD_RECT_ST stRect[32]; // 业务层通常只需要前16个目标

    std::vector<AX_U8> vecMbThr;
    std::vector<AX_U8> vecMbSad;
    std::vector<AX_U8> prevY;
    AX_BOOL bHasPrev = AX_FALSE;
    AX_U32 mbCols = MD_STREAM_WIDTH / g_stMdState.mdChnAttr.stRefParam.stMbSize.u32W;
    AX_U32 mbRows = MD_STREAM_HEIGHT / g_stMdState.mdChnAttr.stRefParam.stMbSize.u32H;
    AX_U32 mbCount = mbCols * mbRows;

    char acThreadName[64] = {0};
    snprintf(acThreadName, sizeof(acThreadName)-1, "Ax-MdRead");
    pthread_setname_np(pthread_self(), acThreadName);
    vecMbThr.resize(mbCount, 0);
    vecMbSad.resize(mbCount, 0);
    W_LOGI("Axera MD Thread Start. Monitoring IVPS Grp:0 Chn:3\n");
    // 预留硬件初始化时间
    usleep(2000 * 1000);

     while (g_stMdState.mdExit == W_FALSE)
    {
        g_stMdState.mdProducerBeatCntNow++;

        // 1. 从 IVPS 获取一帧图像 
        // 参数 0, 3 分别代表 Group 0 和 Channel 3 
        s32Ret = AX_IVPS_GetChnFrame(MD_IVPS_GRP, MD_IVPS_CHN, &stVFrame, 200); 
        if (s32Ret != AX_SUCCESS) {
            W_LOGE("AX_IVPS_GetChnFrame grp=%d chn=%d failed: 0x%x\n",
           MD_IVPS_GRP, MD_IVPS_CHN, s32Ret);
            usleep(20 * 1000);
            continue;
        }

        // 3. 执行移动侦测分析
        memset(&stBlob, 0, sizeof(AX_IVES_CCBLOB_T));
        stBlob.enMode = IVES_CCL_MODE_4C; // 连通域模式
        AX_MD_RESULT_T result;
        memset(&result, 0, sizeof(AX_MD_RESULT_T));

        s32Ret = AX_IVES_MD_Process(MD_CHN_NO, &stVFrame, &result, &stBlob);
        if (s32Ret != AX_SUCCESS) {
            W_LOGE("AX_IVES_MD_Process failed, ret:0x%x\n", s32Ret);
        } 

        if(AX_SUCCESS==s32Ret&&stBlob.u32RegionNum>0)
        {
#if MD_DRAW_RESULT
            AX_S32 s32DrawRet = W_SS_Md_DrawCcblob(&stVFrame, &stBlob);
            if (s32DrawRet != AX_SUCCESS) {
                W_LOGE("W_SS_Md_DrawCcblob failed, ret:0x%x", s32DrawRet);
            }
#endif
            pthread_mutex_lock(&g_stMdState.mdMutex);
            if (g_stMdState.mdAlarmCfg.stMdCfg.u8Enable)
            {
                // 限制最大目标数为 32 (对应 stRect 数组大小)
                int count = (stBlob.u32RegionNum > 32) ? 32 : stBlob.u32RegionNum;
                for (int i = 0; i < count; i++)
                {
                    // 转换爱芯坐标到业务层结构
                    stRect[i].u32X = stBlob.arrRegion[i].u16Left;
                    stRect[i].u32Y = stBlob.arrRegion[i].u16Top;
                    stRect[i].u16PicW = stBlob.arrRegion[i].u16Right - stBlob.arrRegion[i].u16Left;
                    stRect[i].u16PicH = stBlob.arrRegion[i].u16Bottom - stBlob.arrRegion[i].u16Top;
                }
                 // 推入业务层报警队列 ( ringEnqueue 逻辑保持不变 )
                W_SS_MD_RECT_LIST_ST *pstRectList = (W_SS_MD_RECT_LIST_ST *)calloc(1, sizeof(W_SS_MD_RECT_LIST_ST));
                if (pstRectList) 
                {
                    pstRectList->pstRect = (W_SS_MD_RECT_ST *)calloc(count, sizeof(W_SS_MD_RECT_ST));
                    if (pstRectList->pstRect) {
                        memcpy(pstRectList->pstRect, stRect, count * sizeof(W_SS_MD_RECT_ST));
                        pstRectList->nRectNum = count;
                        ringEnqueue(g_stMdState.pMdQueue, pstRectList);
                    } 
                    else {
                        free(pstRectList);
                        W_LOGE("MD enqueue alloc rect buffer failed.\n");
                    }
                }else{
                    W_LOGE("MD enqueue alloc rect list failed.\n");
                }
            }
            pthread_mutex_unlock(&g_stMdState.mdMutex);
        }

        /* 3. 释放 IVPS 帧资源 */
        AX_IVPS_ReleaseChnFrame(MD_IVPS_GRP, MD_IVPS_CHN, &stVFrame);

        // 控制检测频率，避免占用过多 CPU
        usleep(70 * 1000);
    }

    W_LOGI("Axera MD Thread Exit.\n");
    pthread_exit(NULL);
}


static W_BOOL W_SS_Md_Start(W_ST_AlarmCfg* pStAlarmCfg)
{
    AX_S32 s32Ret=AX_SUCCESS;
    g_stMdState.mdExit= W_FALSE;
    g_stMdState.pMdQueue = createQueue(MD_RESULT_QUEUE_CAP);
    if (g_stMdState.pMdQueue == NULL)
    {
        W_LOGE("createQueue for md failed.\n");
        return W_FALSE;
    }
    g_stMdState.mdConsumerBeatCntNow = 0;
    g_stMdState.mdConsumerBeatCntPre = 0;
    g_stMdState.mdProducerBeatCntNow = 0;
    g_stMdState.mdProducerBeatCntPre = 0;
    if(pthread_mutex_init(&g_stMdState.mdMutex, NULL) != 0)
    {
        W_LOGE("could not initialize md mutex variable.\n");
        destroyQueue(g_stMdState.pMdQueue);
        g_stMdState.pMdQueue = NULL;
        return W_FALSE;
    }
    s32Ret = W_SS_Md_ModuleInit();
    if (s32Ret != AX_SUCCESS)
    {
        destroyQueue(g_stMdState.pMdQueue);
        g_stMdState.pMdQueue = NULL;
        pthread_mutex_destroy(&g_stMdState.mdMutex);
        return W_FALSE;
    }

    memcpy(&g_stMdState.mdAlarmCfg, pStAlarmCfg, sizeof(W_ST_AlarmCfg));
    if(pthread_create(&g_stMdState.mdProducerPid, NULL, W_SS_Md_ReadResultRoutine, NULL) != 0)
    {
        W_LOGE("create W_SS_Md_ReadResultRoutine task fail.\n");
        destroyQueue(g_stMdState.pMdQueue);
        g_stMdState.pMdQueue = NULL;
        g_stMdState.mdExit= W_TRUE;
        W_SS_Md_ModuleDeInit();
        pthread_mutex_destroy(&g_stMdState.mdMutex);
        return W_FALSE;
    }

    if(pthread_create(&g_stMdState.mdConsumerPid, NULL, W_SS_Md_WriteResultRoutine, NULL) != 0)
    {
        W_LOGE("create W_SS_Md_WriteResultRoutine task fail.\n");
        destroyQueue(g_stMdState.pMdQueue);
        g_stMdState.pMdQueue = NULL;
        g_stMdState.mdExit= W_TRUE;
        pthread_join(g_stMdState.mdProducerPid, NULL);
        W_SS_Md_ModuleDeInit();
        pthread_mutex_destroy(&g_stMdState.mdMutex);
        return W_FALSE;
    }

    return W_TRUE;
}

static W_BOOL W_SS_Md_Stop(void)
{
    g_stMdState.mdExit= W_TRUE;
    pthread_join(g_stMdState.mdProducerPid, NULL);
    pthread_join(g_stMdState.mdConsumerPid, NULL);
    if (g_stMdState.pMdQueue)
    {
        destroyQueue(g_stMdState.pMdQueue);
        g_stMdState.pMdQueue = NULL;
    }
    pthread_mutex_destroy(&g_stMdState.mdMutex);
    W_SS_Md_ModuleDeInit();
    return W_TRUE;
}

W_BOOL W_SS_Alarm_Refresh(W_ST_AlarmCfg* pStAlarmCfg)
{
    pthread_mutex_lock(&g_stMdState.mdMutex);
    memcpy(&g_stMdState.mdAlarmCfg, pStAlarmCfg, sizeof(W_ST_AlarmCfg));
    pthread_mutex_unlock(&g_stMdState.mdMutex);

    return W_TRUE;
}
#else
W_BOOL W_SS_Alarm_Refresh(W_ST_AlarmCfg* pStAlarmCfg)
{
    return W_TRUE;
}
#endif


static AX_VOID __cal_dump_pool(COMMON_SYS_POOL_CFG_T pool[], AX_SNS_HDR_MODE_E eHdrMode, AX_S32 nFrameNum)
{
    if (NULL == pool) {
        return;
    }
    if (nFrameNum > 0) {
        switch (eHdrMode) {
        case AX_SNS_LINEAR_MODE:
            pool[0].nBlkCnt += nFrameNum;
            break;

        case AX_SNS_HDR_2X_MODE:
            pool[0].nBlkCnt += nFrameNum * 2;
            break;

        case AX_SNS_HDR_3X_MODE:
            pool[0].nBlkCnt += nFrameNum * 3;
            break;

        case AX_SNS_HDR_4X_MODE:
            pool[0].nBlkCnt += nFrameNum * 4;
            break;

        default:
            pool[0].nBlkCnt += nFrameNum;
            break;
        }
    }
}
 //决定硬件 Pipe 需要开启多少路数据通道来接收曝光帧。
static AX_VOID __set_pipe_hdr_mode(AX_U32 *pHdrSel, AX_SNS_HDR_MODE_E eHdrMode)
{
    if (NULL == pHdrSel) {
        return;
    }

    switch (eHdrMode) {
    case AX_SNS_LINEAR_MODE:
        *pHdrSel = 0x1;
        break;

    case AX_SNS_HDR_2X_MODE:
        *pHdrSel = 0x1 | 0x2;
        break;

    case AX_SNS_HDR_3X_MODE:
        *pHdrSel = 0x1 | 0x2 | 0x4;
        break;

    case AX_SNS_HDR_4X_MODE:
        *pHdrSel = 0x1 | 0x2 | 0x4 | 0x8;
        break;

    default:
        *pHdrSel = 0x1;
        break;
    }
}
// 将高层业务参数（如 Sensor 型号、AIISP 是否开启）填入爱芯底层驱动的结构体 AX_CAMERA_T 中
static AX_VOID __set_vin_attr(AX_CAMERA_T *pCam, SAMPLE_SNS_TYPE_E eSnsType, AX_SNS_HDR_MODE_E eHdrMode,
                              COMMON_VIN_MODE_E eSysMode, AX_BOOL bAiispEnable)
{
    pCam->eSnsType = eSnsType;
    pCam->tSnsAttr.eSnsMode = eHdrMode;
    pCam->tDevAttr.eSnsMode = eHdrMode;
    pCam->eHdrMode = eHdrMode;
    pCam->eSysMode = eSysMode;
    pCam->tPipeAttr[pCam->nPipeId].eSnsMode = eHdrMode;
    pCam->tPipeAttr[pCam->nPipeId].bAiIspEnable = bAiispEnable;
    if (eHdrMode > AX_SNS_LINEAR_MODE) {
        pCam->tDevAttr.eSnsOutputMode = AX_SNS_DOL_HDR;
    }

    if (COMMON_VIN_TPG == eSysMode) {
        pCam->tDevAttr.eSnsIntfType = AX_SNS_INTF_TYPE_TPG;
    }

    if (COMMON_VIN_LOADRAW == eSysMode) {
        pCam->bEnableDev = AX_FALSE;
    } else {
        pCam->bEnableDev = AX_TRUE;
    }
    pCam->bChnEn[0] = AX_TRUE;
    pCam->bRegisterSns = AX_TRUE;

    return;
}

static AX_U32 __sample_case_single_dummy(AX_CAMERA_T *pCamList, SAMPLE_SNS_TYPE_E eSnsType,
      SAMPLE_VIN_PARAM_T *pVinParam, COMMON_SYS_ARGS_T *pCommonArgs)
{
    AX_S32 i = 0;
    AX_CAMERA_T *pCam = NULL;
    COMMON_VIN_MODE_E eSysMode = pVinParam->eSysMode;
    AX_SNS_HDR_MODE_E eHdrMode = pVinParam->eHdrMode;
    SAMPLE_LOAD_RAW_NODE_E eLoadRawNode = pVinParam->eLoadRawNode;
    pCam = &pCamList[0];
    pCommonArgs->nCamCnt = 1;

    for (i = 0; i < pCommonArgs->nCamCnt; i++) {
      pCam = &pCamList[i];
      pCam->nPipeId = 0;
      COMMON_VIN_GetSnsConfig(eSnsType, &pCam->tMipiDevAttr, &pCam->tSnsAttr,
                              &pCam->tSnsClkAttr, &pCam->tDevAttr,
                              &pCam->tPipeAttr[pCam->nPipeId], pCam->tChnAttr);


      pCam->nDevId = 0;
      pCam->nRxDev = 0;
      pCam->tSnsClkAttr.nSnsClkIdx = 0;
      pCam->tDevBindPipe.nNum =  1;
      pCam->tDevBindPipe.nPipeId[0] = pCam->nPipeId;
      pCam->ptSnsHdl[pCam->nPipeId] = COMMON_ISP_GetSnsObj(eSnsType);
      pCam->eBusType = COMMON_ISP_GetSnsBusType(eSnsType);
      pCam->eLoadRawNode = eLoadRawNode;
      pCam->eInputMode = AX_INPUT_MODE_MIPI;
      __set_pipe_hdr_mode(&pCam->tDevBindPipe.nHDRSel[0], eHdrMode);
      __set_vin_attr(pCam, eSnsType, eHdrMode, eSysMode, pVinParam->bAiispEnable);
      for (AX_S32 j = 0; j < AX_VIN_MAX_PIPE_NUM; j++) {
          pCam->tPipeInfo[j].ePipeMode = SAMPLE_PIPE_MODE_VIDEO;
          pCam->tPipeInfo[j].bAiispEnable = pVinParam->bAiispEnable;
          if (eHdrMode <= AX_SNS_LINEAR_MODE) {
              strncpy(pCam->tPipeInfo[j].szBinPath, "/opt/etc/dummysensor_sdr.bin", sizeof(pCam->tPipeInfo[j].szBinPath));
          } else {
              strncpy(pCam->tPipeInfo[j].szBinPath, "/opt/etc/dummysensor_hdr_2x.bin", sizeof(pCam->tPipeInfo[j].szBinPath));
          }
      }
  }

  return 0;
}


static AX_U32 __sample_case_single_sc438hai(AX_CAMERA_T *pCamList, SAMPLE_SNS_TYPE_E eSnsType,
        SAMPLE_VIN_PARAM_T *pVinParam, COMMON_SYS_ARGS_T *pCommonArgs)
{
    AX_CAMERA_T *pCam = NULL;
    COMMON_VIN_MODE_E eSysMode = pVinParam->eSysMode;
    AX_SNS_HDR_MODE_E eHdrMode = pVinParam->eHdrMode;
    AX_S32 j = 0;
    SAMPLE_LOAD_RAW_NODE_E eLoadRawNode = pVinParam->eLoadRawNode;
    pCommonArgs->nCamCnt = 1;

    pCam = &pCamList[0];
    pCam->nPipeId = 0;
    COMMON_VIN_GetSnsConfig(eSnsType, &pCam->tMipiDevAttr, &pCam->tSnsAttr,
                                &pCam->tSnsClkAttr, &pCam->tDevAttr,
                                &pCam->tPipeAttr[pCam->nPipeId], pCam->tChnAttr);
    pCam->nDevId = 0;
    pCam->nRxDev = 0;
    pCam->tSnsClkAttr.nSnsClkIdx = 0;
    pCam->tDevBindPipe.nNum =  1;
    pCam->eLoadRawNode = eLoadRawNode;
    pCam->tDevBindPipe.nPipeId[0] = pCam->nPipeId;
    pCam->ptSnsHdl[pCam->nPipeId] = COMMON_ISP_GetSnsObj(eSnsType);
    pCam->eBusType = COMMON_ISP_GetSnsBusType(eSnsType);
    pCam->eInputMode = AX_INPUT_MODE_MIPI;
    __set_pipe_hdr_mode(&pCam->tDevBindPipe.nHDRSel[0], eHdrMode);
    __set_vin_attr(pCam, eSnsType, eHdrMode, eSysMode, pVinParam->bAiispEnable);
    for (j = 0; j < pCam->tDevBindPipe.nNum; j++) {
        pCam->tPipeInfo[j].ePipeMode = SAMPLE_PIPE_MODE_VIDEO;
        pCam->tPipeInfo[j].bAiispEnable = pVinParam->bAiispEnable;
        if (pCam->tPipeInfo[j].bAiispEnable) {
            if (eHdrMode <= AX_SNS_LINEAR_MODE) {
                strncpy(pCam->tPipeInfo[j].szBinPath, "/opt/etc/sc438hai_sdr_t_aiisp_reduce_fps.bin", sizeof(pCam->tPipeInfo[j].szBinPath));
            } else {
                strncpy(pCam->tPipeInfo[j].szBinPath, "/opt/etc/sc438hai_hdr_2x.bin", sizeof(pCam->tPipeInfo[j].szBinPath));
            }
        } else {
            if (eHdrMode <= AX_SNS_LINEAR_MODE) {
                strncpy(pCam->tPipeInfo[j].szBinPath, "/opt/etc/sc438hai_sdr_t_aiisp_reduce_fps.bin", sizeof(pCam->tPipeInfo[j].szBinPath));
            } else {
                strncpy(pCam->tPipeInfo[j].szBinPath, "/opt/etc/sc438hai_hdr_2x.bin", sizeof(pCam->tPipeInfo[j].szBinPath));
            }
        }
    }
    return 0;
}

static AX_U32 __sample_case_sc4336p(AX_CAMERA_T *pCamList, SAMPLE_SNS_TYPE_E eSnsType,
        SAMPLE_VIN_PARAM_T *pVinParam, COMMON_SYS_ARGS_T *pCommonArgs)
{
    AX_CAMERA_T *pCam = NULL;
    COMMON_VIN_MODE_E eSysMode = pVinParam->eSysMode;
    AX_SNS_HDR_MODE_E eHdrMode = pVinParam->eHdrMode;
    AX_S32 j = 0;
    SAMPLE_LOAD_RAW_NODE_E eLoadRawNode = pVinParam->eLoadRawNode;
    pCommonArgs->nCamCnt = 1;

    pCam = &pCamList[0];
    pCam->nPipeId = 0;
    COMMON_VIN_GetSnsConfig(eSnsType, &pCam->tMipiDevAttr, &pCam->tSnsAttr,
                                &pCam->tSnsClkAttr, &pCam->tDevAttr,
                                &pCam->tPipeAttr[pCam->nPipeId], pCam->tChnAttr);
    pCam->nDevId = 1;
    pCam->nRxDev = 0;
    pCam->nI2cAddr = 0x30;
    pCam->tSnsClkAttr.nSnsClkIdx = 0;
    pCam->tDevBindPipe.nNum =  1;
    pCam->eLoadRawNode = eLoadRawNode;
    pCam->tDevBindPipe.nPipeId[0] = pCam->nPipeId;
    pCam->ptSnsHdl[pCam->nPipeId] = COMMON_ISP_GetSnsObj(eSnsType);
    pCam->eBusType = COMMON_ISP_GetSnsBusType(eSnsType);
    pCam->eInputMode = AX_INPUT_MODE_MIPI;
    __set_pipe_hdr_mode(&pCam->tDevBindPipe.nHDRSel[0], eHdrMode);
    __set_vin_attr(pCam, eSnsType, eHdrMode, eSysMode, pVinParam->bAiispEnable);
    return 0;
}

/* comm pool */
COMMON_SYS_POOL_CFG_T gtSysCommPoolSingleDummySdr[] = {
    {2688, 1520, 2688, AX_FORMAT_YUV420_SEMIPLANAR, 5},
    {1280, 720, 1280, AX_FORMAT_YUV420_SEMIPLANAR, 4}
};

/* private pool */
COMMON_SYS_POOL_CFG_T gtPrivatePoolSingleDummySdr[] = {
      {2688, 1520, 2688, AX_FORMAT_BAYER_RAW_12BPP_PACKED, 5, AX_COMPRESS_MODE_LOSSY, 4},
};

COMMON_SYS_POOL_CFG_T gtSysCommPoolSingleSc438haiSdr[] = {
    {2688, 1520, 2688, AX_FORMAT_YUV420_SEMIPLANAR, 5},
    {1280, 720, 1280, AX_FORMAT_YUV420_SEMIPLANAR, 4},
};

COMMON_SYS_POOL_CFG_T gtPrivatePoolSingleSc438haiSdr[] = {
    {2688, 1520, 2688, AX_FORMAT_BAYER_RAW_10BPP_PACKED, 8, AX_COMPRESS_MODE_LOSSY, 4},
};

COMMON_SYS_POOL_CFG_T gtSysCommPoolSingleSc4336PSdr[]={
    {2560, 1440, 2560, AX_FORMAT_YUV420_SEMIPLANAR, 5, AX_COMPRESS_MODE_LOSSY, 4},
    {1280, 720, 1280, AX_FORMAT_YUV420_SEMIPLANAR, 5, AX_COMPRESS_MODE_LOSSY, 4},
    {1280, 720, 1280, AX_FORMAT_YUV420_SEMIPLANAR, 4, AX_COMPRESS_MODE_LOSSY, 4},
    {720, 576, 720, AX_FORMAT_YUV420_SEMIPLANAR, 1},
};


COMMON_SYS_POOL_CFG_T gtPrivatePoolSingleSc4336PSdr[] = {
    {2560, 1440, 2560, AX_FORMAT_BAYER_RAW_10BPP_PACKED, 8, AX_COMPRESS_MODE_LOSSY,4}, 
};

static AX_U32 __sample_case_config(SAMPLE_VIN_PARAM_T *pVinParam, COMMON_SYS_ARGS_T *pCommonArgs,
                                   COMMON_SYS_ARGS_T *pPrivArgs)
{
    AX_CAMERA_T         *pCamList = &gCams[0];
    SAMPLE_SNS_TYPE_E   eSnsType = SMARTSENS_SC438HAI;

    W_LOGI("eSysCase %d, eSysMode %d, eLoadRawNode %d, eHdrMode %d, eMode:%d, bAiispEnable %d", pVinParam->eSysCase,
                 pVinParam->eSysMode,
                 pVinParam->eLoadRawNode, pVinParam->eHdrMode, pVinParam->eMode,pVinParam->bAiispEnable);

    switch (pVinParam->eSysCase) {
     case SAMPLE_VIN_SINGLE_SC438HAI:
        eSnsType = SMARTSENS_SC438HAI;
        /* comm pool config */
        __cal_dump_pool(gtSysCommPoolSingleSc438haiSdr, pVinParam->eHdrMode, pVinParam->nDumpFrameNum);
        pCommonArgs->nPoolCfgCnt = sizeof(gtSysCommPoolSingleSc438haiSdr) / sizeof(gtSysCommPoolSingleSc438haiSdr[0]);
        pCommonArgs->pPoolCfg = gtSysCommPoolSingleSc438haiSdr;

        /* private pool config */
        __cal_dump_pool(gtPrivatePoolSingleSc438haiSdr, pVinParam->eHdrMode, pVinParam->nDumpFrameNum);
        pPrivArgs->nPoolCfgCnt = sizeof(gtPrivatePoolSingleSc438haiSdr) / sizeof(gtPrivatePoolSingleSc438haiSdr[0]);
        pPrivArgs->pPoolCfg = gtPrivatePoolSingleSc438haiSdr;
        printf("\nSMARTSENS_SC438HAI\n");
        /* cams config */
        __sample_case_single_sc438hai(pCamList, eSnsType, pVinParam, pCommonArgs);
        break;
    case CAM_SMARTSENS_SC4336P:
        eSnsType = SMARTSENS_SC4336P;
        /* comm pool config */
        /* comm pool config */
        __cal_dump_pool(gtSysCommPoolSingleSc4336PSdr, pVinParam->eHdrMode, pVinParam->nDumpFrameNum);
        pCommonArgs->nPoolCfgCnt = sizeof(gtSysCommPoolSingleSc4336PSdr) / sizeof(gtSysCommPoolSingleSc4336PSdr[0]);
        pCommonArgs->pPoolCfg = gtSysCommPoolSingleSc4336PSdr;

        /* private pool config */
        __cal_dump_pool(gtPrivatePoolSingleSc4336PSdr, pVinParam->eHdrMode, pVinParam->nDumpFrameNum);
        pPrivArgs->nPoolCfgCnt = sizeof(gtPrivatePoolSingleSc4336PSdr) / sizeof(gtPrivatePoolSingleSc4336PSdr[0]);
        pPrivArgs->pPoolCfg = gtPrivatePoolSingleSc4336PSdr;

        /* cams config */
        __sample_case_sc4336p(pCamList, eSnsType, pVinParam, pCommonArgs);
        break;
    case SAMPLE_VIN_SINGLE_DUMMY:
    default:
        eSnsType = SAMPLE_SNS_DUMMY;
        /* pool config */
        pCommonArgs->nPoolCfgCnt = sizeof(gtSysCommPoolSingleDummySdr) / sizeof(gtSysCommPoolSingleDummySdr[0]);
        pCommonArgs->pPoolCfg = gtSysCommPoolSingleDummySdr;

        /* private pool config */
        pPrivArgs->nPoolCfgCnt = sizeof(gtPrivatePoolSingleDummySdr) / sizeof(gtPrivatePoolSingleDummySdr[0]);
        pPrivArgs->pPoolCfg = gtPrivatePoolSingleDummySdr;

        /* cams config */
        __sample_case_single_dummy(pCamList, eSnsType, pVinParam, pCommonArgs);
        printf("\nSAMPLE_VIN_SINGLE_DUMMY\n");
        break;
    }

    return 0;
}

 AX_S32 SAMPLE_SYS_LinkInit(AX_S32 nGrpId, AX_U8 nChnNum)
{
    AX_MOD_LINK_ATTR_T linkAttr;
    /*
    VIN --> IVPS --> VENC
    (ModId   GrpId   ChnId) | (ModId   GrpId   ChnId)
    --------------------------------------------------
    (VIN        0       0) -> (IVPS     0       0) only GrpId active for IVPS
    (IVPS       0       0) -> (VENC     0       0) only ChnId active for VENC
    (IVPS       0       1) -> (VENC     0       1) only ChnId active for VENC
    (IVPS       0       2) -> (VENC     0       2) only ChnId active for VENC
    */
    AX_S32 s32ret;
    AX_MOD_INFO_T srcMod, dstMod;
    srcMod.enModId = AX_ID_VIN;
    srcMod.s32GrpId = 0;
    srcMod.s32ChnId = 0;

    dstMod.enModId = AX_ID_IVPS;
    dstMod.s32GrpId = nGrpId;
    dstMod.s32ChnId = 0;

    linkAttr.nRingLineCnt = 0;
    linkAttr.eDataFlowMode = AX_MOD_DATA_FLOW_SW_OFFLINE;

    linkAttr.eSrcEngine = AX_ENG_NONE;
    linkAttr.eDstEngine = AX_ENG_NONE;

    W_LOGI("VIN-IVPS link srcMod: %d, %d, %d, linkAttr %d %d \n", srcMod.enModId, srcMod.s32GrpId, srcMod.s32ChnId, linkAttr.eSrcEngine, linkAttr.eDstEngine);
    W_LOGI("VIN-IVPS link dstMod: %d, %d, %d, linkAttr %d %d \n", dstMod.enModId, dstMod.s32GrpId, dstMod.s32ChnId, linkAttr.eSrcEngine, linkAttr.eDstEngine);
    AX_SYS_Link_V2(&srcMod, &dstMod, &linkAttr);

    if (AX_MOD_DATA_FLOW_SW_OFFLINE == tVinParam.eDataFlowMode)
    {
            srcMod.enModId = AX_ID_IVPS;
            srcMod.s32GrpId = nGrpId;
            srcMod.s32ChnId = 0;

            dstMod.enModId = AX_ID_VENC;
            dstMod.s32GrpId = 0;
            dstMod.s32ChnId = 0;

            linkAttr.nRingLineCnt = 0;
            linkAttr.eDataFlowMode = AX_MOD_DATA_FLOW_SW_OFFLINE;

            linkAttr.eSrcEngine = AX_ENG_NONE;
            linkAttr.eDstEngine = AX_ENG_NONE;

            W_LOGI("AX_MOD_DATA_FLOW_SW_OFFLINE IVPS-VENC link srcMod: %d, %d, %d, linkAttr %d %d \n", srcMod.enModId, srcMod.s32GrpId, srcMod.s32ChnId, linkAttr.eSrcEngine, linkAttr.eDstEngine);
            W_LOGI("AX_MOD_DATA_FLOW_SW_OFFLINE IVPS-VENC link dstMod: %d, %d, %d, linkAttr %d %d  \n", dstMod.enModId, dstMod.s32GrpId, dstMod.s32ChnId, linkAttr.eSrcEngine, linkAttr.eDstEngine);

            AX_SYS_Link_V2(&srcMod, &dstMod, &linkAttr);

            linkAttr.eDataFlowMode = AX_MOD_DATA_FLOW_SW_OFFLINE;
            linkAttr.nRingLineCnt = 0;
            linkAttr.eSrcEngine = AX_ENG_NONE;
            linkAttr.eDstEngine = AX_ENG_NONE;

            srcMod.enModId = AX_ID_IVPS;
            srcMod.s32GrpId = nGrpId;
            srcMod.s32ChnId = 1;

            dstMod.enModId = AX_ID_VENC;
            dstMod.s32GrpId = 0;
            dstMod.s32ChnId = 1;

            W_LOGI("AX_MOD_DATA_FLOW_SW_OFFLINE IVPS-VENC link srcMod: %d, %d, %d, linkAttr %d %d \n", srcMod.enModId, srcMod.s32GrpId, srcMod.s32ChnId, linkAttr.eSrcEngine, linkAttr.eDstEngine);
            W_LOGI("AX_MOD_DATA_FLOW_SW_OFFLINE IVPS-VENC link dstMod: %d, %d, %d, linkAttr %d %d  \n", dstMod.enModId, dstMod.s32GrpId, dstMod.s32ChnId, linkAttr.eSrcEngine, linkAttr.eDstEngine);
            AX_SYS_Link_V2(&srcMod, &dstMod, &linkAttr);

            linkAttr.eDataFlowMode = AX_MOD_DATA_FLOW_SW_OFFLINE;
            linkAttr.nRingLineCnt = 0;
            linkAttr.eSrcEngine = AX_ENG_NONE;
            linkAttr.eDstEngine = AX_ENG_NONE;

            srcMod.enModId = AX_ID_IVPS;
            srcMod.s32GrpId = nGrpId;
            srcMod.s32ChnId = 2;

            dstMod.enModId = AX_ID_VENC;
            dstMod.s32GrpId = 0;
            dstMod.s32ChnId = 2;

            W_LOGI("AX_MOD_DATA_FLOW_SW_OFFLINE IVPS-VENC link srcMod: %d, %d, %d, linkAttr %d %d \n", srcMod.enModId, srcMod.s32GrpId, srcMod.s32ChnId, linkAttr.eSrcEngine, linkAttr.eDstEngine);
            W_LOGI("AX_MOD_DATA_FLOW_SW_OFFLINE IVPS-VENC link dstMod: %d, %d, %d, linkAttr %d %d  \n", dstMod.enModId, dstMod.s32GrpId, dstMod.s32ChnId, linkAttr.eSrcEngine, linkAttr.eDstEngine);
            AX_SYS_Link_V2(&srcMod, &dstMod, &linkAttr);
    }
    else if (AX_MOD_DATA_FLOW_SW_LOW_MEM == tVinParam.eDataFlowMode)
    {
        linkAttr.eDataFlowMode = AX_MOD_DATA_FLOW_SW_LOW_MEM;
        linkAttr.nRingLineCnt = 128;
        linkAttr.eSrcEngine = AX_ENG_VPP;
        linkAttr.eDstEngine = AX_ENG_VENC;

        srcMod.enModId = AX_ID_IVPS;
        srcMod.s32GrpId = nGrpId;
        srcMod.s32ChnId = 0;

        dstMod.enModId = AX_ID_VENC;
        dstMod.s32GrpId = 0;
        dstMod.s32ChnId = 0;

        W_LOGI("AX_MOD_DATA_FLOW_SW_LOW_MEM IVPS-VENC link srcMod: %d, %d, %d, linkAttr %d %d \n", srcMod.enModId, srcMod.s32GrpId, srcMod.s32ChnId, linkAttr.eSrcEngine, linkAttr.eDstEngine);
        W_LOGI("AX_MOD_DATA_FLOW_SW_LOW_MEM IVPS-VENC link dstMod: %d, %d, %d, linkAttr %d %d  \n", dstMod.enModId, dstMod.s32GrpId, dstMod.s32ChnId, linkAttr.eSrcEngine, linkAttr.eDstEngine);
        s32ret=AX_SYS_Link_V2(&srcMod, &dstMod, &linkAttr);
        if (s32ret != AX_SUCCESS) {
            W_LOGE("AX_SYS_Link_V2___0 failed src(%d,%d,%d) dst(%d,%d,%d), ret:0x%x\n",
                srcMod.enModId, srcMod.s32GrpId, srcMod.s32ChnId,
                dstMod.enModId, dstMod.s32GrpId, dstMod.s32ChnId,
                s32ret);
            }
        linkAttr.eDataFlowMode = AX_MOD_DATA_FLOW_SW_OFFLINE;//AX_MOD_DATA_FLOW_SW_LOW_MEM;
        linkAttr.nRingLineCnt = 0;
        linkAttr.eSrcEngine = AX_ENG_NONE;
        linkAttr.eDstEngine = AX_ENG_NONE;

        srcMod.enModId = AX_ID_IVPS;
        srcMod.s32GrpId = nGrpId;
        srcMod.s32ChnId = 1;

        dstMod.enModId = AX_ID_VENC;
        dstMod.s32GrpId = 0;
        dstMod.s32ChnId = 1;

        W_LOGI("AX_MOD_DATA_FLOW_SW_LOW_MEM IVPS-VENC link srcMod: %d, %d, %d, linkAttr %d %d \n", srcMod.enModId, srcMod.s32GrpId, srcMod.s32ChnId, linkAttr.eSrcEngine, linkAttr.eDstEngine);
        W_LOGI("AX_MOD_DATA_FLOW_SW_LOW_MEM IVPS-VENC link dstMod: %d, %d, %d, linkAttr %d %d  \n", dstMod.enModId, dstMod.s32GrpId, dstMod.s32ChnId, linkAttr.eSrcEngine, linkAttr.eDstEngine);
        //AX_SYS_Link_V2(&srcMod, &dstMod, &linkAttr);
        s32ret=AX_SYS_Link_V2(&srcMod, &dstMod, &linkAttr);
        if (s32ret != AX_SUCCESS) {
            W_LOGE("AX_SYS_Link_V2___1 failed src(%d,%d,%d) dst(%d,%d,%d), ret:0x%x\n",
                srcMod.enModId, srcMod.s32GrpId, srcMod.s32ChnId,
                dstMod.enModId, dstMod.s32GrpId, dstMod.s32ChnId,
                s32ret);
            }

        linkAttr.eDataFlowMode = AX_MOD_DATA_FLOW_SW_OFFLINE;//AX_MOD_DATA_FLOW_SW_LOW_MEM;
        linkAttr.nRingLineCnt = 0;
        linkAttr.eSrcEngine = AX_ENG_NONE;
        linkAttr.eDstEngine = AX_ENG_NONE;

        srcMod.enModId = AX_ID_IVPS;
        srcMod.s32GrpId = nGrpId;
        srcMod.s32ChnId = 2;

        dstMod.enModId = AX_ID_VENC;
        dstMod.s32GrpId = 0;
        dstMod.s32ChnId = 2;

        W_LOGI("AX_MOD_DATA_FLOW_SW_LOW_MEM IVPS-VENC link srcMod: %d, %d, %d, linkAttr %d %d \n", srcMod.enModId, srcMod.s32GrpId, srcMod.s32ChnId, linkAttr.eSrcEngine, linkAttr.eDstEngine);
        W_LOGI("AX_MOD_DATA_FLOW_SW_LOW_MEM IVPS-VENC link dstMod: %d, %d, %d, linkAttr %d %d  \n", dstMod.enModId, dstMod.s32GrpId, dstMod.s32ChnId, linkAttr.eSrcEngine, linkAttr.eDstEngine);
        //AX_SYS_Link_V2(&srcMod, &dstMod, &linkAttr);
        s32ret=AX_SYS_Link_V2(&srcMod, &dstMod, &linkAttr);
        if (s32ret != AX_SUCCESS) {
            W_LOGE("AX_SYS_Link_V2___2 failed src(%d,%d,%d) dst(%d,%d,%d), ret:0x%x\n",
                srcMod.enModId, srcMod.s32GrpId, srcMod.s32ChnId,
                dstMod.enModId, dstMod.s32GrpId, dstMod.s32ChnId,
                s32ret);
            }

    }
    else
    {
        W_LOGE("sys link gtVinParam.eDataFlowMode:%d not support!\n", tVinParam.eDataFlowMode);
        return AX_FAILURE;
    }

    return 0;
}
 
static AX_S32 SampleLinkDeInit(AX_S32 nGrpId, AX_U8 nChnNum)
{
    AX_S32 i = 0;

    AX_MOD_INFO_T srcMod, dstMod;
    srcMod.enModId = AX_ID_VIN;
    srcMod.s32GrpId = 0;
    srcMod.s32ChnId = 0;
    dstMod.enModId = AX_ID_IVPS;
    dstMod.s32GrpId = nGrpId;
    dstMod.s32ChnId = 0;
    AX_SYS_UnLink(&srcMod, &dstMod);

    for (i = 0; i < nChnNum; i++) {
        srcMod.enModId = AX_ID_IVPS;
        srcMod.s32GrpId = nGrpId;
        srcMod.s32ChnId = i;

        dstMod.enModId = AX_ID_VENC;
        dstMod.s32GrpId = 0;
        dstMod.s32ChnId = i;
        AX_SYS_UnLink(&srcMod, &dstMod);
    }

    return 0;
}

static AX_PAYLOAD_TYPE_E W_SS_RtspVideoPayloadType(W_S32 encType)
{
    switch (encType) {
    case W_PT_H265:
    case W_PT_H265_PLUS:
        return PT_H265;
    case W_PT_H264:
    default:
        return PT_H264;
    }
}
AX_S32 SampleRtspInit(AX_S32 nChnNum)
{
    if (gExternParam.bEnable) {
        AX_S32 VencChn = 0;
        AX_S32 s32Ret = 0;
        char acRtspUser[32] = {0};
        char acRtspPasswd[64] = {0};
        const AX_CHAR* pRtspUser = NULL;
        const AX_CHAR* pRtspPasswd = NULL;
        AX_PAYLOAD_TYPE_E eAudioPt = W_SS_RtspAudioPayloadType(g_pStACfg.s32EncType);
        AX_U8 nAudioChnCnt = W_SS_RtspAudioChannelCount(eAudioPt);
        AX_U32 nAudioSampleRate = W_SS_RtspAudioSampleRate(g_pStACfg.s32SampleRate);
        AX_RTSP_ATTR_T stAttr[MAX_RTSP_MAX_CHANNEL_NUM];

        memset(&stAttr[0], 0x00, sizeof(stAttr));

        for (VencChn = 0; VencChn < nChnNum; VencChn++) {
            switch (VencChn)
            {
            case 0:
                stAttr[0].nChannel = VencChn;
                stAttr[0].stVideoAttr.bEnable = AX_TRUE;
                stAttr[0].stVideoAttr.ePt = W_SS_RtspVideoPayloadType(g_stVideoCfg[0].s32EncType);

                stAttr[0].stAudioAttr.bEnable = AX_TRUE;
                stAttr[0].stAudioAttr.ePt = eAudioPt;
                stAttr[0].stAudioAttr.nSampleRate = nAudioSampleRate;
                stAttr[0].stAudioAttr.nChnCnt = nAudioChnCnt;
                if (eAudioPt == PT_AAC || eAudioPt == PT_AACLC) {
                    stAttr[0].stAudioAttr.nAOT = 2; // AAC-LC
                }
                break;
            case 1:
                stAttr[1].nChannel = VencChn;
                stAttr[1].stVideoAttr.bEnable = AX_TRUE;
                stAttr[1].stVideoAttr.ePt = W_SS_RtspVideoPayloadType(g_stVideoCfg[1].s32EncType);
                stAttr[1].stAudioAttr.bEnable = AX_TRUE;
                stAttr[1].stAudioAttr.ePt = eAudioPt;
                stAttr[1].stAudioAttr.nSampleRate = nAudioSampleRate;
                stAttr[1].stAudioAttr.nChnCnt = nAudioChnCnt;
                if (eAudioPt == PT_AAC || eAudioPt == PT_AACLC) {
                    stAttr[1].stAudioAttr.nAOT = 2; // AAC-LC
                }
                break;
            case 2:
                stAttr[2].nChannel = VencChn;
                stAttr[2].stVideoAttr.bEnable = AX_TRUE;
                stAttr[2].stVideoAttr.ePt = PT_JPEG;
                break;
            default:
                break;
            }
        }

        if (W_SS_Media_GetUserPasswd(acRtspUser, sizeof(acRtspUser), acRtspPasswd, sizeof(acRtspPasswd)) == W_TRUE &&
            acRtspUser[0] != '\0' && acRtspPasswd[0] != '\0') {
            pRtspUser = acRtspUser;
            pRtspPasswd = acRtspPasswd;
            W_LOGI("RTSP authentication enabled, username=%s\n", acRtspUser);
        } else {
            W_LOGW("RTSP authentication disabled, failed to load username/password from config.\n");
        }

        s32Ret = AX_Rtsp_Init(&gExternParam.pRtspHandle, &stAttr[0], nChnNum, 0, pRtspUser, pRtspPasswd);
        if (s32Ret != 0 || gExternParam.pRtspHandle == NULL) {
            W_LOGE("AX_Rtsp_Init failed, ret:0x%x", s32Ret);
            gExternParam.pRtspHandle = NULL;
            return s32Ret != 0 ? s32Ret : -1;
        }

        s32Ret = AX_Rtsp_Start(gExternParam.pRtspHandle);
        if (s32Ret != 0) {
            W_LOGE("AX_Rtsp_Start failed, ret:0x%x", s32Ret);
            AX_Rtsp_Deinit(gExternParam.pRtspHandle);
            gExternParam.pRtspHandle = NULL;
            return s32Ret;
        }

        W_LOGI("RTSP pRtspHandle:%p nChnNum:%d", gExternParam.pRtspHandle, nChnNum);
    }

    return 0;
}

 AX_S32 SampleRtspDeInit(AX_VOID)
{
    if (gExternParam.pRtspHandle) {
        AX_Rtsp_Stop(gExternParam.pRtspHandle);
        AX_Rtsp_Deinit(gExternParam.pRtspHandle);
        gExternParam.pRtspHandle = NULL;
    }

    return 0;
}


static int SAMPLE_IVPS_Init(AX_S32 nGrpId, AX_S32 nChnNum, AX_IVPS_ROTATION_E eRotAngle)
{
    AX_S32 s32Ret = 0;
    AX_IVPS_GRP_ATTR_T stGrpAttr = { 0 };

    s32Ret = AX_IVPS_Init();
    if (AX_SUCCESS != s32Ret) {
        W_LOGE("AX_IVPS_Init failed,s32Ret:0x%x", s32Ret);
        return s32Ret;
    }

    stGrpAttr.nInFifoDepth = 4;
    stGrpAttr.ePipeline = AX_IVPS_PIPELINE_DEFAULT;
    s32Ret = AX_IVPS_CreateGrp(nGrpId, &stGrpAttr);
    if (AX_SUCCESS != s32Ret) {
        W_LOGE("AX_IVPS_CreateGrp failed,nGrp %d,s32Ret:0x%x", nGrpId, s32Ret);
        return s32Ret;
    }

#ifdef SAMPLE_IVPS_CROPRESIZE_ENABLE
    AX_S32 nChnGetId = 0;
    gPipelineAttr.nOutFifoDepth[nChnGetId] = 1;
#endif
    s32Ret = AX_IVPS_SetPipelineAttr(nGrpId, &gPipelineAttr);
    if (AX_SUCCESS != s32Ret) {
        W_LOGE("AX_IVPS_SetPipelineAttr failed,nGrp %d,s32Ret:0x%x", nGrpId, s32Ret);
        return s32Ret;
    }

#if 0
    s32Ret = AX_IVPS_StartGrp(nGrpId);
    if (AX_SUCCESS != s32Ret) {
        W_LOGE("AX_IVPS_StartGrp failed,nGrp %d,s32Ret:0x%x", nGrpId, s32Ret);
        return s32Ret;
    }
#endif
#ifdef SAMPLE_IVPS_CROPRESIZE_ENABLE
    s32Ret = IVPS_CropResizeThreadStart(nGrpId, nChnGetId);
    if (AX_SUCCESS != s32Ret) {
        W_LOGE("IVPS_CropResizeThreadStart failed,nGrp %d,s32Ret:0x%x", nGrpId, s32Ret);
        return s32Ret;
    }
#endif

    return 0;
}

static AX_S32 SAMPLE_IVPS_DeInit(AX_S32 nGrpId, AX_S32 nChnNum)
{
    AX_S32 s32Ret = 0;
    AX_S32 nChn = 0;

#ifdef SAMPLE_IVPS_CROPRESIZE_ENABLE
    IVPS_CropResizeThreadStop();
#endif

    W_LOGI("start to SAMPLE_IVPS_DeInit nGrpId:%d\n",nGrpId);

    for (nChn = 0; nChn < nChnNum; nChn++) {
        s32Ret = AX_IVPS_DisableChn(nGrpId, nChn);
        if (AX_SUCCESS != s32Ret) {
            W_LOGE("AX_IVPS_DisableChn failed,nGrp %d,nChn %d,s32Ret:0x%x", nGrpId, nChn, s32Ret);
            return s32Ret;
        }
    }

    s32Ret = AX_IVPS_StopGrp(nGrpId);
    if (AX_SUCCESS != s32Ret) {
        W_LOGE("AX_IVPS_StopGrp failed,nGrp %d,s32Ret:0x%x", nGrpId, s32Ret);
        return s32Ret;
    }

    s32Ret = AX_IVPS_DestroyGrp(nGrpId);
    if (AX_SUCCESS != s32Ret) {
        W_LOGE("AX_IVPS_DestoryGrp failed,nGrp %d,s32Ret:0x%x", nGrpId, s32Ret);
        return s32Ret;
    }

    s32Ret = AX_IVPS_Deinit();
    if (AX_SUCCESS != s32Ret) {
        W_LOGE("AX_IVPS_Deinit failed,s32Ret:0x%x", s32Ret);
        return s32Ret;
    }

    return 0;
}
static AX_S32 W_SS_BaseModuleInit(W_ST_VidEncCfg *pStMainCfg, W_ST_VidEncCfg *pStSubCfg, W_ST_ISPCfg *pStIspCfg,W_ST_AlarmCfg *pStAlarmCfg)
{
    AX_S32 s32Ret=AX_SUCCESS;
    COMMON_SYS_ARGS_T tCommonArgs = {0};
    COMMON_SYS_ARGS_T tPrivArgs = {0};

     /************************************************
     *  内存与系统初始化
     *************************************************/
    __sample_case_config(&tVinParam, &tCommonArgs, &tPrivArgs);

    //SYS Init
    s32Ret=COMMON_SYS_Init(&tCommonArgs);
    if (s32Ret) {
        W_LOGE("COMMON_SYS_Init fail, ret:0x%x", s32Ret);
    }
        /* link init */
    s32Ret = SAMPLE_SYS_LinkInit(tVinParam.nGrpId, tVinParam.nOutChnNum);
    if (s32Ret) {
        W_LOGE("SAMPLE_SYS_LinkInit failed, ret:0x%x", s32Ret);
    }

    /* IVPS init */
    s32Ret = SAMPLE_IVPS_Init(tVinParam.nGrpId, tVinParam.nOutChnNum, tVinParam.eRotAngle);
    if (AX_SUCCESS != s32Ret) {
        W_LOGE("SAMPLE_IVPS_Init failed, ret:0x%x", s32Ret);
    }
    AX_U16 au16Widths[3]={0};
    AX_U16 au16Heights[3]={0}; 
    AX_PAYLOAD_TYPE_E aenPayloadTypes[3];
    au16Widths[0] = pStMainCfg->s32Width;
    au16Heights[0] = pStMainCfg->s32Height;
    au16Widths[1] = pStSubCfg->s32Width;
    au16Heights[1] = pStSubCfg->s32Height;
    au16Widths[2] = pStSubCfg->s32Width;
    au16Heights[2] = pStSubCfg->s32Height;
    aenPayloadTypes[0] = W_SS_VideoPayloadType(pStMainCfg->s32EncType);
    aenPayloadTypes[1] = W_SS_VideoPayloadType(pStSubCfg->s32EncType);
    aenPayloadTypes[2] = PT_JPEG;

    s32Ret = SAMPLE_VencJencInit_ADV(3, 0, au16Widths, au16Heights,  aenPayloadTypes, AX_FALSE);
    if (AX_SUCCESS != s32Ret) {
        W_LOGE("SAMPLE_VencJencInit_ADV failed, s32Ret=0x%x", s32Ret);
        return s32Ret;
    }

    g_bJpegVencChnInited = AX_TRUE;
    W_LOGI("VENC init success: 3 channels (H26x, H26x, JPEG) allocated.");
    s32Ret = AX_IVPS_StartGrp(tVinParam.nGrpId);
    if (s32Ret) {
        W_LOGE("AX_IVPS_StartGrp failed 0x%x, g_grp:%d\n", s32Ret,tVinParam.nGrpId);
    }
    /* Cam Init */
    s32Ret = COMMON_CAM_Init();
    if (s32Ret) {
        W_LOGE("COMMON_CAM_Init fail, ret:0x%x", s32Ret);
    }

    s32Ret = COMMON_CAM_PrivPoolInit(&tPrivArgs);
    if (s32Ret) {
        W_LOGE("COMMON_CAM_PrivPoolInit fail, ret:0x%x", s32Ret);
    }
    /* Cam Open */
    s32Ret = COMMON_CAM_Open(&gCams[0], tCommonArgs.nCamCnt);
    if (s32Ret) {
        W_LOGE("COMMON_CAM_Open fail, ret:0x%x", s32Ret);
    }
    s32Ret = COMMON_NT_Init(6000, 8082);
    if (s32Ret) {
        W_LOGE("COMMON_NT_Init fail, ret:0x%x", s32Ret);
    }

    /* update pipe attribute */
    for (AX_S32 i = 0; i < tCommonArgs.nCamCnt; i++) {
        for (AX_S32 j = 0; j < gCams[i].tDevBindPipe.nNum; j++) {
            W_LOGI("gCams[%d].tDevBindPipe.nNum:%d,j:%d,pipeid:%d\n", i, gCams[i].tDevBindPipe.nNum,j,gCams[i].tDevBindPipe.nPipeId[j]);
            COMMON_NT_UpdateSource(gCams[i].tDevBindPipe.nPipeId[j]);
        }
    }
    return AX_SUCCESS;
}

static AX_S32 W_SS_BaseModuleDeInit()
{
    AX_S32 s32Ret = AX_SUCCESS;

    W_LOGI("Axera BaseModuleDeInit Start (Cleanup)...\n");
     if (g_bJpegVencChnInited == AX_TRUE) {
        //COMMON_VENC_Stop(W_VENC_CHNID_JPEG);
        g_bJpegVencChnInited = AX_FALSE;
    }
    SAMPLE_VencDeinit(); 
    W_LOGI("Axera VENC Cleaned.");

    SampleLinkDeInit(tVinParam.nGrpId, 3);
    W_LOGI("Axera System UnLink Finished.\r\n");

    SAMPLE_IVPS_DeInit(tVinParam.nGrpId, 3);
    W_LOGI("Axera IVPS Cleaned.\r\n");

    // 停止并关闭 Sensor/MIPI
    COMMON_CAM_Close(&gCams[0], 1); // 1 代表单路摄像头
    // 销毁底层资源
    COMMON_CAM_Deinit();
    W_LOGI("Axera VIN/ISP/Sensor Cleaned.\r\n");

    //退出系统与释放内存池 (SYS/POOL)
    COMMON_SYS_DeInit();
    W_LOGI("Axera SYS/POOL Released. Exit.\r\n");
    return AX_SUCCESS;
}



W_VOID W_SS_Video_FeedHeartbeat(W_S32 s32VideoChn)
{
    if (s32VideoChn < 0 || s32VideoChn >= W_MAX_VENC_NUM) {
        return;
    }

    g_stVideoState[s32VideoChn].videoBeatCntNow++;
}

extern "C" W_BOOL W_SS_Video_PublishFrame(W_S32 s32VideoChn,
                               const AX_U8 *pBuf,
                               AX_U32 u32Len,
                               AX_U64 u64Pts,
                               AX_BOOL bIFrame)
{
    if (s32VideoChn < 0 || s32VideoChn >= W_MAX_VENC_NUM) {
        return W_FALSE;
    }

    W_SS_Video_STATE_ST *pstVideoState = &g_stVideoState[s32VideoChn];
    if (pstVideoState->pcQueue == nullptr) {
        return W_FALSE;
    }

    if (pstVideoState->pcQueue->subscribe_is_empty()) {
        return W_TRUE;
    }

    w_frame_packet *frame_packet = new w_frame_packet;
    if (!frame_packet) {
        return W_FALSE;
    }

    memset(frame_packet, 0, sizeof(*frame_packet));
    frame_packet->size = u32Len;
    frame_packet->data = (char *)malloc(u32Len);
    if (!frame_packet->data) {
        delete frame_packet;
        return W_FALSE;
    }

    memcpy(frame_packet->data, pBuf, u32Len);
    frame_packet->stamp.tv_sec = u64Pts / 1000000ULL;
    frame_packet->stamp.tv_usec = u64Pts % 1000000ULL;
    frame_packet->bIFrame = bIFrame;
    frame_packet->chn = s32VideoChn;

    FramePacketPtr sptrFrame(frame_packet, [](w_frame_packet *p) {
        if (p) {
            if (p->data) free(p->data);
            delete p;
        }
    });

    pstVideoState->pcQueue->produce(sptrFrame);
    return W_TRUE;
}
W_BOOL W_SS_Video_FrameConsume(size_t cid, W_S32 s32VideoChn, std::function<void(FramePacketPtr&)> callback)
{
    W_SS_Video_STATE_ST *pstVideoState = (W_SS_Video_STATE_ST *)&g_stVideoState[s32VideoChn];

    if (nullptr == pstVideoState->pcQueue)
    {
        W_LOGE("Stream_Task%d no ProducerConsumer Queue\n", s32VideoChn);
        return W_FALSE;
    }

    /* 消费 */
    FramePacketPtr sptrFrame = pstVideoState->pcQueue->consume(cid, callback);
    if (nullptr ==  sptrFrame)
    {
        return W_FALSE;
    }

    return W_TRUE;
}

size_t W_SS_Video_Subscribe(W_S32 s32VideoChn)
{
    W_SS_Video_STATE_ST *pstVideoState = (W_SS_Video_STATE_ST *)&g_stVideoState[s32VideoChn];

    if (nullptr == pstVideoState->pcQueue)
    {
        W_LOGE("Stream_Task%d no ProducerConsumer Queue\n", s32VideoChn);
        return -1;
    }

    /* 订阅 */
    return pstVideoState->pcQueue->subscribe();
}

W_VOID W_SS_Video_Unsubscribe(size_t cid, W_S32 s32VideoChn)
{
    W_SS_Video_STATE_ST *pstVideoState = (W_SS_Video_STATE_ST *)&g_stVideoState[s32VideoChn];

    if (nullptr == pstVideoState->pcQueue)
    {
        W_LOGE("Stream_Task%d no ProducerConsumer Queue\n", s32VideoChn);
        return;
    }

    /* 取消订阅 */
    pstVideoState->pcQueue->unsubscribe(cid);
}
int W_SS_Video_GetVencRes(W_S32 s32Chn, W_S32 *pS32Width, W_S32 *pS32Height)
{
    if (s32Chn == W_VENC_CHNID_MAIN) // 主码流
    {
        /* 从 gPipelineAttr.tFilter[1][0] (Channel 0 Filter 0) 获取分辨率 */
        *pS32Width = gPipelineAttr.tFilter[1][0].nDstPicWidth;
        *pS32Height = gPipelineAttr.tFilter[1][0].nDstPicHeight;
        W_LOGD("GetVencRes Main Chn0: %dx%d\n", *pS32Width, *pS32Height);
    }
    else if (s32Chn == W_VENC_CHNID_SUB) // 子码流
    {
        /* 从 gPipelineAttr.tFilter[2][0] (Channel 1 Filter 0) 获取分辨率 */
        *pS32Width = gPipelineAttr.tFilter[2][0].nDstPicWidth;
        *pS32Height = gPipelineAttr.tFilter[2][0].nDstPicHeight;
        W_LOGD("GetVencRes Sub Chn1: %dx%d\n", *pS32Width, *pS32Height);
    }
    else if (s32Chn == W_VENC_CHNID_JPEG) // 抓拍流
    {
        /* 从 gPipelineAttr.tFilter[3][0] (Channel 2 Filter 0) 获取分辨率 */
        *pS32Width = gPipelineAttr.tFilter[2][0].nDstPicWidth;
        *pS32Height = gPipelineAttr.tFilter[2][0].nDstPicHeight;
        W_LOGD("GetVencRes JPEG Chn2: %dx%d\n", *pS32Width, *pS32Height);
    }
    else
    {
        W_LOGE("W_SS_Video_GetVencRes invalid chn:%d\n", s32Chn);
        return -1;
    }

    /* 检查获取到的分辨率是否有效 */
    if (*pS32Width <= 0 || *pS32Height <= 0) {
        W_LOGE("W_SS_Video_GetVencRes got invalid resolution %dx%d for chn:%d\n", 
               *pS32Width, *pS32Height, s32Chn);
        return -1;
    }
    return 0;
}

W_BOOL W_SS_Video_Start(W_ST_VidEncCfg *pStMainCfg, W_ST_VidEncCfg *pStSubCfg, W_ST_AlarmCfg* pStAlarmCfg, W_ST_ISPCfg *pStIspCfg)
{
    gExternParam.bEnable=AX_TRUE;
    W_BOOL bRet = W_FALSE;
    g_bSnapshotPipelineReady = AX_FALSE;
    g_bFirstSnapshotDone = AX_FALSE;
    memcpy(&g_stVideoCfg[0], pStMainCfg, sizeof(W_ST_VidEncCfg));
    memcpy(&g_stVideoCfg[1], pStSubCfg, sizeof(W_ST_VidEncCfg));

    if(W_SS_BaseModuleInit(pStMainCfg, pStSubCfg, pStIspCfg,pStAlarmCfg) != AX_SUCCESS)
    {
        W_LOGE("STUB_BaseModuleInit fail.\n");
        goto W_SS_VIDEO_START_INIT_BASE_MODULE_FAIL_EXIT;
    }

#if ENABLE_VENC_JPEG
    if(W_SS_Jpeg_Start() != W_TRUE)
    {
        W_LOGE("W_SS_Jpeg_Start fail.\n");
        goto W_SS_VIDEO_START_JPEG_START_FAIL_EXIT;
    }
#endif

#if ENABLE_SS_MD
    if(W_SS_Md_Start(pStAlarmCfg) != W_TRUE)
    {
        W_LOGE("W_SS_Md_Start fail.\n");
        goto W_SS_VIDEO_START_MD_START_FAIL_EXIT;
    }
#endif

    g_stVideoState[0].videoDataVencChn = W_VENC_CHNID_MAIN;
    g_stVideoState[0].videoDataExit = W_FALSE;
    g_stVideoState[0].videoDataFormat = pStMainCfg->s32EncType;
    g_stVideoState[0].videoBeatCntNow = 0;
    g_stVideoState[0].videoBeatCntPre = 0;
    g_stVideoState[0].videoFrameRate = pStMainCfg->s32FPS;
    g_stVideoState[0].pcQueue = nullptr;

    g_stVideoState[1].videoDataVencChn = W_VENC_CHNID_SUB;
    g_stVideoState[1].videoDataExit = W_FALSE;
    g_stVideoState[1].videoDataFormat = pStSubCfg->s32EncType;
    g_stVideoState[1].videoBeatCntNow = 0;
    g_stVideoState[1].videoBeatCntPre = 0;
    g_stVideoState[1].videoFrameRate = pStSubCfg->s32FPS;
    g_stVideoState[1].pcQueue = nullptr;
    g_stVideoState[0].pcQueue = new ProducerConsumer<FramePacketPtr>;
    if (nullptr == g_stVideoState[0].pcQueue)
    {
        W_LOGE("new video queue 0 fail.\n");
        goto W_SS_VIDEO_START_VIDEO_QUEUE_0_FAIL_EXIT;
    }

    g_stVideoState[1].pcQueue = new ProducerConsumer<FramePacketPtr>;
    if (nullptr == g_stVideoState[1].pcQueue)
    {
        W_LOGE("new video queue 1 fail.\n");
        delete g_stVideoState[0].pcQueue;
        g_stVideoState[0].pcQueue = nullptr;
        goto W_SS_VIDEO_START_VIDEO_QUEUE_1_FAIL_EXIT;
    }

    return W_TRUE;

W_SS_VIDEO_START_VIDEO_QUEUE_1_FAIL_EXIT:
W_SS_VIDEO_START_VIDEO_QUEUE_0_FAIL_EXIT:

#if ENABLE_SS_MD
    W_SS_Md_Stop();
W_SS_VIDEO_START_MD_START_FAIL_EXIT:
#endif

#if ENABLE_VENC_JPEG
    W_SS_Jpeg_Stop();
W_SS_VIDEO_START_JPEG_START_FAIL_EXIT:
#endif

    W_SS_BaseModuleDeInit();

W_SS_VIDEO_START_INIT_BASE_MODULE_FAIL_EXIT:
    return W_FALSE;
}


W_BOOL W_SS_Video_Stop()
{
#if ENABLE_SS_MD
    W_SS_Md_Stop();
#endif

#if ENABLE_VENC_JPEG
    W_SS_Jpeg_Stop();
#endif

    for (int i = 0; i < 2; i++)
    {
        if (g_stVideoState[i].pcQueue)
        {
            g_stVideoState[i].pcQueue->shutdown();
            delete g_stVideoState[i].pcQueue;
            g_stVideoState[i].pcQueue = nullptr;
        }
    }

    W_SS_BaseModuleDeInit();

    memset(&g_stVideoState, 0, sizeof(g_stVideoState));

    return W_TRUE;
}

W_BOOL W_SS_Video_IsAlive()
{
    if ((g_stVideoState[0].videoBeatCntPre == g_stVideoState[0].videoBeatCntNow)
        || (g_stVideoState[1].videoBeatCntPre == g_stVideoState[1].videoBeatCntNow)
#if ENABLE_SS_MD
        || (g_stMdState.mdProducerBeatCntPre == g_stMdState.mdProducerBeatCntNow)
        || (g_stMdState.mdConsumerBeatCntPre == g_stMdState.mdConsumerBeatCntNow)
#endif
    ) {
        W_LOGE("v0Pre:%d, v0Now:%d, v1Pre:%d, v1Now:%d"
#if ENABLE_SS_MD
            ", mdProdPre:%d, mdProdNow:%d, mdConsPre:%d, mdConsNow:%d"
#endif
            "\n",
            g_stVideoState[0].videoBeatCntPre, g_stVideoState[0].videoBeatCntNow,
            g_stVideoState[1].videoBeatCntPre, g_stVideoState[1].videoBeatCntNow
#if ENABLE_SS_MD
            , g_stMdState.mdProducerBeatCntPre, g_stMdState.mdProducerBeatCntNow,
            g_stMdState.mdConsumerBeatCntPre, g_stMdState.mdConsumerBeatCntNow
#endif
        );
        return W_FALSE;
    }

    g_stVideoState[0].videoBeatCntPre = g_stVideoState[0].videoBeatCntNow;
    g_stVideoState[1].videoBeatCntPre = g_stVideoState[1].videoBeatCntNow;
#if ENABLE_SS_MD
    g_stMdState.mdProducerBeatCntPre = g_stMdState.mdProducerBeatCntNow;
    g_stMdState.mdConsumerBeatCntPre = g_stMdState.mdConsumerBeatCntNow;
#endif
    return W_TRUE;
}

W_BOOL W_SS_SysInit()
{
    return AX_SYS_Init() == AX_SUCCESS ? W_TRUE : W_FALSE;
}

W_BOOL W_SS_SysExit()
{
    return AX_SYS_Deinit() == AX_SUCCESS ? W_TRUE : W_FALSE;
}

W_BOOL W_SS_Video_SetOrien(W_BOOL bMirror, W_BOOL bFlip)
{
    AX_S32 s32Ret=0;
    AX_U8 nPipeId=0;
    AX_VIN_CHN_ID_E eChnId = AX_VIN_CHN_ID_MAIN; 
    s32Ret=AX_VIN_SetPipeMirror(nPipeId,bMirror == W_TRUE?AX_TRUE:AX_FALSE);
    if(s32Ret!=0){
        W_LOGE("AX_VIN_SetPipeMirror failed,ret=0x%x",s32Ret);
        return W_FALSE;
    }
    s32Ret=AX_VIN_SetChnFlip(nPipeId,eChnId,bFlip == W_TRUE?AX_TRUE:AX_FALSE);
    if(s32Ret!=0){
        W_LOGE("AX_VIN_SetChnFlip failed,ret=0x%x",s32Ret);
        return W_FALSE;
    }
    W_LOGI("SetOrien mirror=%d flip=%d\n", bMirror, bFlip);

    return W_TRUE;
}

W_S32 W_SS_Video_Snapshot(W_S8 *ps8FileName)
{
    W_S32 s32Ret = -1;
#if ENABLE_VENC_JPEG
    pthread_mutex_lock(&g_stJpegState.jpegMutex);
    W_SS_Video_WaitSnapshotReady();
    s32Ret = W_SS_Jpeg_SaveFile(ps8FileName);
    pthread_mutex_unlock(&g_stJpegState.jpegMutex);
#endif

    return s32Ret;
}

W_BOOL W_SS_Video_RequestIDR(W_S32 s32ChnId)
{
    AX_S32 s32Ret = AX_VENC_RequestIDR((VENC_CHN)s32ChnId, AX_TRUE);

    if (s32Ret == AX_SUCCESS) {
        return W_TRUE;
    } else {
        W_LOGE("AX_VENC_RequestIDR chn%d failed, ret:0x%x\n", s32ChnId, s32Ret);
        return W_FALSE;
    }
}

W_S32 W_SS_Video_SetParams(W_ST_VidEncCfg *pStMainCfg, W_ST_VidEncCfg *pStSubCfg)
{
    AX_S32 s32Ret = AX_SUCCESS;
    AX_VENC_CHN_ATTR_T stVencAttr;
    AX_IVPS_CHN_ATTR_T stIvpsAttr;
    W_ST_VidEncCfg *pCfg = NULL;
    AX_U32 u32BitRateTmp = 0;

    W_LOGI("Axera Video_SetParams Start...");

    /* 
     * 在爱芯平台，修改分辨率或编码协议最稳妥的方法是：
     * 1. 停止 VENC 接收帧
     * 2. 更新 IVPS 通道属性（分辨率）
     * 3. 更新 VENC 通道属性（协议、码率、GOP）
     * 4. 重新开始接收帧
     */

    for (int i = 0; i < 2; i++) // 循环处理主码流(0)和子码流(1)
    {
        VENC_CHN VeChn = i;
        IVPS_CHN IvpsChn = i; // 假设 IVPS 通道号与 VENC 通道号对应
        pCfg = (i == 0) ? pStMainCfg : pStSubCfg;

        // 1. 停止编码通道接收图像
        AX_VENC_StopRecvFrame(VeChn);

        // 2. 获取并修改 IVPS 通道输出分辨率
        // 对应你 gPipelineAttr 中的 Channel 0 和 Channel 1
        memset(&stIvpsAttr, 0, sizeof(AX_IVPS_CHN_ATTR_T));
        s32Ret = AX_IVPS_GetChnAttr(tVinParam.nGrpId,IvpsChn, 0x00, &stIvpsAttr);
        if (s32Ret == AX_SUCCESS) {
            stIvpsAttr.nDstPicWidth  = pCfg->s32Width;
            stIvpsAttr.nDstPicHeight = pCfg->s32Height;
            stIvpsAttr.nDstPicStride = pCfg->s32Width; // 4M/720P通常不需要特殊对齐
            AX_IVPS_SetChnAttr(tVinParam.nGrpId, IvpsChn, 0x00,& stIvpsAttr);
        }

        // 3. 修改 VENC 编码属性
        memset(&stVencAttr, 0, sizeof(AX_VENC_CHN_ATTR_T));
        s32Ret = AX_VENC_GetChnAttr(VeChn, &stVencAttr);
        if (s32Ret != AX_SUCCESS) {
            W_LOGE("AX_VENC_GetChnAttr chn%d failed: 0x%x", VeChn, s32Ret);
            continue;
        }

        // 3.1 协议切换 (H264 <-> H265)
        if (pCfg->s32EncType == W_PT_H265 || pCfg->s32EncType == W_PT_H265_PLUS) {
            stVencAttr.stVencAttr.enType = PT_H265;
        } else {
            stVencAttr.stVencAttr.enType = PT_H264;
        }

        // 3.2 分辨率同步
        stVencAttr.stVencAttr.u32PicWidthSrc  = pCfg->s32Width;
        stVencAttr.stVencAttr.u32PicHeightSrc = pCfg->s32Height;

        // 3.3 码率控制 (RC) 逻辑转换
        if (pCfg->s32EncType == W_PT_H265_PLUS) {
            stVencAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_H265CVBR;
            stVencAttr.stRcAttr.stH265CVbr.u32Gop = pCfg->s32Gop;
            stVencAttr.stRcAttr.stH265CVbr.u32MaxBitRate = pCfg->s32Bitrate * 1024;
            stVencAttr.stRcAttr.stFrameRate.fSrcFrameRate = (AX_F32)pCfg->s32FPS;
            stVencAttr.stRcAttr.stFrameRate.fDstFrameRate = (AX_F32)pCfg->s32FPS;
        } 
        else if (pCfg->s32EncType == W_PT_H265) {
            stVencAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_H265CBR;
            stVencAttr.stRcAttr.stH265Cbr.u32Gop = pCfg->s32Gop;
            stVencAttr.stRcAttr.stH265Cbr.u32BitRate = pCfg->s32Bitrate * 1024;
            stVencAttr.stRcAttr.stFrameRate.fSrcFrameRate = (AX_F32)pCfg->s32FPS;
            stVencAttr.stRcAttr.stFrameRate.fDstFrameRate = (AX_F32)pCfg->s32FPS;
        } 
        else {
            stVencAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_H264CBR;
            stVencAttr.stRcAttr.stH264Cbr.u32Gop = pCfg->s32Gop;
            stVencAttr.stRcAttr.stH264Cbr.u32BitRate = pCfg->s32Bitrate * 1024;
            stVencAttr.stRcAttr.stFrameRate.fSrcFrameRate = (AX_F32)pCfg->s32FPS;
            stVencAttr.stRcAttr.stFrameRate.fDstFrameRate = (AX_F32)pCfg->s32FPS;
        }
        W_LOGE("pCfg->s32FPS: %d", pCfg->s32FPS);
        // 4. 应用新属性 (如果协议变了，SDK内部会自动处理重置)
        s32Ret = AX_VENC_SetChnAttr(VeChn, &stVencAttr);
        if (s32Ret != AX_SUCCESS) {
            W_LOGE("AX_VENC_SetChnAttr chn%d failed: 0x%x", VeChn, s32Ret);
        }

        // 5. 重新开始接收并编码
        AX_VENC_RECV_PIC_PARAM_T stRecvParam = {.s32RecvPicNum = -1};
        AX_VENC_StartRecvFrame(VeChn, &stRecvParam);
    }

    // 同步更新业务层全局变量
    memcpy(&g_stVideoCfg[0], pStMainCfg, sizeof(W_ST_VidEncCfg));
    memcpy(&g_stVideoCfg[1], pStSubCfg, sizeof(W_ST_VidEncCfg));
    g_stVideoState[0].videoFrameRate = pStMainCfg->s32FPS;
    g_stVideoState[1].videoFrameRate = pStSubCfg->s32FPS;
    W_LOGE("set__pStMainCfg->s32FPS=%d\n",pStMainCfg->s32FPS);
    W_LOGE("set__pStSubCfg->s32FPS=%d\n",pStSubCfg->s32FPS);
    W_LOGI("Axera Video_SetParams Finished.");
    return 0;
}

int W_Video_MDCfgToJson(const W_DEV_MD_CFG_S *pstMdCfg, char **pJson)
{
    if (pstMdCfg == NULL || pJson == NULL) {
        return -1;
    }
    uint32_t i;
    json j, rectArray=json::array();
    j["enable"] = pstMdCfg->u8Enable;
    j["level"] = pstMdCfg->u8Level;
    j["alarmKeepTime"] = pstMdCfg->u8AlarmKeepTime;
    j["rectNum"] = pstMdCfg->u32RectNum;
    for (i = 0; i < pstMdCfg->u32RectNum; i++) {
        json jRect;
        jRect["x"] = pstMdCfg->struRect[i].u32X;
        jRect["y"] = pstMdCfg->struRect[i].u32Y;
        jRect["width"] = pstMdCfg->struRect[i].u32Width;
        jRect["height"] = pstMdCfg->struRect[i].u32Height;
        rectArray.push_back(jRect);
    }
    j["rect"] = rectArray;
    j["seg"]["open"] = pstMdCfg->struSeg.u8Open;
    j["seg"]["beginSec"] = pstMdCfg->struSeg.u32BeginSec;
    j["seg"]["endSec"] = pstMdCfg->struSeg.u32EndSec;
    j["activeCells"] = pstMdCfg->as8ActiveCells;

    int len = strlen(j.dump().c_str());
    *pJson = (char *)malloc(len + 1);
    if (*pJson == NULL) {
        return -1;
    }
    memset(*pJson, 0, len + 1);
    strncpy(*pJson, j.dump().c_str(), len);
    return 0;
}

int W_Video_JsonToMDCfg(const char *pJson, W_DEV_MD_CFG_S *pstMdCfg)
{
    uint32_t i;
    if (pstMdCfg == NULL) {
        return -1;
    }

    try {
        json j = json::parse(pJson);

        pstMdCfg->u8Enable = j["enable"].get<uint8_t>();
        pstMdCfg->u8Level = j["level"].get<uint8_t>();
        pstMdCfg->u8AlarmKeepTime = j["alarmKeepTime"].get<uint8_t>();
        pstMdCfg->u32RectNum = j["rectNum"].get<uint32_t>();
        for (i = 0; i < pstMdCfg->u32RectNum; i++) {
            pstMdCfg->struRect[i].u32X = j["rect"][i]["x"].get<uint32_t>();
            pstMdCfg->struRect[i].u32Y = j["rect"][i]["y"].get<uint32_t>();
            pstMdCfg->struRect[i].u32Width = j["rect"][i]["width"].get<uint32_t>();
            pstMdCfg->struRect[i].u32Height = j["rect"][i]["height"].get<uint32_t>();
        }
        pstMdCfg->struSeg.u8Open = j["seg"]["open"].get<uint8_t>();
        pstMdCfg->struSeg.u32BeginSec = j["seg"]["beginSec"].get<uint32_t>();
        pstMdCfg->struSeg.u32EndSec = j["seg"]["endSec"].get<uint32_t>();
        snprintf(pstMdCfg->as8ActiveCells, sizeof(pstMdCfg->as8ActiveCells), "%s", j["activeCells"].get<std::string>().c_str());
    }
    catch (std::exception& e)
    {
        W_LOGW("exception: %s, use default config\n", e.what());
        memset(pstMdCfg, 0, sizeof(W_DEV_MD_CFG_S));
    }

    return 0;
}

int32_t W_Video_ReadJosnFile(const char *filename, char *strJson, int len)
{
	if (!filename) {
		goto DEFAULT_CONFIG;
	}

	memset(strJson, 0, len);
	try {
		json j;
		std::ifstream is(filename);
		is >> j;
		strncpy(strJson, j.dump().c_str(), len-1);
		is.close();
	}
	catch (std::exception& e)
	{
		W_LOGW("exception: %s, use default config\n", e.what());
		goto DEFAULT_CONFIG;
	}
	return W_SUCC;

DEFAULT_CONFIG:
	strncpy(strJson, "{}", len-1);
	return W_SUCC;
}

int32_t W_Video_WriteJsonFile(const char *filename, const char *strJson)
{
	if (!filename || !strJson || strlen(strJson) == 0) {
		return W_FAIL;
	}

	try {
		char tmpfile[128] = {0};
		snprintf(tmpfile, sizeof(tmpfile), "/tmp/alarm_md_%u.tmp", W_SysGetMsec());
		json j = json::parse(strJson, nullptr, false);
		std::ofstream os(tmpfile);
		os << j;
		os.flush();
		os.close();

		/* 强制写入磁盘 */
		int fd = open(tmpfile, O_RDWR);
		fsync(fd);
		close(fd);

		OVOConfCpFile2ConfMTD(filename, tmpfile);
		unlink(tmpfile);
	}
	catch (std::exception& e)
	{
		W_LOGE("exception: %s\n", e.what());
		return W_FAIL;
	}

	return W_SUCC;
}

int W_Video_DNCfgToJson(const W_ST_DayNightCfg *pstDNCfg, char **pJson)
{
    if (pstDNCfg == NULL || pJson == NULL) {
        return -1;
    }
    json j;
    j["switchMode"] = pstDNCfg->s32SwitchMode;
    j["lightMode"] = pstDNCfg->s32LightMode;
    j["sensitivity"] = pstDNCfg->s32Sensitivity;
    j["beginTime"] = pstDNCfg->as8BeginTime;
    j["endTime"] = pstDNCfg->as8EndTime;

    int len = strlen(j.dump().c_str());
    *pJson = (char *)malloc(len + 1);
    if (*pJson == NULL) {
        return -1;
    }
    memset(*pJson, 0, len + 1);
    strncpy(*pJson, j.dump().c_str(), len);
    return 0;
}

int W_Video_JsonToDNCfg(const char *pJson, W_ST_DayNightCfg *pstDNCfg)
{
    uint32_t i;
    if (pstDNCfg == NULL) {
        return -1;
    }

    try {
        json j = json::parse(pJson);
        pstDNCfg->s32SwitchMode = j["switchMode"].get<int>();
        pstDNCfg->s32LightMode = j["lightMode"].get<int>();
        pstDNCfg->s32Sensitivity = j["sensitivity"].get<int>();
        snprintf(pstDNCfg->as8BeginTime, sizeof(pstDNCfg->as8BeginTime), "%s", j["beginTime"].get<std::string>().c_str());
        snprintf(pstDNCfg->as8EndTime, sizeof(pstDNCfg->as8EndTime), "%s", j["endTime"].get<std::string>().c_str());
    }
    catch (std::exception& e)
    {
        W_LOGW("exception: %s, use default config\n", e.what());
        return -1;
    }

    return 0;
}
