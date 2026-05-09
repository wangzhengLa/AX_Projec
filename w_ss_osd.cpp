#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <pthread.h>
#include <poll.h>
#include <unistd.h>
#include <sys/prctl.h>
#include <libgen.h>

#include "w_log.h"
#include "w_frame.h"
#include "w_flv.h"
#include "w_msg.h"
#include "w_msg_ipc.h"
#include "w_queue.h"

#include "w_ss.h"
#include "w_ss_video.h"
#include "w_ss_audio.h"
#include "osd_server.h"

#include "text_bitmap.h"
#include <wchar.h>

#include "ax_base_type.h"
#include "ax_ivps_api.h"
// #include "st_common_font.h"
// #include "st_common_rgn.h"

#define MAIN_STREAM_WIDTH  2560
#define MAIN_STREAM_HEIGHT 1440

typedef struct{
    AX_U32      u32Width;               // bitMap 宽度 (时间戳的宽度要结合各个字符宽度累加计�?
    AX_U32      u32Height;              // bitMap 高度
    AX_VOID*      ptrData;                // bitMap 数据,直接用于贴图(时间戳需要用预存数据进行构建)
    AX_VOID*      ptrTimeEle[13];         // 0~9,:,-,<blank> ,取的时�?冒号下标�?0�? 减号下标�?1�?空格下标�?2�?    
    AX_U32      u32TimeEleWidth[13];    // 0~9,:,-,<blank> �?bitMap 宽度
}W_SS_OSD_PRE_DATA;

typedef struct {
    pthread_mutex_t Osdmutex;
    AX_U32          u32Color;
} W_ST_DrawText_Attr_t;
typedef struct
{
    W_S32                           osdBeatCntPre;
    W_S32                           osdBeatCntNow;
    pthread_t                       pt;
    W_BOOL                          bThreadExit;
    W_BOOL                          bCheckUpdated;
    W_BOOL                          bUpdated[W_MAX_OSD_NUM];
    pthread_mutex_t                 mtxUpdate;
    pthread_cond_t                  cvUpdate;
    W_BOOL                          bThreadSyncInited;
    W_ST_OSDCfg                     stOsdConfig;
    W_ST_DrawText_Attr_t            stDrawTextAttr[W_MAX_OSD_NUM];
    W_SS_OSD_PRE_DATA               stPreData[W_MAX_OSD_NUM];
    IVPS_RGN_HANDLE                 hRgn[W_MAX_OSD_NUM];
    W_BOOL                          bRgnAttached[W_MAX_OSD_NUM];
    W_BOOL                          bMutexInited[W_MAX_OSD_NUM];
} W_SS_OSD_ST;

/**
 * 0 - SCL port for h26x
 * 1 - SCL port for jpeg
**/
#define W_OSD_PORT_SCL1 0
#define W_OSD_PORT_VENC_H26X_MAIN 1
#define W_OSD_PORT_VENC_H26X_SUB 2
#define W_OSD_PORT_SIZE 3
#define W_OSD_PORT_START W_OSD_PORT_SCL1
#define W_OSD_PORT_END   W_OSD_PORT_VENC_H26X_SUB
static W_SS_OSD_ST g_stSSOsdCfg[W_OSD_PORT_SIZE];
static W_BOOL g_bOsdStateInited = W_FALSE;
static W_BOOL g_bOsdPaletteInited = W_FALSE;
static W_BOOL g_bJpegOsdReady = W_FALSE;


static void W_SS_OSD_InitState()
{
    if (g_bOsdStateInited == W_TRUE)
    {
        return;
    }

    for (int port = 0; port < W_OSD_PORT_SIZE; ++port)
    {
        for (int i = 0; i < W_MAX_OSD_NUM; ++i)
        {
            g_stSSOsdCfg[port].hRgn[i] = AX_IVPS_INVALID_REGION_HANDLE;
            g_stSSOsdCfg[port].bRgnAttached[i] = W_FALSE;
            g_stSSOsdCfg[port].bMutexInited[i] = W_FALSE;
        }
        g_stSSOsdCfg[port].bThreadSyncInited = W_FALSE;
    }

    g_bOsdStateInited = W_TRUE;
}

static AX_U32 W_SS_OSD_AlignUp(AX_U32 value, AX_U32 align)
{
    return (align == 0) ? value : ((value + align - 1) / align * align);
}


static void W_SS_OSD_AlignRightInRegion(W_ST_IPCSSOSDRGN *pstOsdRgn, W_S32 s32BmpWidth)
{
    if (!pstOsdRgn || s32BmpWidth <= 0)
    {
        return;
    }

    if (pstOsdRgn->width > s32BmpWidth)
    {
        pstOsdRgn->positonX += (pstOsdRgn->width - s32BmpWidth);
    }
}


static AX_S32 W_SS_OSD_InitPalette()
{
    if (g_bOsdPaletteInited == W_TRUE)
    {
        return AX_SUCCESS;
    }

    AX_IVPS_PALETTE_TABLE_T stPalette;
    memset(&stPalette, 0, sizeof(stPalette));

    stPalette.atElement[0].nAlpha = 0;
    stPalette.atElement[1].nAlpha = 255;
    stPalette.atElement[1].nRed = 255;
    stPalette.atElement[1].nGreen = 255;
    stPalette.atElement[1].nBlue = 255;


    AX_S32 s32Ret = AX_IVPS_RGN_PaletteTableSet(&stPalette);
    if (s32Ret != AX_SUCCESS)
    {
        W_LOGE("AX_IVPS_RGN_PaletteTableSet failed, ret:0x%x\n", s32Ret);
        return s32Ret;
    }

    g_bOsdPaletteInited = W_TRUE;
    return AX_SUCCESS;
}


static void W_SS_OSD_ClipPosition(W_ST_IPCSSOSDRGN *pstOsdRgn, W_S32 s32VencWidth, W_S32 s32VencHeight,
                                  W_S32 s32BmpWidth, W_S32 s32BmpHeight)
{
    if (!pstOsdRgn)
    {
        return;
    }

    if (pstOsdRgn->positonX < 0)
        pstOsdRgn->positonX = 0;
    if (pstOsdRgn->positonY < 0)
        pstOsdRgn->positonY = 0;

    if (s32BmpWidth > 0 && pstOsdRgn->positonX + s32BmpWidth > s32VencWidth)
        pstOsdRgn->positonX = (s32VencWidth > s32BmpWidth) ? (s32VencWidth - s32BmpWidth) : 0;
    if (s32BmpHeight > 0 && pstOsdRgn->positonY + s32BmpHeight > s32VencHeight)
        pstOsdRgn->positonY = (s32VencHeight > s32BmpHeight) ? (s32VencHeight - s32BmpHeight) : 0;
}

static AX_BOOL W_SS_OSD_StrToWText(const char *src, wchar_t *dst, size_t dstCount)
{
    if (!src || !dst || dstCount == 0) {
        return AX_FALSE;
    }

    size_t i = 0;
    for (; src[i] != '\0' && i < dstCount - 1; ++i) {
        dst[i] = (wchar_t)(unsigned char)src[i];
    }
    dst[i] = L'\0';
    return (src[i] == '\0') ? AX_TRUE : AX_FALSE;
}

static AX_BOOL W_SS_OSD_GenBitmapI1(const char *text, AX_U16 fontSize,
                                    AX_U32 *pWidth, AX_U32 *pHeight, AX_VOID **ppData)
{
    wchar_t wText[128];
    AX_U32 width = 0, height = 0;
    AX_S32 area = 0;
    AX_U8 *pBuf = NULL;

    if (!text || !pWidth || !pHeight || !ppData) {
        return AX_FALSE;
    }

    if (!W_SS_OSD_StrToWText(text, wText, sizeof(wText) / sizeof(wText[0]))) {
        return AX_FALSE;
    }

    area = TEXT_BITMAP_CalcStrSize(wText, fontSize, &width, &height);
    if (area <= 0 || width == 0 || height == 0) {
        return AX_FALSE;
    }

    pBuf = (AX_U8 *)malloc((width * height + 7) / 8);
    if (!pBuf) {
        return AX_FALSE;
    }

    memset(pBuf, 0, (width * height + 7) / 8);

    if (!TEXT_BITMAP_GenBitmap(wText, pBuf, width, height, 0, 0, fontSize, TEXT_ALIGN_TYPE_LEFT_TOP)) {
        free(pBuf);
        return AX_FALSE;
    }

    *pWidth = width;
    *pHeight = height;
    *ppData = pBuf;
    return AX_TRUE;
}


static void W_SS_OSD_UpdateContent(W_SS_OSD_ST *pstOsdCfg, char *s)
{
    AX_IVPS_RGN_DISP_GROUP_T stDisp;
    AX_S32 s32Ret = AX_SUCCESS;

    for (int i = 0; i < pstOsdCfg->stOsdConfig.osdnum; i++)
    {
        AX_U32 u32BmpWidth = 0;
        AX_U32 u32BmpHeight = 0;
        AX_U8 *osd_bf = NULL;
        char *paOsdPtr = NULL;

        if (i >= W_MAX_OSD_NUM) {
            break;
        }

        AX_BOOL bTimeOsd = (0 == strcmp((char *)pstOsdCfg->stOsdConfig.osdRgn[i].cntType, "time")) ? AX_TRUE : AX_FALSE;

        if (bTimeOsd) {
            paOsdPtr = s;
        } else {
            if (pstOsdCfg->bUpdated[i] == W_TRUE && pstOsdCfg->bCheckUpdated == W_TRUE) {
                continue;
            }
            paOsdPtr = (char *)pstOsdCfg->stOsdConfig.osdRgn[i].content;
        }

        if (!pstOsdCfg->stOsdConfig.osdRgn[i].enable || !paOsdPtr || !strlen(paOsdPtr)) {
            continue;
        }

        if (bTimeOsd)
        {
            if (pstOsdCfg->stPreData[i].ptrData) {
                free(pstOsdCfg->stPreData[i].ptrData);
                pstOsdCfg->stPreData[i].ptrData = NULL;
            }

            if (!W_SS_OSD_GenBitmapI1(paOsdPtr,
                                      pstOsdCfg->stOsdConfig.osdRgn[i].fontSize,
                                      &pstOsdCfg->stPreData[i].u32Width,
                                      &pstOsdCfg->stPreData[i].u32Height,
                                      &pstOsdCfg->stPreData[i].ptrData))
            {
                W_LOGE("gen time bitmap failed.\n");
                continue;
            }
        }

        osd_bf = (AX_U8 *)pstOsdCfg->stPreData[i].ptrData;
        u32BmpWidth = pstOsdCfg->stPreData[i].u32Width;
        u32BmpHeight = pstOsdCfg->stPreData[i].u32Height;

        if (!(osd_bf && u32BmpWidth > 0 && u32BmpHeight > 0 &&
              pstOsdCfg->hRgn[i] != AX_IVPS_INVALID_REGION_HANDLE &&
              pstOsdCfg->bRgnAttached[i] == W_TRUE))
        {
            W_LOGE("osd check failed: osd_bf=%p, w=%u, h=%u, hRgn=%d, attached=%d\n",
                   osd_bf, u32BmpWidth, u32BmpHeight,
                   pstOsdCfg->hRgn[i], pstOsdCfg->bRgnAttached[i]);
            continue;
        }

        memset(&stDisp, 0, sizeof(stDisp));
        stDisp.nNum = 1;
        stDisp.tChnAttr.nZindex = i;
        stDisp.tChnAttr.eFormat = AX_FORMAT_BITMAP;
        stDisp.tChnAttr.bSingleCanvas = AX_TRUE;
        stDisp.tChnAttr.nAlpha = 255;

        stDisp.arrDisp[0].bShow = AX_TRUE;
        stDisp.arrDisp[0].eType = AX_IVPS_RGN_TYPE_OSD;

        AX_IVPS_RGN_OSD_T *ptOsd = &stDisp.arrDisp[0].uDisp.tOSD;
        ptOsd->u16Alpha = 255;
        ptOsd->enRgbFormat = AX_FORMAT_BITMAP;
        ptOsd->pBitmap = osd_bf;
        ptOsd->u64PhyAddr = 0;
        ptOsd->u32BmpWidth = u32BmpWidth;
        ptOsd->u32BmpHeight = u32BmpHeight;
        ptOsd->bColorInv = AX_FALSE;
        ptOsd->u32DstXoffset = W_SS_OSD_AlignUp((AX_U32)pstOsdCfg->stOsdConfig.osdRgn[i].positonX,
                                                AX_OSD_ALIGN_X_OFFSET);
        ptOsd->u32DstYoffset = W_SS_OSD_AlignUp((AX_U32)pstOsdCfg->stOsdConfig.osdRgn[i].positonY,
                                                AX_OSD_ALIGN_Y_OFFSET);

        AX_BOOL bFirstUpdate = (pstOsdCfg->bUpdated[i] != W_TRUE) ? AX_TRUE : AX_FALSE;
        s32Ret = AX_IVPS_RGN_Update(pstOsdCfg->hRgn[i], &stDisp);
        if (s32Ret == 0)
        {
            // if (bFirstUpdate)
            // {
            //     W_LOGI("OSD update success, rgn:%d, bmp:%ux%u, dst:(%u,%u), type:%s\n",
            //            i, ptOsd->u32BmpWidth, ptOsd->u32BmpHeight,
            //            ptOsd->u32DstXoffset, ptOsd->u32DstYoffset,
            //            (char *)pstOsdCfg->stOsdConfig.osdRgn[i].cntType);
            // }
            pstOsdCfg->bUpdated[i] = W_TRUE;
            if (pstOsdCfg == &g_stSSOsdCfg[W_OSD_PORT_SCL1]) {
                g_bJpegOsdReady = W_TRUE;
            }
        }
        else
        {
            W_LOGE("AX_IVPS_RGN_Update (Handle Index: %d) failed, ret: 0x%x\n", i, s32Ret);
        }
    }
}

static void *W_SS_OSD_TaskRoutine(void *args)
{
    time_t now = 0;
    struct tm *tm = NULL;
    char szTime[64];
    int len = 0;
    const AX_U32 timeout_ms = 250;
    W_SS_OSD_ST *pstOsdCfg = (W_SS_OSD_ST *)args;
    char acThreadName[64]={0};
    snprintf(acThreadName, sizeof(acThreadName)-1, "Osd_%p", pstOsdCfg);
    pthread_setname_np(pthread_self(), acThreadName);

    now = time(NULL);
    if((tm = localtime(&now)) == NULL)
    {
        printf("localtime error\n");
        return NULL;
    }

    memset(szTime, 0, sizeof(szTime));
    len = 0;
    len += sprintf(szTime + len, "%d-", tm->tm_year + 1900);
    len += sprintf(szTime + len, "%02d-", tm->tm_mon + 1);
    len += sprintf(szTime + len, "%02d ", tm->tm_mday);
    len += sprintf(szTime + len, "%02d:", tm->tm_hour);
    len += sprintf(szTime + len, "%02d:", tm->tm_min);
    len += sprintf(szTime + len, "%02d", tm->tm_sec);
    W_SS_OSD_UpdateContent(pstOsdCfg, szTime);

    while (pstOsdCfg->bThreadExit==W_FALSE)
    {
        pstOsdCfg->osdBeatCntNow++;
        pthread_mutex_lock(&pstOsdCfg->mtxUpdate);
        if (pstOsdCfg->bThreadExit == W_FALSE)
        {
            struct timespec tv;
            clock_gettime(CLOCK_MONOTONIC, &tv);
            tv.tv_sec += timeout_ms / 1000;
            tv.tv_nsec += (timeout_ms % 1000) * 1000000;
            if (tv.tv_nsec >= 1000000000)
            {
                tv.tv_nsec -= 1000000000;
                tv.tv_sec += 1;
            }
            pthread_cond_timedwait(&pstOsdCfg->cvUpdate, &pstOsdCfg->mtxUpdate, &tv);
        }
        pthread_mutex_unlock(&pstOsdCfg->mtxUpdate);

        if (pstOsdCfg->bThreadExit == W_TRUE)
        {
            break;
        }

        now = time(NULL);

        if((tm = localtime(&now)) == NULL)
        {
            printf("localtime error\n");
            return NULL;
        }

        memset(szTime, 0, sizeof(szTime));
        len = 0;

        len += sprintf(szTime + len, "%d-", tm->tm_year + 1900);
        len += sprintf(szTime + len, "%02d-", tm->tm_mon + 1);
        len += sprintf(szTime + len, "%02d ", tm->tm_mday);
        // len += sprintf(szTime + len, "\n");
        len += sprintf(szTime + len, "%02d:", tm->tm_hour);
        len += sprintf(szTime + len, "%02d:", tm->tm_min);
        len += sprintf(szTime + len, "%02d", tm->tm_sec);
        W_SS_OSD_UpdateContent(pstOsdCfg, szTime);
    }

    W_LOGI("exit.\n");
    pthread_exit(NULL);
}

W_BOOL W_SS_OSD_Refresh(W_ST_OSDCfg *pStOsdCfg)
{
    W_SS_OSD_Stop();
    W_SS_OSD_Start(pStOsdCfg);
    W_LOGI("exit.\n");

    return W_TRUE;
}

static AX_S32 _W_BuildRgnChnPort(int port, AX_S32 *pIvpsGrp, AX_S32 *pIvpsFilter,W_S32 *pS32Width, W_S32 *pS32Height)
{
    W_S32 s32Ret = 0;
    *pIvpsGrp=0;
    if (port == W_OSD_PORT_VENC_H26X_MAIN)
    {
        /* 对应 gPipelineAttr.tFilter[1]，即 Channel 0 */
        *pIvpsFilter = 0x10; 
        s32Ret = W_SS_Video_GetVencRes(W_VENC_CHNID_MAIN, pS32Width, pS32Height);
    }
    else if (port == W_OSD_PORT_VENC_H26X_SUB)
    {
        /* 对应 gPipelineAttr.tFilter[2]，即 Channel 1 */
        *pIvpsFilter = 0x21; 
        s32Ret = W_SS_Video_GetVencRes(W_VENC_CHNID_SUB, pS32Width, pS32Height);
    }
    else if(port == W_OSD_PORT_SCL1)
    {
        /* 对应 gPipelineAttr.tFilter[3]，即 Channel 2 */
        *pIvpsFilter = 0x31; 
        s32Ret = W_SS_Video_GetVencRes(W_VENC_CHNID_JPEG, pS32Width, pS32Height);
    }
    else
    {
        W_LOGW("port:%d is not support.\n", port);
        return -1;
    }

    if (s32Ret != 0)
    {
        W_LOGW("get venc resolution failed.\n");
        return -1;
    }

    W_LOGI("Port %d mapped to Axera IVPS Grp:%d, Filter:0x%x (%dx%d)\n", 
            port, *pIvpsGrp, *pIvpsFilter, *pS32Width, *pS32Height);
    return 0;
}

AX_S32 W_SS_OSD_Start(W_ST_OSDCfg *pStOsdCfg)
{
    if (TEXT_BITMAP_Init() != AX_TRUE)
    {
        W_LOGE("TEXT_BITMAP_Init failed.\n");
        return -1;
    }

    if (pStOsdCfg == NULL)
    {
        W_LOGE("W_SS_OSD_Start input config is null.\n");
        return -1;
    }

    W_SS_OSD_InitState();
    g_bJpegOsdReady = W_FALSE;
    if (W_SS_OSD_InitPalette() != AX_SUCCESS)
    {
        return -1;
    }
    W_S32 i = 0, port = 0;
    W_SS_OSD_ST *pstOsdCfg = NULL;
    AX_S32 nIvpsGrp = -1;
    AX_S32 nIvpsFilter = -1;
    W_S32 s32VencWidth, s32VencHeight;
    float fPosX=0, fPosY=0, fFontSize=0, fWidth=0, fHeight=0;

    for (port = W_OSD_PORT_START; port <= W_OSD_PORT_END; port++)
    {
        pstOsdCfg = &g_stSSOsdCfg[port];
        pstOsdCfg->stOsdConfig = *pStOsdCfg;
        if (pstOsdCfg->bThreadSyncInited != W_TRUE)
        {
            pthread_mutex_init(&pstOsdCfg->mtxUpdate, NULL);

            pthread_condattr_t cattr;
            if (0 == pthread_condattr_init(&cattr))
            {
                pthread_condattr_setclock(&cattr, CLOCK_MONOTONIC);
                pthread_cond_init(&pstOsdCfg->cvUpdate, &cattr);
                pthread_condattr_destroy(&cattr);
            }
            else
            {
                pthread_cond_init(&pstOsdCfg->cvUpdate, NULL);
            }
            pstOsdCfg->bThreadSyncInited = W_TRUE;
        }
        s32VencWidth = 0;
        s32VencHeight = 0;
        if (0 != _W_BuildRgnChnPort(port, &nIvpsGrp, &nIvpsFilter, &s32VencWidth, &s32VencHeight))
        {
            W_LOGE("_W_BuildRgnChnPort failed.\n");
            if (pstOsdCfg->bThreadSyncInited == W_TRUE)
            {
                pthread_mutex_destroy(&pstOsdCfg->mtxUpdate);
                pthread_cond_destroy(&pstOsdCfg->cvUpdate);
                pstOsdCfg->bThreadSyncInited = W_FALSE;
            }
            continue;
        }

        pstOsdCfg->bCheckUpdated = W_TRUE;

        for(i = 0; i < pstOsdCfg->stOsdConfig.osdnum; i++)
        {
            if(i >= W_MAX_OSD_NUM)
            {
                break;
            }
            pstOsdCfg->bUpdated[i]=W_FALSE;
            AX_BOOL bTimeOsd = (0 == strcmp((char*)pstOsdCfg->stOsdConfig.osdRgn[i].cntType, "time")) ? AX_TRUE : AX_FALSE;
            AX_BOOL bTextOsd = (0 == strcmp((char*)pstOsdCfg->stOsdConfig.osdRgn[i].cntType, "text")) ? AX_TRUE : AX_FALSE;

            if (pstOsdCfg->stOsdConfig.osdRgn[i].enable != W_TRUE)
            {
                continue;
            }

            if (!bTimeOsd && !bTextOsd)
            {
                continue;
            }

            if (bTextOsd && strlen((char *)pstOsdCfg->stOsdConfig.osdRgn[i].content) == 0)
            {
                continue;
            }

            fPosX = pstOsdCfg->stOsdConfig.osdRgn[i].positonX;
            fPosY = pstOsdCfg->stOsdConfig.osdRgn[i].positonY;
            fFontSize = pstOsdCfg->stOsdConfig.osdRgn[i].fontSize;
            fWidth = pstOsdCfg->stOsdConfig.osdRgn[i].width;
            fHeight = pstOsdCfg->stOsdConfig.osdRgn[i].height;

            fPosX = fPosX * s32VencWidth / 1920;
            fPosY = fPosY * s32VencHeight / 1080;
            fFontSize = fFontSize * s32VencWidth / 1920;
            fWidth = fWidth * s32VencWidth / 1920;
            fHeight = fHeight * s32VencHeight / 1080;

            pstOsdCfg->stOsdConfig.osdRgn[i].positonX = fPosX;
            pstOsdCfg->stOsdConfig.osdRgn[i].positonY = fPosY;
            pstOsdCfg->stOsdConfig.osdRgn[i].fontSize = fFontSize;
            pstOsdCfg->stOsdConfig.osdRgn[i].width = fWidth;
            pstOsdCfg->stOsdConfig.osdRgn[i].height = fHeight;

            pstOsdCfg->hRgn[i] = AX_IVPS_RGN_Create();
            if (pstOsdCfg->hRgn[i] == AX_IVPS_INVALID_REGION_HANDLE) {
                W_LOGE("AX_IVPS_RGN_Create failed for port:%d, rgnIdx:%d\n", port, i);
                continue;
            }


             /* 将句柄挂载到指定�?IVPS 链路�?*/
            AX_S32 s32Ret = AX_IVPS_RGN_AttachToFilter(pstOsdCfg->hRgn[i], nIvpsGrp, nIvpsFilter);
            if (s32Ret != 0) {
                W_LOGE("AX_IVPS_RGN_AttachToFilter failed, ret:0x%x\n", s32Ret);
                AX_IVPS_RGN_Destroy(pstOsdCfg->hRgn[i]);
                pstOsdCfg->hRgn[i] = AX_IVPS_INVALID_REGION_HANDLE;
                continue;
            }
            pstOsdCfg->bRgnAttached[i] = W_TRUE;
            // W_LOGI("OSD attach success, port:%d, rgn:%d, handle:%d, grp:%d, filter:0x%x, type:%s\n",
            //        port, i, pstOsdCfg->hRgn[i], nIvpsGrp, nIvpsFilter,
            //        (char*)pstOsdCfg->stOsdConfig.osdRgn[i].cntType);

            /* 初始化自研属性中的锁 */
            pthread_mutex_init(&pstOsdCfg->stDrawTextAttr[i].Osdmutex, NULL);
            pstOsdCfg->bMutexInited[i] = W_TRUE;

            if (bTimeOsd)
            {
                const char *pszInitTime = "1970-01-01 00:00:00";
                pstOsdCfg->stPreData[i].ptrData = NULL;

                if (!W_SS_OSD_GenBitmapI1(pszInitTime,
                                          pstOsdCfg->stOsdConfig.osdRgn[i].fontSize,
                                          &pstOsdCfg->stPreData[i].u32Width,
                                          &pstOsdCfg->stPreData[i].u32Height,
                                          &pstOsdCfg->stPreData[i].ptrData))
                {
                    W_LOGE("gen init time bitmap failed.\n");
                    continue;
                }
                W_SS_OSD_AlignRightInRegion(&pstOsdCfg->stOsdConfig.osdRgn[i],
                                            pstOsdCfg->stPreData[i].u32Width);
                W_SS_OSD_ClipPosition(&pstOsdCfg->stOsdConfig.osdRgn[i],
                                      s32VencWidth, s32VencHeight,
                                      pstOsdCfg->stPreData[i].u32Width,
                                      pstOsdCfg->stPreData[i].u32Height);
            }
            else
            {
                if (!W_SS_OSD_GenBitmapI1((char *)pstOsdCfg->stOsdConfig.osdRgn[i].content,
                                          pstOsdCfg->stOsdConfig.osdRgn[i].fontSize,
                                          &pstOsdCfg->stPreData[i].u32Width,
                                          &pstOsdCfg->stPreData[i].u32Height,
                                          &pstOsdCfg->stPreData[i].ptrData))
                {
                    W_LOGE("gen text bitmap failed.\n");
                    continue;
                }
                W_SS_OSD_AlignRightInRegion(&pstOsdCfg->stOsdConfig.osdRgn[i],
                                            pstOsdCfg->stPreData[i].u32Width);
                W_SS_OSD_ClipPosition(&pstOsdCfg->stOsdConfig.osdRgn[i],
                                      s32VencWidth, s32VencHeight,
                                      pstOsdCfg->stPreData[i].u32Width,
                                      pstOsdCfg->stPreData[i].u32Height);
            }



        }
        pstOsdCfg->bThreadExit = W_FALSE;
        pstOsdCfg->osdBeatCntNow = 0;
        pstOsdCfg->osdBeatCntPre = 0;
        if (pthread_create(&pstOsdCfg->pt, NULL, W_SS_OSD_TaskRoutine, (void *)pstOsdCfg) != 0)
        {
            W_LOGE("create osd thread failed, port:%d.\n", port);
            pstOsdCfg->pt = 0;
        }
    }

    return AX_SUCCESS;
}

AX_S32 W_SS_OSD_Stop()
{
    W_SS_OSD_InitState();
    g_bJpegOsdReady = W_FALSE;
    W_S32  i = 0, port = 0;
    W_SS_OSD_ST *pstOsdCfg = NULL;
    AX_S32 nIvpsGrp = -1;
    AX_S32 nIvpsFilter = -1;
    W_S32 s32VencWidth, s32VencHeight;

    for (port = W_OSD_PORT_START; port <= W_OSD_PORT_END; port++)
    {
        pstOsdCfg = &g_stSSOsdCfg[port];
         /* 1. 通知线程退出并等待结束 */
        if (pstOsdCfg->bThreadSyncInited == W_TRUE)
        {
            pthread_mutex_lock(&pstOsdCfg->mtxUpdate);
            pstOsdCfg->bThreadExit = W_TRUE;
            pthread_cond_broadcast(&pstOsdCfg->cvUpdate);
            pthread_mutex_unlock(&pstOsdCfg->mtxUpdate);
        }
        else
        {
            pstOsdCfg->bThreadExit = W_TRUE;
        }
        if(pstOsdCfg->pt!=0){
            pthread_join(pstOsdCfg->pt, NULL);
            pstOsdCfg->pt=0;
        }

        if (0 != _W_BuildRgnChnPort(port, &nIvpsGrp, &nIvpsFilter, &s32VencWidth, &s32VencHeight))
        {
            W_LOGE("_W_BuildRgnChnPort failed.\n");
            if (pstOsdCfg->bThreadSyncInited == W_TRUE)
            {
                pthread_mutex_destroy(&pstOsdCfg->mtxUpdate);
                pthread_cond_destroy(&pstOsdCfg->cvUpdate);
                pstOsdCfg->bThreadSyncInited = W_FALSE;
            }
            continue;
        }

        for(i = 0; i < pstOsdCfg->stOsdConfig.osdnum; i++)
        {
            if(i >= W_MAX_OSD_NUM)
            {
                break;
            }
            if (pstOsdCfg->hRgn[i]!= AX_IVPS_INVALID_REGION_HANDLE)
            {
                /* �?IVPS 通道断开 OSD 挂载 */
                if (pstOsdCfg->bRgnAttached[i] == W_TRUE)
                {
                    AX_IVPS_RGN_DetachFromFilter(pstOsdCfg->hRgn[i], nIvpsGrp, nIvpsFilter);
                    pstOsdCfg->bRgnAttached[i] = W_FALSE;
                }
                /* 销毁硬件区域句�?*/
                AX_IVPS_RGN_Destroy(pstOsdCfg->hRgn[i]);
                
                /* 重置句柄为无�?*/
                pstOsdCfg->hRgn[i] = AX_IVPS_INVALID_REGION_HANDLE;
            }

            if (pstOsdCfg->bMutexInited[i] == W_TRUE)
            {
                pthread_mutex_destroy(&pstOsdCfg->stDrawTextAttr[i].Osdmutex);
                pstOsdCfg->bMutexInited[i] = W_FALSE;
            }
            if(pstOsdCfg->stPreData[i].ptrData){
                free(pstOsdCfg->stPreData[i].ptrData);
                pstOsdCfg->stPreData[i].ptrData = NULL;
            }
            for(int ptrTimeLoop=0; ptrTimeLoop<13; ptrTimeLoop++)
            {
                if(pstOsdCfg->stPreData[i].ptrTimeEle[ptrTimeLoop]) {
                    free(pstOsdCfg->stPreData[i].ptrTimeEle[ptrTimeLoop]);
                    pstOsdCfg->stPreData[i].ptrTimeEle[ptrTimeLoop] = NULL;
                }
                
            }
        }

        if (pstOsdCfg->bThreadSyncInited == W_TRUE)
        {
            pthread_mutex_destroy(&pstOsdCfg->mtxUpdate);
            pthread_cond_destroy(&pstOsdCfg->cvUpdate);
            pstOsdCfg->bThreadSyncInited = W_FALSE;
        }
    }
    TEXT_BITMAP_DeInit();

    return AX_SUCCESS;
}

W_BOOL W_SS_OSD_IsAlive()
{
    W_S32 port = 0;
    W_SS_OSD_ST *pstOsdCfg = NULL;

    for (port = W_OSD_PORT_START; port <= W_OSD_PORT_END; port++)
    {
        pstOsdCfg = &g_stSSOsdCfg[port];
        if(pstOsdCfg->osdBeatCntNow==pstOsdCfg->osdBeatCntPre)
            return W_FALSE;

        pstOsdCfg->osdBeatCntPre = pstOsdCfg->osdBeatCntNow;
    }

    return W_TRUE;
}

W_BOOL W_SS_OSD_IsJpegReady()
{
    return g_bJpegOsdReady;
}
