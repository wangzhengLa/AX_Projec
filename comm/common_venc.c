/**************************************************************************************************
 *
 * Copyright (c) 2019-2025 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#include "common_venc.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <stdlib.h>

#include "ax_global_type.h"
#include "ax_sys_api.h"
#include "ax_venc_api.h"
#include "ax_venc_comm.h"
#include "ax_venc_rc.h"
#include "common_venc_log.h"
#include "common_vo_pattern.h"
#include "ax_venc_api_intr.h"

static AX_U32 gTileSizeTable[] = {0, 32, 64, 96, 128, 160, 192, 224, 256, 288, 320};
static AX_U64 sleep_test_time = 0;

extern AX_U64 gVencLoopExit;

AX_BOOL gLoopExit = AX_FALSE;

static int sigCnt = 0;

AX_S32 COMMON_VENC_SetAllFunc(VENC_CHN VeChn, AX_PAYLOAD_TYPE_E enType, SAMPLE_VENC_CMD_PARA_T *pCml);

void COMMON_SigHandler(AX_S32 signo)
{
    SAMPLE_LOG("catch signal(%d).\n", signo);
    gLoopExit = AX_TRUE;
    sigCnt++;
    if (sigCnt >= 3) {
        SAMPLE_LOG("exit.\n");
        exit(0);
    }
}

AX_VOID COMMON_VENC_SendGetDelay(AX_S32 chn, AX_BOOL bExit, SAMPLE_VENC_SENDFRAME_PARA_T *pSend,
                                 SAMPLE_VENC_GETSTREAM_PARA_T *pGet)
{
    AX_S32 retryNum = 5;

    if (bExit)
        return;

    while (retryNum--) {
        if (pGet->totalGetStream >= pSend->totalSendFrame)
            break;

        SAMPLE_LOG("chn-%d: send=%llu, get=%llu, retry...\n", chn, pSend->totalSendFrame, pGet->totalGetStream);
        // sleep(3);
        sleep(1);
    }

    return;
}

AX_VOID COMMON_VENC_AdjustLoopExit(AX_U64 *pVencLoopExit, AX_U32 chn)
{
    (*pVencLoopExit) |= (1 << chn);
}

static void COMMON_VENC_GetStreamBufInfo_Debug(VENC_CHN VeChn)
{
    AX_S32 s32Ret = AX_SUCCESS;
    AX_VENC_STREAM_BUF_INFO_T StreamBufInfo;

    memset(&StreamBufInfo, 0x0, sizeof(AX_VENC_STREAM_BUF_INFO_T));
    s32Ret = AX_VENC_GetStreamBufInfo(VeChn, &StreamBufInfo);
    if (s32Ret) {
        SAMPLE_LOG_ERR("AX_VENC_GetStreamBufInfo failed, VeChn:%d", VeChn);
        return;
    }

    SAMPLE_LOG("chan-%d: u64PhyAddr:0x%llx, pUserAddr:%p, u32BufSize:0x%x\n", VeChn, StreamBufInfo.u64PhyAddr,
               StreamBufInfo.pUserAddr, StreamBufInfo.u32BufSize);

    return;
}

static void COMMON_VENC_QueryStatus_Debug(VENC_CHN VeChn)
{
    AX_S32 s32Ret = AX_SUCCESS;
    AX_VENC_CHN_STATUS_T vencStatus;

    memset(&vencStatus, 0x0, sizeof(AX_VENC_CHN_STATUS_T));
    s32Ret = AX_VENC_QueryStatus(VeChn, &vencStatus);
    if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("AX_VENC_QueryStatus failed, VeChn:%d", VeChn);
    } else {
        if ((0 != vencStatus.u32LeftPics) || (0 != vencStatus.u32LeftStreamBytes) ||
            (0 != vencStatus.u32LeftStreamFrames)) {
            SAMPLE_LOG("chn-%d: get status leftPics %d, leftStreamBytes %d, leftStreamFrames %d\n", VeChn,
                       vencStatus.u32LeftPics, vencStatus.u32LeftStreamBytes, vencStatus.u32LeftStreamFrames);
        }
    }

    return;
}

static AX_S32 COMMON_VENC_ReadFbcFile(FILE *pFileIn, AX_VIDEO_FRAME_T *pstFrame, SAMPLE_VENC_SENDFRAME_PARA_T *pstArg)
{
    AX_S32 lumaData = 0, chromaData = 0;
    AX_S32 readSize = 0;
    SAMPLE_VENC_FBC_INFO_T *pFbc = &pstArg->stFbcInfo;

    if (VENC_FBC_LOSSLESS == pFbc->fbcType) {
        lumaData = pFbc->yHdrSize + pFbc->yPadSize;
        chromaData = pFbc->uvHdrSize + pFbc->uvPadSize;

        readSize = fread((AX_VOID *)(AX_ULONG)pstFrame->u64VirAddr[0], 1, lumaData, pFileIn);
        if (readSize < lumaData)
            return -1;

        pstFrame->u64PhyAddr[1] = pstFrame->u64PhyAddr[0] + lumaData;
        pstFrame->u64VirAddr[1] = pstFrame->u64VirAddr[0] + lumaData;

        readSize += fread((AX_VOID *)(AX_ULONG)pstFrame->u64VirAddr[1], 1, chromaData, pFileIn);
        if (readSize < chromaData)
            return -1;

        pstFrame->stCompressInfo.enCompressMode = AX_COMPRESS_MODE_LOSSLESS;
        pstFrame->u32HeaderSize[0] = pFbc->yHdrSize;
        pstFrame->u32HeaderSize[1] = pFbc->uvHdrSize;
    } else if (VENC_FBC_LOSSY == pFbc->fbcType) {
        pstFrame->stCompressInfo.enCompressMode = AX_COMPRESS_MODE_LOSSY;
        pstFrame->stCompressInfo.u32CompressLevel = pFbc->compLevel;
        if(pFbc->compLevel <= 8)
        {
            SAMPLE_LOG("gTileSizeTable[pFbc->compLevel(%d)] = %d.\n", pFbc->compLevel, gTileSizeTable[pFbc->compLevel]);

            lumaData = (TILE_ALIGN(pstArg->width, 128) / 128) * (TILE_ALIGN(pstArg->height, 2) / 2) *
                        gTileSizeTable[pFbc->compLevel];

            chromaData = lumaData / 2;
        }
        else
        {
            if(9 == pFbc->compLevel)
            {
                SAMPLE_LOG("Luma gTileSizeTable[pFbc->compLevel(%d)] = %d.\n", pFbc->compLevel, gTileSizeTable[5]);
                SAMPLE_LOG("Chroma gTileSizeTable[pFbc->compLevel(%d)] = %d.\n", pFbc->compLevel, gTileSizeTable[4]);

                lumaData = (TILE_ALIGN(pstArg->width, 128) / 128) * (TILE_ALIGN(pstArg->height, 2) / 2) *
                        gTileSizeTable[5];
                chromaData = (TILE_ALIGN(pstArg->width, 128) / 128) * (TILE_ALIGN(pstArg->height, 2) / 2) / 2 *
                        gTileSizeTable[4];
            }
            else if(10 == pFbc->compLevel)
            {
                SAMPLE_LOG("Luma gTileSizeTable[pFbc->compLevel(%d)] = %d.\n", pFbc->compLevel, gTileSizeTable[6]);
                SAMPLE_LOG("Chroma gTileSizeTable[pFbc->compLevel(%d)] = %d.\n", pFbc->compLevel, gTileSizeTable[4]);

                lumaData = (TILE_ALIGN(pstArg->width, 128) / 128) * (TILE_ALIGN(pstArg->height, 2) / 2) *
                        gTileSizeTable[6];
                chromaData = (TILE_ALIGN(pstArg->width, 128) / 128) * (TILE_ALIGN(pstArg->height, 2) / 2) / 2 *
                        gTileSizeTable[4];
            }
        }

        SAMPLE_LOG("Luma size=%d, chroma size=%d.\n", lumaData, chromaData);

        readSize = fread((AX_VOID *)(AX_ULONG)pstFrame->u64VirAddr[0], 1, lumaData + chromaData, pFileIn);
        if (readSize < (lumaData + chromaData))
            return -1;

        pstFrame->u64PhyAddr[1] = pstFrame->u64PhyAddr[0] + lumaData;
    }

    pstFrame->u32FrameSize = lumaData + chromaData;

    return readSize;
}

AX_S32 COMMON_VENC_Start(VENC_CHN VeChn, AX_PAYLOAD_TYPE_E enType, SAMPLE_VENC_RC_E rcMode,
                         SAMPLE_VENC_CMD_PARA_T *pstArg)
{
    AX_S32 s32Ret;
    AX_VENC_RECV_PIC_PARAM_T stRecvParam;

    s32Ret = COMMON_VENC_Create(VeChn, enType, rcMode, pstArg);
    if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: COMM_VENC_Creat faild with%#x!.\n", VeChn, s32Ret);
        return -1;
    }

    stRecvParam.s32RecvPicNum = pstArg->recvPicNum;
    s32Ret = AX_VENC_StartRecvFrame(VeChn, &stRecvParam);
    if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: AX_VENC_StartRecvFrame failed with%#x! \n", VeChn, s32Ret);
        return -1;
    }
    //编码通道启动后，统一配置该通道的一系列高级处理算法和业务特性
    s32Ret = COMMON_VENC_SetAllFunc(VeChn, enType, pstArg);
    if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: COMMON_VENC_SetAllFunc failed, ret=0x%x\n", VeChn, s32Ret);
        return -1;
    }

    return AX_SUCCESS;
}

AX_S32 COMMON_VENC_StartEx(VENC_CHN *pVeChn, AX_PAYLOAD_TYPE_E enType, SAMPLE_VENC_RC_E rcMode,
                          SAMPLE_VENC_CMD_PARA_T *pstArg)
{
    AX_S32 s32Ret;
    AX_VENC_RECV_PIC_PARAM_T stRecvParam;
    VENC_CHN VeChn = AX_VENC_INVALID_CHN_ID;

    s32Ret = COMMON_VENC_CreateEx(&VeChn, enType, rcMode, pstArg);
    if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: COMM_VENC_Creat faild with%#x!.\n", VeChn, s32Ret);
        return -1;
    }

    *pVeChn = VeChn;
    stRecvParam.s32RecvPicNum = pstArg->recvPicNum;
    s32Ret = AX_VENC_StartRecvFrame(VeChn, &stRecvParam);
    if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: AX_VENC_StartRecvFrame failed with%#x! \n", VeChn, s32Ret);
        return -1;
    }

    s32Ret = COMMON_VENC_SetAllFunc(*pVeChn, enType, pstArg);
    if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: COMMON_VENC_SetAllFunc failed, ret=0x%x\n", VeChn, s32Ret);
        return -1;
    }

    return AX_SUCCESS;
}

AX_S32 COMMON_VENC_Stop(VENC_CHN VeChn)
{
    AX_S32 s32Ret;
    AX_S32 s32Retry = 5;

    s32Ret = AX_VENC_StopRecvFrame(VeChn);
    if (AX_SUCCESS != s32Ret) {
       if (AX_ERR_VENC_NOT_PERMIT == s32Ret || AX_ERR_VENC_UNEXIST == s32Ret) {
            SAMPLE_LOG_WARN("chn-%d: AX_VENC_StopRecvFrame skipped with%#x\n", VeChn, s32Ret);
        } else {
            SAMPLE_LOG_ERR("chn-%d: AX_VENC_StopRecvFrame failed with%#x! \n", VeChn, s32Ret);
            return -1;
        }
    }

    usleep(100 * 1000);

    do {
        s32Ret = AX_VENC_DestroyChn(VeChn);
        if (AX_ERR_VENC_BUSY == s32Ret) {
            SAMPLE_LOG_WARN("chn-%d: AX_VENC_DestroyChn return AX_ERR_VENC_BUSY,retry...\n", VeChn);
            --s32Retry;
            usleep(100 * 1000);
        } else if (AX_ERR_VENC_NOT_PERMIT == s32Ret) {
            AX_S32 s32ResetRet = AX_VENC_ResetChn(VeChn);
            if (AX_SUCCESS != s32ResetRet && AX_ERR_VENC_NOT_PERMIT != s32ResetRet) {
                SAMPLE_LOG_ERR("chn-%d: AX_VENC_ResetChn failed, ret=0x%x\n", VeChn, s32ResetRet);
                break;
            }
            --s32Retry;
            usleep(100 * 1000);
        }else {
            break;
        }
    } while (s32Retry >= 0);

    if (s32Retry == -1 || AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: AX_VENC_DestroyChn failed, s32Retry=%d, s32Ret=0x%x\n", VeChn, s32Retry, s32Ret);
    }

    return AX_SUCCESS;
}

AX_S32 COMMON_VENC_Prepare(VENC_CHN VeChn, AX_PAYLOAD_TYPE_E enType, SAMPLE_VENC_RC_E rcMode,
                          SAMPLE_VENC_CMD_PARA_T *pstArg,
                          AX_VENC_CHN_ATTR_T *pstVencChnAttr)
{
    AX_S32 s32Ret = -1;
    AX_S32 widthSrc;
    AX_S32 heightSrc;
    AX_S32 maxPicWidth;
    AX_S32 maxPicHeight;
    AX_U32 gopLen = 25;
    AX_U32 virILen;
    AX_U32 strmBufSize;

    AX_U32 bitRate = 2000;  // kbps
    AX_U16 qpMin = 10;
    AX_U16 qpMax = 51;
    AX_U16 qpMinI = 10;
    AX_U16 qpMaxI = 51;
    AX_U16 u32IQp = 25;
    AX_U16 u32PQp = 30;
    AX_U16 maxIprop = 40;
    AX_U16 minIprop = 10;
    AX_VENC_GOP_MODE_E gopType = AX_VENC_GOPMODE_NORMALP;
    AX_S32 intraQpDelta = 0;
    AX_S32 s32FixQp = 30;
    AX_S32 ctbRcMode;
    AX_S32 qpMapType;
    AX_S32 qpMapBlkType;
    AX_S32 qpMapBlockUnit;
    AX_BOOL bDeBreathEffect = 0;
    AX_BOOL bRefRingbuf = 0;
    AX_BOOL bRefCompress = 0;
    AX_ROTATION_E rotation = AX_ROTATION_0;
    AX_VENC_CHN_ATTR_T stVencChnAttr;
    memset(&stVencChnAttr, 0, sizeof(AX_VENC_CHN_ATTR_T));

    widthSrc = pstArg->picW;
    heightSrc = pstArg->picH;
    maxPicWidth = pstArg->maxPicW;
    maxPicHeight = pstArg->maxPicH;
    bDeBreathEffect = pstArg->bDeBreathEffect;
    bRefRingbuf = pstArg->bRefRingbuf;
    bRefCompress = pstArg->bRefCompress;
    rcMode = pstArg->rcMode;
    strmBufSize = pstArg->strmBufSize;

    gopLen = pstArg->gopLen;
    qpMin = pstArg->qpMin;
    qpMax = pstArg->qpMax;
    qpMinI = pstArg->qpMinI;
    qpMaxI = pstArg->qpMaxI;
    s32FixQp = pstArg->fixedQp;
#if 0
    if ((rcMode == SAMPLE_RC_VBR) || (rcMode == SAMPLE_RC_AVBR)) {
        /* if user not set qp use def config for vbr/avbr */
        qpMin = pstArg->qpMin ? pstArg->qpMin : 31;
        qpMax = pstArg->qpMax ? pstArg->qpMax : 46;
        qpMinI = pstArg->qpMinI ? pstArg->qpMinI : 31;
        qpMaxI = pstArg->qpMaxI ? pstArg->qpMaxI : 46;
    }
#endif
    maxIprop = pstArg->maxIprop ? pstArg->maxIprop : 40;
    if( enType == PT_H265) {
        minIprop = pstArg->minIprop ? pstArg->minIprop : 30;
    } else {
        minIprop = pstArg->minIprop ? pstArg->minIprop : 10;
    }

    virILen = pstArg->virILen;
    bitRate = pstArg->bitRate;
    gopType = pstArg->gopMode;
    intraQpDelta = pstArg->IQpDelta;
    qpMapType = pstArg->qpMapQpType;
    qpMapBlkType = pstArg->qpMapBlkType;
    qpMapBlockUnit = pstArg->qpMapBlkUnit;
    ctbRcMode = pstArg->ctbRcMode;
    rotation = pstArg->rotation;
    u32IQp = pstArg->IQp;
    u32PQp = pstArg->PQp;
    stVencChnAttr.stVencAttr.enType = enType;
    stVencChnAttr.stVencAttr.u32PicWidthSrc = widthSrc;   /*the input picture width*/
    stVencChnAttr.stVencAttr.u32PicHeightSrc = heightSrc; /*the input picture height*/
    stVencChnAttr.stVencAttr.u32MaxPicWidth = maxPicWidth;
    stVencChnAttr.stVencAttr.u32MaxPicHeight = maxPicHeight;
    stVencChnAttr.stVencAttr.enLinkMode = pstArg->bLinkMode ? AX_LINK_MODE : AX_UNLINK_MODE;
    stVencChnAttr.stVencAttr.enMemSource = pstArg->bSourcePool ? AX_MEMORY_SOURCE_POOL : AX_MEMORY_SOURCE_CMM;
    stVencChnAttr.stVencAttr.u8InFifoDepth = 4;
    stVencChnAttr.stVencAttr.u8OutFifoDepth = 4;
    stVencChnAttr.stVencAttr.enRotation = rotation;
    stVencChnAttr.stVencAttr.bDeBreathEffect = bDeBreathEffect;
    stVencChnAttr.stVencAttr.bRefRingbuf = bRefRingbuf;
    stVencChnAttr.stVencAttr.bRefCompress = bRefCompress;
    stVencChnAttr.stVencAttr.u32BufSize = strmBufSize;

    stVencChnAttr.stRcAttr.stFrameRate.fSrcFrameRate = pstArg->srcFrameRate;
    stVencChnAttr.stRcAttr.stFrameRate.fDstFrameRate = pstArg->dstFrameRate;
    /* crop setting */
    if (pstArg->bCrop) {
        stVencChnAttr.stVencAttr.stCropCfg.bEnable = AX_TRUE;
        stVencChnAttr.stVencAttr.stCropCfg.stRect.s32X = pstArg->cropX;
        stVencChnAttr.stVencAttr.stCropCfg.stRect.s32Y = pstArg->cropY;
        stVencChnAttr.stVencAttr.stCropCfg.stRect.u32Width = pstArg->cropW;
        stVencChnAttr.stVencAttr.stCropCfg.stRect.u32Height = pstArg->cropH;
    }
    SAMPLE_LOG_INFO("Common prepare: attr type:%d, rc mode:%d\n",stVencChnAttr.stVencAttr.enType, rcMode);
    switch (stVencChnAttr.stVencAttr.enType) {

    case PT_H265: {
        stVencChnAttr.stVencAttr.enProfile = AX_VENC_HEVC_MAIN_PROFILE;
        if (-1 == pstArg->level) {
          stVencChnAttr.stVencAttr.enLevel = AX_VENC_HEVC_LEVEL_5_1;
        } else {
          stVencChnAttr.stVencAttr.enLevel = pstArg->level;
        }
        stVencChnAttr.stVencAttr.enTier = AX_VENC_HEVC_MAIN_TIER;
        if (rcMode == SAMPLE_RC_CBR) {
            AX_VENC_H265_CBR_T stH265Cbr;
            memset(&stH265Cbr, 0, sizeof(AX_VENC_H265_CBR_T));
            stVencChnAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_H265CBR;
            stVencChnAttr.stRcAttr.s32FirstFrameStartQp = pstArg->startQp;
            stH265Cbr.u32Gop = gopLen;
            stH265Cbr.u32BitRate = bitRate;
            stH265Cbr.u32MinQp = qpMin;
            stH265Cbr.u32MaxQp = qpMax;
            stH265Cbr.u32MinIQp = qpMinI;
            stH265Cbr.u32MaxIQp = qpMaxI;
            stH265Cbr.s32IntraQpDelta = intraQpDelta;
            stH265Cbr.u32IdrQpDeltaRange = pstArg->qpDeltaRgn;
            stH265Cbr.s32DeBreathQpDelta = -2;
            stH265Cbr.u32MaxIprop = maxIprop;
            stH265Cbr.u32MinIprop = minIprop;
            if (-1 == pstArg->statTime) {
              stH265Cbr.u32StatTime = 2;
            } else {
              stH265Cbr.u32StatTime = pstArg->statTime;
            }

            /* new add, keep default vlaue */
            stH265Cbr.u32BlockRcSize = pstArg->blkRcSize;
            stH265Cbr.s32MinFrameQp = pstArg->minFrmQp;
            stH265Cbr.s32MaxFrameQp = pstArg->maxFrmQp;
            stH265Cbr.s32MinIFrameQp = pstArg->minIFrmQp;
            stH265Cbr.s32MaxIFrameQp = pstArg->maxIFrmQp;
            stH265Cbr.s32CbQpOffset = pstArg->cbQpOffset;
            stH265Cbr.s32CrQpOffset = pstArg->crQpOffset;
            stH265Cbr.u32MotionSen = pstArg->motionSen;
            stH265Cbr.u32MotionAlpha = pstArg->motionAlpha;
            stH265Cbr.u32StillIBitPercent = pstArg->stillIBitPct;
            stH265Cbr.bCtuBitsRefEn = pstArg->ctuBitsRefEn;
            stH265Cbr.s32CtuBitsRefQpDeltaRange = pstArg->ctuBitsRefRgn;

            // stH265Cbr.stQpmapInfo.enQpmapQpType = qpMapType;
            // stH265Cbr.stQpmapInfo.enQpmapBlockType = qpMapBlkType;
            // stH265Cbr.stQpmapInfo.enQpmapBlockUnit = qpMapBlockUnit;
            // stH265Cbr.stQpmapInfo.enCtbRcMode = ctbRcMode;
            stH265Cbr.stQpmapInfoV1.bActOnIFrm = 0;
            stH265Cbr.stQpmapInfoV1.bQpMapFinely = 1;
            stH265Cbr.stQpmapInfoV1.stQpMap1.bUseMap = 0;
            stH265Cbr.stQpmapInfoV1.stQpMap2.bUseMap = 0;
            stH265Cbr.stQpmapInfoV1.stUseLocalMap.bUseMap = 0;

            SAMPLE_LOG_INFO("H265 CBR: IQp:%d-%d FrmIQp:%d-%d bUseMap:%d-%d-%d\n",
            stH265Cbr.u32MinQp, stH265Cbr.u32MaxQp, stH265Cbr.s32MinFrameQp, stH265Cbr.s32MaxFrameQp,
            stH265Cbr.stQpmapInfoV1.stQpMap1.bUseMap, stH265Cbr.stQpmapInfoV1.stQpMap2.bUseMap, stH265Cbr.stQpmapInfoV1.stUseLocalMap.bUseMap);
            memcpy(&stVencChnAttr.stRcAttr.stH265Cbr, &stH265Cbr, sizeof(AX_VENC_H265_CBR_T));

        } else if (rcMode == SAMPLE_RC_VBR) {
            AX_VENC_H265_VBR_T stH265Vbr;
            memset(&stH265Vbr, 0, sizeof(AX_VENC_H265_VBR_T));
            stVencChnAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_H265VBR;
            stVencChnAttr.stRcAttr.s32FirstFrameStartQp = pstArg->startQp;
            stH265Vbr.u32Gop = gopLen;
            stH265Vbr.u32MaxBitRate = bitRate;
            stH265Vbr.enVQ = pstArg->vq;
            stH265Vbr.u32MinQp = qpMin;
            stH265Vbr.u32MaxQp = qpMax;
            stH265Vbr.u32MinIQp = qpMinI;
            stH265Vbr.u32MaxIQp = qpMaxI;
            stH265Vbr.s32IntraQpDelta = intraQpDelta;
            stH265Vbr.u32IdrQpDeltaRange = pstArg->qpDeltaRgn;
            stH265Vbr.u32ChangePos = pstArg->chgPos;
            stH265Vbr.s32DeBreathQpDelta = -2;
            if (-1 == pstArg->statTime) {
              stH265Vbr.u32StatTime = 2;
            } else {
              stH265Vbr.u32StatTime = pstArg->statTime;
            }
            /* new add, keep default vlaue */
            stH265Vbr.u32BlockRcSize = pstArg->blkRcSize;
            stH265Vbr.s32MinFrameQp = pstArg->minFrmQp;
            stH265Vbr.s32MaxFrameQp = pstArg->maxFrmQp;
            stH265Vbr.s32MinIFrameQp = pstArg->minIFrmQp;
            stH265Vbr.s32MaxIFrameQp = pstArg->maxIFrmQp;
            stH265Vbr.s32CbQpOffset = pstArg->cbQpOffset;
            stH265Vbr.s32CrQpOffset = pstArg->crQpOffset;
            stH265Vbr.u32MotionSen = pstArg->motionSen;
            stH265Vbr.u32MotionAlpha = pstArg->motionAlpha;
            stH265Vbr.u32StillIBitPercent = pstArg->stillIBitPct;
            stH265Vbr.bCtuBitsRefEn = pstArg->ctuBitsRefEn;
            stH265Vbr.s32CtuBitsRefQpDeltaRange = pstArg->ctuBitsRefRgn;

            // stH265Vbr.stQpmapInfo.enQpmapQpType = qpMapType;
            // stH265Vbr.stQpmapInfo.enQpmapBlockType = qpMapBlkType;
            // stH265Vbr.stQpmapInfo.enQpmapBlockUnit = qpMapBlockUnit;
            // stH265Vbr.stQpmapInfo.enCtbRcMode = ctbRcMode;
            stH265Vbr.stQpmapInfoV1.bActOnIFrm = 0;
            stH265Vbr.stQpmapInfoV1.bQpMapFinely = 1;
            stH265Vbr.stQpmapInfoV1.stQpMap1.bUseMap = 0;
            stH265Vbr.stQpmapInfoV1.stQpMap2.bUseMap = 0;
            stH265Vbr.stQpmapInfoV1.stUseLocalMap.bUseMap = 0;

            SAMPLE_LOG_INFO("H265 VBR: IQp:%d-%d FrmIQp:%d-%d\n", stH265Vbr.u32MinQp, stH265Vbr.u32MaxQp, stH265Vbr.s32MinFrameQp, stH265Vbr.s32MaxFrameQp);
            memcpy(&stVencChnAttr.stRcAttr.stH265Vbr, &stH265Vbr, sizeof(AX_VENC_H265_VBR_T));

        } else if (rcMode == SAMPLE_RC_AVBR) {
            AX_VENC_H265_AVBR_T stH265AVbr;
            memset(&stH265AVbr, 0, sizeof(AX_VENC_H265_AVBR_T));
            stVencChnAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_H265AVBR;
            stVencChnAttr.stRcAttr.s32FirstFrameStartQp = pstArg->startQp;
            stH265AVbr.u32Gop = gopLen;
            stH265AVbr.u32MaxBitRate = bitRate;
            stH265AVbr.u32MinQp = qpMin;
            stH265AVbr.u32MaxQp = qpMax;
            stH265AVbr.u32MinIQp = qpMinI;
            stH265AVbr.u32MaxIQp = qpMaxI;
            stH265AVbr.s32IntraQpDelta = intraQpDelta;
            stH265AVbr.u32IdrQpDeltaRange = pstArg->qpDeltaRgn;
            stH265AVbr.s32DeBreathQpDelta = -2;
            if (-1 == pstArg->statTime) {
              stH265AVbr.u32StatTime = 2;
            } else {
              stH265AVbr.u32StatTime = pstArg->statTime;
            }
            stH265AVbr.u32ChangePos = pstArg->chgPos;
            stH265AVbr.u32MinStillPercent = pstArg->minStillPct;
            stH265AVbr.u32MaxStillQp = pstArg->maxStillQp;

            /* new add, keep default vlaue */
            stH265AVbr.u32BlockRcSize = pstArg->blkRcSize;
            stH265AVbr.s32MinFrameQp = pstArg->minFrmQp;
            stH265AVbr.s32MaxFrameQp = pstArg->maxFrmQp;
            stH265AVbr.s32MinIFrameQp = pstArg->minIFrmQp;
            stH265AVbr.s32MaxIFrameQp = pstArg->maxIFrmQp;
            stH265AVbr.s32CbQpOffset = pstArg->cbQpOffset;
            stH265AVbr.s32CrQpOffset = pstArg->crQpOffset;
            stH265AVbr.u32MotionSen = pstArg->motionSen;
            stH265AVbr.u32MotionAlpha = pstArg->motionAlpha;
            stH265AVbr.u32StillIBitPercent = pstArg->stillIBitPct;
            stH265AVbr.bCtuBitsRefEn = pstArg->ctuBitsRefEn;
            stH265AVbr.s32CtuBitsRefQpDeltaRange = pstArg->ctuBitsRefRgn;
            stH265AVbr.s32Alpha = pstArg->alpha;
            stH265AVbr.s32Beta = pstArg->beta;
            stH265AVbr.s32WeightSum = pstArg->weightSum;

            // stH265AVbr.stQpmapInfo.enQpmapQpType = qpMapType;
            // stH265AVbr.stQpmapInfo.enQpmapBlockType = qpMapBlkType;
            // stH265AVbr.stQpmapInfo.enQpmapBlockUnit = qpMapBlockUnit;
            // stH265AVbr.stQpmapInfo.enCtbRcMode = ctbRcMode;
            stH265AVbr.stQpmapInfoV1.bActOnIFrm = 0;
            stH265AVbr.stQpmapInfoV1.bQpMapFinely = 1;
            stH265AVbr.stQpmapInfoV1.stQpMap1.bUseMap = 0;
            stH265AVbr.stQpmapInfoV1.stQpMap2.bUseMap = 0;
            stH265AVbr.stQpmapInfoV1.stUseLocalMap.bUseMap = 0;

            SAMPLE_LOG_INFO("H265 AVBR: IQp:%d-%d FrmIQp:%d-%d\n", stH265AVbr.u32MinQp, stH265AVbr.u32MaxQp, stH265AVbr.s32MinFrameQp, stH265AVbr.s32MaxFrameQp);
            memcpy(&stVencChnAttr.stRcAttr.stH265AVbr, &stH265AVbr, sizeof(AX_VENC_H265_AVBR_T));

        } else if (rcMode == SAMPLE_RC_CVBR) {
            AX_VENC_H265_CVBR_T stH265CVbr;
            memset(&stH265CVbr, 0, sizeof(AX_VENC_H265_CVBR_T));
            stVencChnAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_H265CVBR;
            stVencChnAttr.stRcAttr.s32FirstFrameStartQp = pstArg->startQp;
            stH265CVbr.u32Gop = gopLen;
            stH265CVbr.u32MaxBitRate = bitRate;

            stH265CVbr.u32MinQp = qpMin;
            stH265CVbr.u32MaxQp = qpMax;
            stH265CVbr.u32MinIQp = qpMinI;
            stH265CVbr.u32MaxIQp = qpMaxI;
            stH265CVbr.s32IntraQpDelta = intraQpDelta;

            stH265CVbr.u32MaxIprop = maxIprop;
            stH265CVbr.u32MinIprop = minIprop;

            stH265CVbr.u32MinQpDelta = pstArg->minQpDelta;
            stH265CVbr.u32MaxQpDelta = pstArg->maxQpDelta;
            stH265CVbr.u32IdrQpDeltaRange = pstArg->qpDeltaRgn;
            stH265CVbr.s32DeBreathQpDelta = -2;
            stH265CVbr.u32LongTermMinBitrate = pstArg->ltMinBt;
            stH265CVbr.u32LongTermMaxBitrate = pstArg->ltMaxBt;
            stH265CVbr.u32LongTermStatTime = pstArg->ltStaTime;
            stH265CVbr.u32ShortTermStatTime = pstArg->shtStaTime;
            if (-1 == pstArg->statTime) {
              stH265CVbr.u32StatTime = 2;
            } else {
              stH265CVbr.u32StatTime = pstArg->statTime;
            }
            stH265CVbr.u32ExtraBitPercent = pstArg->extBitPct;
            stH265CVbr.u32LongTermStatTimeUnit = pstArg->ltStaTimeUnit;

            /* new add, keep default vlaue */
            stH265CVbr.u32BlockRcSize = pstArg->blkRcSize;
            stH265CVbr.s32MinFrameQp = pstArg->minFrmQp;
            stH265CVbr.s32MaxFrameQp = pstArg->maxFrmQp;
            stH265CVbr.s32MinIFrameQp = pstArg->minIFrmQp;
            stH265CVbr.s32MaxIFrameQp = pstArg->maxIFrmQp;
            stH265CVbr.s32CbQpOffset = pstArg->cbQpOffset;
            stH265CVbr.s32CrQpOffset = pstArg->crQpOffset;
            stH265CVbr.u32MotionSen = pstArg->motionSen;
            stH265CVbr.u32MotionAlpha = pstArg->motionAlpha;
            stH265CVbr.u32StillIBitPercent = pstArg->stillIBitPct;
            stH265CVbr.bCtuBitsRefEn = pstArg->ctuBitsRefEn;
            stH265CVbr.s32CtuBitsRefQpDeltaRange = pstArg->ctuBitsRefRgn;
            stH265CVbr.s32Alpha = pstArg->alpha;
            stH265CVbr.s32Beta = pstArg->beta;
            stH265CVbr.s32WeightSum = pstArg->weightSum;

            // stH265CVbr.stQpmapInfo.enQpmapQpType = qpMapType;
            // stH265CVbr.stQpmapInfo.enQpmapBlockType = qpMapBlkType;
            // stH265CVbr.stQpmapInfo.enQpmapBlockUnit = qpMapBlockUnit;
            // stH265CVbr.stQpmapInfo.enCtbRcMode = ctbRcMode;
            stH265CVbr.stQpmapInfoV1.bActOnIFrm = 0;
            stH265CVbr.stQpmapInfoV1.bQpMapFinely = 1;
            stH265CVbr.stQpmapInfoV1.stQpMap1.bUseMap = 0;
            stH265CVbr.stQpmapInfoV1.stQpMap2.bUseMap = 0;
            stH265CVbr.stQpmapInfoV1.stUseLocalMap.bUseMap = 0;

            SAMPLE_LOG_INFO("H265 CVBR: IQp:%d-%d FrmIQp:%d-%d\n", stH265CVbr.u32MinQp, stH265CVbr.u32MaxQp, stH265CVbr.s32MinFrameQp, stH265CVbr.s32MaxFrameQp);
            memcpy(&stVencChnAttr.stRcAttr.stH265CVbr, &stH265CVbr, sizeof(AX_VENC_H265_CVBR_T));

        } else if (rcMode == SAMPLE_RC_FIXQP) {
            AX_VENC_H265_FIXQP_T stH265FixQp;
            memset(&stH265FixQp, 0, sizeof(AX_VENC_H265_FIXQP_T));
            stVencChnAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_H265FIXQP;
            stVencChnAttr.stRcAttr.s32FirstFrameStartQp = pstArg->startQp;
            stH265FixQp.u32Gop = gopLen;
            stH265FixQp.u32IQp = u32IQp;
            stH265FixQp.u32PQp = u32PQp;
            stH265FixQp.u32BQp = 32;
            SAMPLE_LOG_INFO("H265 FIXQP: IQp:%d PQp:%d\n", stH265FixQp.u32IQp, stH265FixQp.u32PQp);
            memcpy(&stVencChnAttr.stRcAttr.stH265FixQp, &stH265FixQp, sizeof(AX_VENC_H265_FIXQP_T));

        } else if (rcMode == SAMPLE_RC_QPMAP) {
            AX_VENC_H265_QPMAP_T stH265QpMap;
            memset(&stH265QpMap, 0, sizeof(AX_VENC_H265_QPMAP_T));
            stVencChnAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_H265QPMAP;
            stVencChnAttr.stRcAttr.s32FirstFrameStartQp = pstArg->startQp;

            // stH265QpMap.stQpmapInfo.enQpmapQpType = qpMapType;
            // stH265QpMap.stQpmapInfo.enQpmapBlockUnit = qpMapBlockUnit;
            // stH265QpMap.stQpmapInfo.enQpmapBlockType = qpMapBlkType;
            // stH265QpMap.stQpmapInfo.enCtbRcMode = ctbRcMode;
            stH265QpMap.stQpmapInfoV1.bActOnIFrm = 0;
            stH265QpMap.stQpmapInfoV1.bQpMapFinely = 1;
            stH265QpMap.stQpmapInfoV1.stQpMap1.bUseMap = 0;
            stH265QpMap.stQpmapInfoV1.stQpMap2.bUseMap = 0;
            stH265QpMap.stQpmapInfoV1.stUseLocalMap.bUseMap = 0;

            stH265QpMap.u32Gop = gopLen;
            stH265QpMap.u32TargetBitRate = bitRate;
            SAMPLE_LOG_INFO("H265 QPMAP: \n");
            memcpy(&stVencChnAttr.stRcAttr.stH265QpMap, &stH265QpMap, sizeof(AX_VENC_H265_QPMAP_T));
        }
        break;
    }

    case PT_H264: {
        stVencChnAttr.stVencAttr.enProfile = pstArg->profile;
        if (-1 == pstArg->level) {
          stVencChnAttr.stVencAttr.enLevel = AX_VENC_H264_LEVEL_5_1;
        } else {
          stVencChnAttr.stVencAttr.enLevel = pstArg->level;
        }
        if (rcMode == SAMPLE_RC_CBR) {
            AX_VENC_H264_CBR_T stH264Cbr;
            memset(&stH264Cbr, 0, sizeof(AX_VENC_H264_CBR_T));
            stVencChnAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_H264CBR;
            stVencChnAttr.stRcAttr.s32FirstFrameStartQp = pstArg->startQp;
            stH264Cbr.u32Gop = gopLen;
            stH264Cbr.u32BitRate = bitRate;
            stH264Cbr.u32MinQp = qpMin;
            stH264Cbr.u32MaxQp = qpMax;
            stH264Cbr.u32MinIQp = qpMinI;
            stH264Cbr.u32MaxIQp = qpMaxI;
            stH264Cbr.s32IntraQpDelta = intraQpDelta;
            stH264Cbr.u32IdrQpDeltaRange = pstArg->qpDeltaRgn;
            stH264Cbr.s32DeBreathQpDelta = -2;
            stH264Cbr.u32MaxIprop = maxIprop;
            stH264Cbr.u32MinIprop = minIprop;

            if (-1 == pstArg->statTime) {
              stH264Cbr.u32StatTime = 2;
            } else {
              stH264Cbr.u32StatTime = pstArg->statTime;
            }
            /* new add, keep default vlaue */
            stH264Cbr.u32BlockRcSize = pstArg->blkRcSize;
            stH264Cbr.s32MinFrameQp = pstArg->minFrmQp;
            stH264Cbr.s32MaxFrameQp = pstArg->maxFrmQp;
            stH264Cbr.s32MinIFrameQp = pstArg->minIFrmQp;
            stH264Cbr.s32MaxIFrameQp = pstArg->maxIFrmQp;
            stH264Cbr.s32CbQpOffset = pstArg->cbQpOffset;
            stH264Cbr.s32CrQpOffset = pstArg->crQpOffset;
            stH264Cbr.u32MotionSen = pstArg->motionSen;
            stH264Cbr.u32MotionAlpha = pstArg->motionAlpha;
            stH264Cbr.u32StillIBitPercent = pstArg->stillIBitPct;
            stH264Cbr.bCtuBitsRefEn = pstArg->ctuBitsRefEn;
            stH264Cbr.s32CtuBitsRefQpDeltaRange = pstArg->ctuBitsRefRgn;

            // stH264Cbr.stQpmapInfo.enQpmapQpType = qpMapType;
            // stH264Cbr.stQpmapInfo.enQpmapBlockType = qpMapBlkType;
            // stH264Cbr.stQpmapInfo.enQpmapBlockUnit = qpMapBlockUnit;
            // stH264Cbr.stQpmapInfo.enCtbRcMode = ctbRcMode;
            stH264Cbr.stQpmapInfoV1.bActOnIFrm = 0;
            stH264Cbr.stQpmapInfoV1.bQpMapFinely = 1;
            stH264Cbr.stQpmapInfoV1.stQpMap1.bUseMap = 0;
            stH264Cbr.stQpmapInfoV1.stQpMap2.bUseMap = 0;
            stH264Cbr.stQpmapInfoV1.stUseLocalMap.bUseMap = 0;

            memcpy(&stVencChnAttr.stRcAttr.stH264Cbr, &stH264Cbr, sizeof(AX_VENC_H264_CBR_T));

        } else if (rcMode == SAMPLE_RC_VBR) {
            AX_VENC_H264_VBR_T stH264Vbr;
            memset(&stH264Vbr, 0, sizeof(AX_VENC_H264_VBR_T));
            stVencChnAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_H264VBR;
            stVencChnAttr.stRcAttr.s32FirstFrameStartQp = pstArg->startQp;
            stH264Vbr.u32Gop = gopLen;
            stH264Vbr.u32MaxBitRate = bitRate;
            stH264Vbr.enVQ = pstArg->vq;
            stH264Vbr.u32MinQp = qpMin;
            stH264Vbr.u32MaxQp = qpMax;
            stH264Vbr.u32MinIQp = qpMinI;
            stH264Vbr.u32MaxIQp = qpMaxI;
            stH264Vbr.s32IntraQpDelta = intraQpDelta;
            stH264Vbr.u32IdrQpDeltaRange = pstArg->qpDeltaRgn;
            stH264Vbr.u32ChangePos = pstArg->chgPos;
            stH264Vbr.s32DeBreathQpDelta = -2;
            if (-1 == pstArg->statTime) {
              stH264Vbr.u32StatTime = 2;
            } else {
              stH264Vbr.u32StatTime = pstArg->statTime;
            }
            /* new add, keep default vlaue */
            stH264Vbr.u32BlockRcSize = pstArg->blkRcSize;
            stH264Vbr.s32MinFrameQp = pstArg->minFrmQp;
            stH264Vbr.s32MaxFrameQp = pstArg->maxFrmQp;
            stH264Vbr.s32MinIFrameQp = pstArg->minIFrmQp;
            stH264Vbr.s32MaxIFrameQp = pstArg->maxIFrmQp;
            stH264Vbr.s32CbQpOffset = pstArg->cbQpOffset;
            stH264Vbr.s32CrQpOffset = pstArg->crQpOffset;
            stH264Vbr.u32MotionSen = pstArg->motionSen;
            stH264Vbr.u32MotionAlpha = pstArg->motionAlpha;
            stH264Vbr.u32StillIBitPercent = pstArg->stillIBitPct;
            stH264Vbr.bCtuBitsRefEn = pstArg->ctuBitsRefEn;
            stH264Vbr.s32CtuBitsRefQpDeltaRange = pstArg->ctuBitsRefRgn;

            // stH264Vbr.stQpmapInfo.enQpmapQpType = qpMapType;
            // stH264Vbr.stQpmapInfo.enQpmapBlockType = qpMapBlkType;
            // stH264Vbr.stQpmapInfo.enQpmapBlockUnit = qpMapBlockUnit;
            // stH264Vbr.stQpmapInfo.enCtbRcMode = ctbRcMode;
            stH264Vbr.stQpmapInfoV1.bActOnIFrm = 0;
            stH264Vbr.stQpmapInfoV1.bQpMapFinely = 1;
            stH264Vbr.stQpmapInfoV1.stQpMap1.bUseMap = 0;
            stH264Vbr.stQpmapInfoV1.stQpMap2.bUseMap = 0;
            stH264Vbr.stQpmapInfoV1.stUseLocalMap.bUseMap = 0;

            memcpy(&stVencChnAttr.stRcAttr.stH264Vbr, &stH264Vbr, sizeof(AX_VENC_H264_VBR_T));

        } else if (rcMode == SAMPLE_RC_AVBR) {
            AX_VENC_H264_AVBR_T stH264AVbr;
            memset(&stH264AVbr, 0, sizeof(AX_VENC_H264_AVBR_T));
            stVencChnAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_H264AVBR;
            stVencChnAttr.stRcAttr.s32FirstFrameStartQp = pstArg->startQp;
            stH264AVbr.u32Gop = gopLen;
            stH264AVbr.u32MaxBitRate = bitRate;
            stH264AVbr.u32MinQp = qpMin;
            stH264AVbr.u32MaxQp = qpMax;
            stH264AVbr.u32MinIQp = qpMinI;
            stH264AVbr.u32MaxIQp = qpMaxI;
            stH264AVbr.s32IntraQpDelta = intraQpDelta;
            stH264AVbr.u32IdrQpDeltaRange = pstArg->qpDeltaRgn;
            stH264AVbr.s32DeBreathQpDelta = -2;
            if (-1 == pstArg->statTime) {
              stH264AVbr.u32StatTime = 2;
            } else {
              stH264AVbr.u32StatTime = pstArg->statTime;
            }
            stH264AVbr.u32ChangePos = pstArg->chgPos;
            stH264AVbr.u32MinStillPercent = pstArg->minStillPct;
            stH264AVbr.u32MaxStillQp = pstArg->maxStillQp;

            /* new add, keep default vlaue */
            stH264AVbr.u32BlockRcSize = pstArg->blkRcSize;
            stH264AVbr.s32MinFrameQp = pstArg->minFrmQp;
            stH264AVbr.s32MaxFrameQp = pstArg->maxFrmQp;
            stH264AVbr.s32MinIFrameQp = pstArg->minIFrmQp;
            stH264AVbr.s32MaxIFrameQp = pstArg->maxIFrmQp;
            stH264AVbr.s32CbQpOffset = pstArg->cbQpOffset;
            stH264AVbr.s32CrQpOffset = pstArg->crQpOffset;
            stH264AVbr.u32MotionSen = pstArg->motionSen;
            stH264AVbr.u32MotionAlpha = pstArg->motionAlpha;
            stH264AVbr.u32StillIBitPercent = pstArg->stillIBitPct;
            stH264AVbr.bCtuBitsRefEn = pstArg->ctuBitsRefEn;
            stH264AVbr.s32CtuBitsRefQpDeltaRange = pstArg->ctuBitsRefRgn;
            stH264AVbr.s32Alpha = pstArg->alpha;
            stH264AVbr.s32Beta = pstArg->beta;
            stH264AVbr.s32WeightSum = pstArg->weightSum;

            // stH264AVbr.stQpmapInfo.enQpmapQpType = qpMapType;
            // stH264AVbr.stQpmapInfo.enQpmapBlockType = qpMapBlkType;
            // stH264AVbr.stQpmapInfo.enQpmapBlockUnit = qpMapBlockUnit;
            // stH264AVbr.stQpmapInfo.enCtbRcMode = ctbRcMode;
            stH264AVbr.stQpmapInfoV1.bActOnIFrm = 0;
            stH264AVbr.stQpmapInfoV1.bQpMapFinely = 1;
            stH264AVbr.stQpmapInfoV1.stQpMap1.bUseMap = 0;
            stH264AVbr.stQpmapInfoV1.stQpMap2.bUseMap = 0;
            stH264AVbr.stQpmapInfoV1.stUseLocalMap.bUseMap = 0;

            SAMPLE_LOG_INFO("H264 AVBR: CbQpOffset:%d/%d CrQpOffset:%d/%d\n", stH264AVbr.s32CbQpOffset, pstArg->cbQpOffset, stH264AVbr.s32CrQpOffset, pstArg->crQpOffset);
            memcpy(&stVencChnAttr.stRcAttr.stH264AVbr, &stH264AVbr, sizeof(AX_VENC_H264_AVBR_T));

        } else if (rcMode == SAMPLE_RC_CVBR) {
            AX_VENC_H264_CVBR_T stH264CVbr;
            memset(&stH264CVbr, 0, sizeof(AX_VENC_H264_CVBR_T));
            stVencChnAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_H264CVBR;
            stVencChnAttr.stRcAttr.s32FirstFrameStartQp = pstArg->startQp;
            stH264CVbr.u32Gop = gopLen;
            stH264CVbr.u32MaxBitRate = bitRate;

            stH264CVbr.u32MinQp = qpMin;
            stH264CVbr.u32MaxQp = qpMax;
            stH264CVbr.u32MinIQp = qpMinI;
            stH264CVbr.u32MaxIQp = qpMaxI;
            stH264CVbr.s32IntraQpDelta = intraQpDelta;
            stH264CVbr.u32IdrQpDeltaRange = pstArg->qpDeltaRgn;
            stH264CVbr.s32DeBreathQpDelta = -2;
            stH264CVbr.u32MaxIprop = maxIprop;
            stH264CVbr.u32MinIprop = minIprop;

            stH264CVbr.u32MinQpDelta = pstArg->minQpDelta;
            stH264CVbr.u32MaxQpDelta = pstArg->maxQpDelta;

            stH264CVbr.u32LongTermMinBitrate = pstArg->ltMinBt;
            stH264CVbr.u32LongTermMaxBitrate = pstArg->ltMaxBt;
            stH264CVbr.u32LongTermStatTime = pstArg->ltStaTime;
            stH264CVbr.u32ShortTermStatTime = pstArg->shtStaTime;
            if (-1 == pstArg->statTime) {
              stH264CVbr.u32StatTime = 2;
            } else {
              stH264CVbr.u32StatTime = pstArg->statTime;
            }
            stH264CVbr.u32ExtraBitPercent = pstArg->extBitPct;
            stH264CVbr.u32LongTermStatTimeUnit = pstArg->ltStaTimeUnit;

            /* new add, keep default vlaue */
            stH264CVbr.u32BlockRcSize = pstArg->blkRcSize;
            stH264CVbr.s32MinFrameQp = pstArg->minFrmQp;
            stH264CVbr.s32MaxFrameQp = pstArg->maxFrmQp;
            stH264CVbr.s32MinIFrameQp = pstArg->minIFrmQp;
            stH264CVbr.s32MaxIFrameQp = pstArg->maxIFrmQp;
            stH264CVbr.s32CbQpOffset = pstArg->cbQpOffset;
            stH264CVbr.s32CrQpOffset = pstArg->crQpOffset;
            stH264CVbr.u32MotionSen = pstArg->motionSen;
            stH264CVbr.u32MotionAlpha = pstArg->motionAlpha;
            stH264CVbr.u32StillIBitPercent = pstArg->stillIBitPct;
            stH264CVbr.bCtuBitsRefEn = pstArg->ctuBitsRefEn;
            stH264CVbr.s32CtuBitsRefQpDeltaRange = pstArg->ctuBitsRefRgn;
            stH264CVbr.s32Alpha = pstArg->alpha;
            stH264CVbr.s32Beta = pstArg->beta;
            stH264CVbr.s32WeightSum = pstArg->weightSum;

            // stH264CVbr.stQpmapInfo.enQpmapQpType = qpMapType;
            // stH264CVbr.stQpmapInfo.enQpmapBlockType = qpMapBlkType;
            // stH264CVbr.stQpmapInfo.enQpmapBlockUnit = qpMapBlockUnit;
            // stH264CVbr.stQpmapInfo.enCtbRcMode = ctbRcMode;
            stH264CVbr.stQpmapInfoV1.bActOnIFrm = 0;
            stH264CVbr.stQpmapInfoV1.bQpMapFinely = 1;
            stH264CVbr.stQpmapInfoV1.stQpMap1.bUseMap = 0;
            stH264CVbr.stQpmapInfoV1.stQpMap2.bUseMap = 0;
            stH264CVbr.stQpmapInfoV1.stUseLocalMap.bUseMap = 0;

            memcpy(&stVencChnAttr.stRcAttr.stH264CVbr, &stH264CVbr, sizeof(AX_VENC_H264_CVBR_T));

        } else if (rcMode == SAMPLE_RC_FIXQP) {
            AX_VENC_H264_FIXQP_T stH264FixQp;
            memset(&stH264FixQp, 0, sizeof(AX_VENC_H264_FIXQP_T));
            stVencChnAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_H264FIXQP;
            stVencChnAttr.stRcAttr.s32FirstFrameStartQp = pstArg->startQp;
            stH264FixQp.u32Gop = gopLen;
            stH264FixQp.u32IQp = u32IQp;
            stH264FixQp.u32PQp = u32PQp;
            stH264FixQp.u32BQp = 32;

            memcpy(&stVencChnAttr.stRcAttr.stH264FixQp, &stH264FixQp, sizeof(AX_VENC_H264_FIXQP_T));

        } else if (rcMode == SAMPLE_RC_QPMAP) {
            AX_VENC_H264_QPMAP_T stH264QpMap;
            memset(&stH264QpMap, 0, sizeof(AX_VENC_H264_QPMAP_T));
            stVencChnAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_H264QPMAP;
            stVencChnAttr.stRcAttr.s32FirstFrameStartQp = pstArg->startQp;

            stH264QpMap.stQpmapInfo.enQpmapQpType = qpMapType;
            stH264QpMap.stQpmapInfo.enQpmapBlockUnit = qpMapBlockUnit;
            stH264QpMap.stQpmapInfo.enQpmapBlockType = qpMapBlkType;
            stH264QpMap.stQpmapInfo.enCtbRcMode = ctbRcMode;

            stH264QpMap.u32Gop = gopLen;
            stH264QpMap.u32TargetBitRate = bitRate;
            memcpy(&stVencChnAttr.stRcAttr.stH264QpMap, &stH264QpMap, sizeof(AX_VENC_H264_QPMAP_T));
        }
        break;
    }

    case PT_JPEG: {
        break;
    }

    case PT_MJPEG: {
        if (rcMode == SAMPLE_RC_CBR) {
            AX_VENC_MJPEG_CBR_T stMjpegCbr;
            memset(&stMjpegCbr, 0, sizeof(stMjpegCbr));

            stVencChnAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_MJPEGCBR;
            stVencChnAttr.stRcAttr.s32FirstFrameStartQp = pstArg->startQp;
            if (-1 == pstArg->statTime) {
              stMjpegCbr.u32StatTime = 1;
            } else {
              stMjpegCbr.u32StatTime = pstArg->statTime;
            }
            stMjpegCbr.u32BitRate = bitRate;
            stMjpegCbr.u32MinQp = qpMin;
            stMjpegCbr.u32MaxQp = qpMax;
            memcpy(&stVencChnAttr.stRcAttr.stMjpegCbr, &stMjpegCbr, sizeof(AX_VENC_MJPEG_CBR_T));

        } else if (rcMode == SAMPLE_RC_VBR) {
            AX_VENC_MJPEG_VBR_T stMjpegVbr;
            memset(&stMjpegVbr, 0, sizeof(stMjpegVbr));

            stVencChnAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_MJPEGVBR;
            stVencChnAttr.stRcAttr.s32FirstFrameStartQp = pstArg->startQp;
            if (-1 == pstArg->statTime) {
              stMjpegVbr.u32StatTime = 1;
            } else {
              stMjpegVbr.u32StatTime = pstArg->statTime;
            }
            stMjpegVbr.u32MaxBitRate = bitRate;
            stMjpegVbr.u32MinQp = qpMin;
            stMjpegVbr.u32MaxQp = qpMax;
            memcpy(&stVencChnAttr.stRcAttr.stMjpegVbr, &stMjpegVbr, sizeof(AX_VENC_MJPEG_VBR_T));

        } else if (rcMode == SAMPLE_RC_FIXQP) {
            AX_VENC_MJPEG_FIXQP_T stMjpegFixQp;

            stVencChnAttr.stRcAttr.enRcMode = AX_VENC_RC_MODE_MJPEGFIXQP;
            stMjpegFixQp.s32FixedQp = s32FixQp;
            memcpy(&stVencChnAttr.stRcAttr.stMjpegFixQp, &stMjpegFixQp, sizeof(AX_VENC_MJPEG_FIXQP_T));
        }
        break;
    }
    default:
        SAMPLE_LOG_ERR("chn-%d: Invalid Codec Format.\n", VeChn);
        s32Ret = -1;
        goto END;
    }

    /* GOP table setting */
    switch (gopType) {
    case AX_VENC_GOPMODE_NORMALP: {
        stVencChnAttr.stGopAttr.enGopMode = AX_VENC_GOPMODE_NORMALP;
        stVencChnAttr.stGopAttr.stNormalP.stPicConfig.f32QpFactor = 0.4624;
        stVencChnAttr.stGopAttr.stNormalP.stPicConfig.f32IntraQpFactor = 0.4624;
        break;
    }
    case AX_VENC_GOPMODE_ONELTR: {
        /* Normal frame configures */
        stVencChnAttr.stGopAttr.enGopMode = AX_VENC_GOPMODE_ONELTR;
        stVencChnAttr.stGopAttr.stOneLTR.stPicConfig.s32QpOffset = 0;
        stVencChnAttr.stGopAttr.stOneLTR.stPicConfig.f32QpFactor = 0.4624;
        /* long-term reference and special frame configure */
        stVencChnAttr.stGopAttr.stOneLTR.stPicSpecialConfig.s32Interval = virILen;
        if (0 == pstArg->virIRefType) {
          stVencChnAttr.stGopAttr.stOneLTR.stPicSpecialConfig.enRefType = AX_VENC_REF_PREV_LAYER;
        } else {
          stVencChnAttr.stGopAttr.stOneLTR.stPicSpecialConfig.enRefType = AX_VENC_REF_SAME_LAYER;
        }
        stVencChnAttr.stGopAttr.stOneLTR.stPicSpecialConfig.s32QpOffset = -2;
        stVencChnAttr.stGopAttr.stOneLTR.stPicSpecialConfig.f32QpFactor = 0.4624;
        break;
    }
    case AX_VENC_GOPMODE_SVC_T: {
        /* SVC-T Configure */
        /* Normal frame configures */
        stVencChnAttr.stGopAttr.enGopMode = AX_VENC_GOPMODE_SVC_T;
        stVencChnAttr.stGopAttr.stSvcT.stPicConfig.s32QpOffset = 0;
        stVencChnAttr.stGopAttr.stSvcT.stPicConfig.f32QpFactor = 0.4624;
        /* long-term reference and special frame configure */
        stVencChnAttr.stGopAttr.stSvcT.stPicSpecialConfig.s32Interval = virILen;
        if(0 == pstArg->virIRefType) {
            stVencChnAttr.stGopAttr.stSvcT.stPicSpecialConfig.enRefType = AX_VENC_REF_PREV_LAYER;
        } else {
            stVencChnAttr.stGopAttr.stSvcT.stPicSpecialConfig.enRefType = AX_VENC_REF_SAME_LAYER;
        }
        stVencChnAttr.stGopAttr.stSvcT.stPicSpecialConfig.s32QpOffset = -2;
        stVencChnAttr.stGopAttr.stSvcT.stPicSpecialConfig.f32QpFactor = 0.4624;
        /* short-term reference and special frame configure */
        stVencChnAttr.stGopAttr.stSvcT.stPicStrConfig.s32Interval = pstArg->svcT3Len;
        if(0 == pstArg->svcT3RefType) {
            stVencChnAttr.stGopAttr.stSvcT.stPicStrConfig.enRefType = AX_VENC_REF_PREV_LAYER;
        } else {
            stVencChnAttr.stGopAttr.stSvcT.stPicStrConfig.enRefType = AX_VENC_REF_SAME_LAYER;
        }
        stVencChnAttr.stGopAttr.stSvcT.stPicStrConfig.s32QpOffset = -2;
        stVencChnAttr.stGopAttr.stSvcT.stPicStrConfig.f32QpFactor = 0.4624;

        break;
    }

    default:
        SAMPLE_LOG_ERR("chn-%d: Invalid gop type(%d).\n", VeChn, gopType);
        goto END;
    }

    memcpy(pstVencChnAttr, &stVencChnAttr, sizeof(AX_VENC_CHN_ATTR_T));

    return AX_SUCCESS;

END:

    return s32Ret;
}

AX_S32 COMMON_VENC_Create(VENC_CHN VeChn, AX_PAYLOAD_TYPE_E enType, SAMPLE_VENC_RC_E rcMode,
                          SAMPLE_VENC_CMD_PARA_T *pstArg)
{
    AX_S32 s32Ret = -1;
    AX_VENC_CHN_ATTR_T stVencChnAttr;


    s32Ret = COMMON_VENC_Prepare(VeChn, enType, rcMode, pstArg, &stVencChnAttr);
    if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: COMMON_VENC_Prepare failed, ret=0x%x\n", VeChn, s32Ret);
        goto END;
    }

    /* create channel */
    s32Ret = AX_VENC_CreateChn(VeChn, &stVencChnAttr);
    if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: AX_VENC_CreateChn failed, ret=0x%x\n", VeChn, s32Ret);
        goto END;
    }

    if (pstArg->bFakeMonochr) {
        //开启伪黑白（Fake Monochrome）编码模式
        s32Ret = AX_VENC_EnableFakeMonochr(VeChn);
        if (AX_SUCCESS != s32Ret) {
            SAMPLE_LOG_ERR("chn-%d: AX_VENC_EnableFakeMonochr, ret=0x%x\n", VeChn, s32Ret);
            goto END;
        }
    }

    return AX_SUCCESS;

END:
    return s32Ret;
}

AX_S32 COMMON_VENC_CreateEx(VENC_CHN *pVeChn, AX_PAYLOAD_TYPE_E enType, SAMPLE_VENC_RC_E rcMode,
                            SAMPLE_VENC_CMD_PARA_T *pstArg)
{
    AX_S32 s32Ret = -1;
    AX_VENC_CHN_ATTR_T stVencChnAttr;
    VENC_CHN VeChn = AX_VENC_INVALID_CHN_ID;

    memset(&stVencChnAttr, 0, sizeof(AX_VENC_CHN_ATTR_T));
    s32Ret = COMMON_VENC_Prepare(VeChn, enType, rcMode, pstArg, &stVencChnAttr);
    if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: COMMON_VENC_Prepare failed, ret=0x%x\n", VeChn, s32Ret);
        goto END;
    }

    /* create channel */
    s32Ret = AX_VENC_CreateChnEx(pVeChn, &stVencChnAttr);
    if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: AX_VENC_CreateChnEx failed, ret=0x%x\n", VeChn, s32Ret);
        goto END;
    }

    return AX_SUCCESS;

END:
    return s32Ret;
}


AX_VOID *COMMON_VENC_SendFrameProc(AX_VOID *arg)
{
    AX_BOOL bLoopEncode;
    AX_U32 encFrmNum;
    const AX_CHAR *fileInput;
    AX_S32 syncType = -1;
    AX_IMG_FORMAT_E eFmt;
    AX_U32 width;
    AX_U32 height;
    AX_U32 strideY, strideU, strideV;
    AX_VIDEO_FRAME_INFO_T stFrame;
    SAMPLE_VENC_SENDFRAME_PARA_T *pstArg;
    AX_S32 readSize;
    AX_S32 s32Ret;
    SAMPLE_VENC_CMD_PARA_T *pCml = NULL;


    pstArg = (SAMPLE_VENC_SENDFRAME_PARA_T *)arg;
    pCml = (SAMPLE_VENC_CMD_PARA_T *)pstArg->ptrPrivate;

    VENC_CHN VeChn = pstArg->VeChn;
    bLoopEncode = pstArg->bLoopEncode;
    encFrmNum = pstArg->encFrmNum;

    if (pstArg->ut == UT_CASE_BLOCK_NOBLOCK_TIMEOUT) {
        syncType = pstArg->syncType;
        SAMPLE_LOG("chn-%d: UT_CASE_BLOCK_NOBLOCK_TIMEOUT syncSend = %d\n", VeChn, syncType);
    }

    eFmt = pstArg->eFmt;
    width = pstArg->width;
    height = pstArg->height;
    strideY = pstArg->strideY;
    strideU = pstArg->strideU;
    strideV = pstArg->strideV;
    fileInput = pstArg->fileInput;
    AX_S32 frameSize = pstArg->frameSize;
    AX_S32 blkSize = pstArg->blkSize;
    AX_S32 poolId = pstArg->poolId;
    FILE *fFileIn = NULL;
    AX_BLK blkId = AX_INVALID_BLOCKID;

    memset(&stFrame, 0, sizeof(stFrame));
    if (fileInput) {
        fFileIn = fopen(fileInput, "rb");
        if (fFileIn == NULL) {
            SAMPLE_LOG_ERR("chn-%d: Open input file error!\n", VeChn);
            return NULL;
        }
    }

    while (pstArg->bSendFrmStart) {
        /* get block from user pool */
        blkId = AX_POOL_GetBlock(poolId, blkSize, NULL);
        if (AX_INVALID_BLOCKID == blkId) {
            usleep(5000);
            continue;
        }

        stFrame.stVFrame.u32FrameSize = frameSize;
        stFrame.stVFrame.u64PhyAddr[0] = AX_POOL_Handle2PhysAddr(blkId);
        stFrame.stVFrame.u64VirAddr[0] = (AX_ULONG)AX_POOL_GetBlockVirAddr(blkId);
        stFrame.stVFrame.u32BlkId[0] = blkId;
        stFrame.stVFrame.u32BlkId[1] = 0;
        stFrame.stVFrame.u32BlkId[2] = 0;

        if (pstArg->u32PrivateData > 0)
           stFrame.stVFrame.u64PrivateData = (AX_U64)pstArg->u32PrivateData;

        if (fFileIn) {
            if (pstArg->stFbcInfo.fbcType) {
                readSize = COMMON_VENC_ReadFbcFile(fFileIn, &stFrame.stVFrame, pstArg);
            } else {
                /* read frame data from yuv file */
                readSize = COMMON_VENC_ReadFile(fFileIn, width, strideY, height, eFmt, (void *)(AX_ULONG)stFrame.stVFrame.u64VirAddr[0]);
            }
            if (!bLoopEncode && (readSize <= 0))
                SAMPLE_LOG_WARN("chn-%d: Warning: read frame size : %d less than %d\n", VeChn, readSize, frameSize);

            if (feof(fFileIn) && readSize <= 0) {
                if (bLoopEncode) {
                    fseek(fFileIn, 0, SEEK_SET);
                    if (pstArg->stFbcInfo.fbcType) {
                        readSize = COMMON_VENC_ReadFbcFile(fFileIn, &stFrame.stVFrame, pstArg);
                    } else {
                        COMMON_VENC_ReadFile(fFileIn, pstArg->width, pstArg->strideY, pstArg->height, eFmt,
                                            (void *)(AX_ULONG)stFrame.stVFrame.u64VirAddr[0]);
                    }
                } else {
                    SAMPLE_LOG_WARN("chn-%d: End of input file!\n", VeChn);
                    /* no more frames, stop encoder */
                    goto EXIT;
                }
            }
        } else {
            SAMPLE_Fill_Color(eFmt, pstArg->width, pstArg->height, pstArg->strideY, (AX_U8 *)((AX_ULONG)stFrame.stVFrame.u64VirAddr[0]));
        }

        stFrame.stVFrame.u64PTS = USER_SET_PTS_VALUE;
        stFrame.stVFrame.u64SeqNum = pstArg->totalSendFrame + 1;
        stFrame.stVFrame.enImgFormat = eFmt;
        stFrame.stVFrame.u32Width = width;
        stFrame.stVFrame.u32Height = height;
        stFrame.stVFrame.u32PicStride[0] = strideY;
        stFrame.stVFrame.u32PicStride[1] = strideU;
        stFrame.stVFrame.u32PicStride[2] = strideV;

        if (pstArg->bFrmCrop) {
            stFrame.stVFrame.s16CropX = pstArg->frmCropX;
            stFrame.stVFrame.s16CropY = pstArg->frmCropY;
            stFrame.stVFrame.s16CropWidth = pstArg->frmCropW;
            stFrame.stVFrame.s16CropHeight = pstArg->frmCropH;
        }


        s32Ret = AX_VENC_SendFrame(VeChn, &stFrame, syncType);
        if (AX_SUCCESS != s32Ret) {

            if (AX_ERR_VENC_FLOW_END == s32Ret) {
                SAMPLE_LOG_WARN("chn-%d: AX_VENC_SendFrame AX_ERR_VENC_FLOW_END, ret=%x\n", VeChn, s32Ret);
                goto EXIT;
            } else if (AX_ERR_VENC_TIMEOUT == s32Ret) {
                SAMPLE_LOG_WARN("chn-%d: AX_VENC_SendFrame AX_ERR_VENC_TIMEOUT, ret=%x\n", VeChn, s32Ret);
            } else {

                SAMPLE_LOG_ERR("chn-%d: AX_VENC_SendFrame failed, ret=%x\n", VeChn, s32Ret);
            }
        }

        pstArg->totalSendFrame++;
        if (pstArg->totalSendFrame == encFrmNum) {
            SAMPLE_LOG("chn-%d: Want to encode %llu frames, exit!\n", VeChn, pstArg->totalSendFrame);
            goto EXIT;
        }

        if (AX_INVALID_BLOCKID != blkId)
            AX_POOL_ReleaseBlock(blkId);
    }

EXIT:

    if (NULL != fFileIn) {
        fclose(fFileIn);
        fFileIn = NULL;
    }

    if (AX_INVALID_BLOCKID != blkId)
        AX_POOL_ReleaseBlock(blkId);

    SAMPLE_LOG("chn-%d - Total input %llu frames, Encoder exit!\n", VeChn, pstArg->totalSendFrame);

    COMMON_VENC_AdjustLoopExit(&pCml->vencLoopExit, VeChn);

    return NULL;
}

AX_S32 COMMON_VENC_StartSendFrame(SAMPLE_VENC_SENDFRAME_PARA_T *pstArg)
{
    AX_S32 s32Ret;

    s32Ret = pthread_create(&pstArg->sendFrmPid, 0, COMMON_VENC_SendFrameProc, (AX_VOID *)pstArg);

    return s32Ret;
}

AX_S32 COMMON_VENC_StopSendFrame(SAMPLE_VENC_SENDFRAME_PARA_T *pstArg)
{
    if (pstArg->bSendFrmStart) {
        pstArg->bSendFrmStart = AX_FALSE;
        pthread_join(pstArg->sendFrmPid, 0);
    }

    return AX_SUCCESS;
}

AX_S32 COMMON_VENC_StartGetStream(SAMPLE_VENC_GETSTREAM_PARA_T *pstArg)
{
    AX_S32 s32Ret;

    s32Ret = pthread_create(&pstArg->getStrmPid, 0, COMMON_VENC_GetStreamProc, (AX_VOID *)pstArg);

    return s32Ret;
}

AX_VOID *COMMON_VENC_GetStreamProc(AX_VOID *arg)
{
    AX_S32 s32Ret = -1;
    AX_VENC_STREAM_T stStream;
    FILE *pStrm = NULL;
    SAMPLE_VENC_GETSTREAM_PARA_T *pstArg = (SAMPLE_VENC_GETSTREAM_PARA_T *)arg;
    VENC_CHN VeChn = pstArg->VeChn;
    AX_S32 testId = pstArg->testId;
    AX_CHAR esName[50];
    AX_PAYLOAD_TYPE_E enType = pstArg->enType;
    AX_S32 syncType = 500;
    AX_S32 CacheType = 0;
    AX_U64 PhyAddr = 0;

    if (testId == UT_CASE_BLOCK_NOBLOCK_TIMEOUT) {
        syncType = pstArg->syncType;
        SAMPLE_LOG("chn-%d: UT_CASE_BLOCK_NOBLOCK_TIMEOUT syncGet = %d\n", VeChn, syncType);
    }

    memset(&stStream, 0, sizeof(stStream));
    memset(esName, 0, 50);

    if (pstArg->bSaveStrm) {
        if (NULL == pstArg->output) {
            if (PT_H264 == enType)
                sprintf(esName, "es_chn%d_ut%d_%s.264", VeChn, testId, pstArg->strmSuffix);
            else if (PT_H265 == enType)
                sprintf(esName, "es_chn%d_ut%d_%s.265", VeChn, testId, pstArg->strmSuffix);
            else if (PT_MJPEG == enType)
                sprintf(esName, "es_chn%d_ut%d_%s.mjpg", VeChn, testId, pstArg->strmSuffix);
            else if (PT_JPEG == enType)
                sprintf(esName, "es_chn%d_ut%d.jpg", VeChn, testId);

            pStrm = fopen(esName, "wb");
        } else {
            pStrm = fopen(pstArg->output, "wb");
        }

        if (NULL == pStrm) {
            SAMPLE_LOG_ERR("chn-%d: Open output file error!\n", VeChn);
            return NULL;
        }
    }

    while (pstArg->bGetStrmStart) {
        if (pstArg->bQueryStatus)
            COMMON_VENC_QueryStatus_Debug(VeChn);
        s32Ret = AX_VENC_GetStream(VeChn, &stStream, syncType);
        if (AX_SUCCESS == s32Ret) {
            if (!pstArg->bSourcePool) {
                /* ringbuf mode, stream virtaddr is cache type by default */
                s32Ret = AX_SYS_MemGetBlockInfoByVirt(stStream.stPack.pu8Addr, &PhyAddr, &CacheType);
                if (CacheType != AX_MEM_CACHED) {
                    SAMPLE_LOG_ERR("chn-%d: unexpected result,we expect to get cache type but it didn't,CacheType=%d.\n", VeChn, CacheType);
                }
            }

            s32Ret = COMMON_VENC_WriteStream(pstArg, AX_TRUE, pstArg->totalGetStream, pStrm, &stStream);
            if (AX_SUCCESS != s32Ret)
                SAMPLE_LOG_ERR("COMMON_VENC_WriteStream err.\n");

            if (pstArg->bGetStrmBufInfo)
                COMMON_VENC_GetStreamBufInfo_Debug(VeChn);
            pstArg->totalGetStream++;

            SAMPLE_LOG("chn-%d: get stream success, addr=%p, len=%u, codeType=%d. seqNum %lld pts %lld u32TemporalID %d\n", VeChn,
                       stStream.stPack.pu8Addr, stStream.stPack.u32Len, stStream.stPack.enCodingType,
                       stStream.stPack.u64SeqNum, stStream.stPack.u64PTS, stStream.stPack.u32TemporalID);

            s32Ret = AX_VENC_ReleaseStream(VeChn, &stStream);
            if (AX_SUCCESS != s32Ret) {
                SAMPLE_LOG_ERR("chn-%d: AX_VENC_ReleaseStream failed!\n", VeChn);
                goto EXIT;
            }

            /*  check pts & seqNum */
            if (pstArg->srcFrameRate >= pstArg->dstFrameRate) {
                if (stStream.stPack.u64PTS != USER_SET_PTS_VALUE) {
                   SAMPLE_LOG_ERR("chn-%d: pts(%lld) check failed!\n", VeChn, stStream.stPack.u64PTS);
                   //s32Ret = -1;
                   //goto EXIT;
                }
            }
            if (pstArg->bSleep) {
                if (pstArg->totalGetStream % (10 * (VeChn + 1)) == 0) {
                    SAMPLE_LOG("****test time:%lld AX_SYS_Sleep begin****\n", sleep_test_time);
                    AX_SYS_Sleep();
                    SAMPLE_LOG("****test time:%lld AX_SYS_Sleep end****\n", sleep_test_time);
                    sleep_test_time++;
                }
            }
        } else if (AX_ERR_VENC_QUEUE_EMPTY == s32Ret || AX_ERR_VENC_NOT_PERMIT == s32Ret
          || AX_ERR_VENC_UNEXIST == s32Ret || AX_ERR_VENC_TIMEOUT == s32Ret
          || AX_ERR_VENC_SIGNAL_INTERRUPTED == s32Ret) {
            SAMPLE_LOG_DEBUG("chn-%d: AX_VENC_GetStream failed(0x%x), retry\n", VeChn, s32Ret);
            usleep(5 * 1000);
            continue;
        } else if (AX_ERR_VENC_FLOW_END == s32Ret) {
            SAMPLE_LOG_WARN("chn-%d: AX_VENC_GetStream got flow end, exit\n", VeChn);
            goto EXIT;
        }
    }

EXIT:
    if (pStrm != NULL) {
        fclose(pStrm);
        pStrm = NULL;
    }

    if (pstArg->totalGetStream > 0)
        SAMPLE_LOG("chn%d - Total get %llu encoded frames. getStream Exit!\n", VeChn, pstArg->totalGetStream);
    else
        SAMPLE_LOG_ERR("chn%d - No encoded frames. getStream Exit!\n", VeChn);

    return (void *)(intptr_t)s32Ret;
}

AX_S32 COMMON_VENC_StopGetStream(SAMPLE_VENC_GETSTREAM_PARA_T *pstArg)
{
    if (pstArg->bGetStrmStart) {
        pstArg->bGetStrmStart = AX_FALSE;
        pthread_join(pstArg->getStrmPid, 0);
    }

    return AX_SUCCESS;
}

AX_S32 COMMON_VENC_ReadFile(FILE *pFileIn, AX_S32 widthSrc, AX_S32 strideSrc, AX_S32 heightSrc, AX_IMG_FORMAT_E eFmt,
                            AX_VOID *pVaddr)
{
    AX_U32 i, rows, realRead, readSize;

    if (!pFileIn)
        return -1;
    if (!pVaddr)
        return -1;

    readSize = 0;

    switch (eFmt) {
    case AX_FORMAT_YUV420_PLANAR:
        rows = heightSrc;
        for (i = 0; i < rows; i++) {
            realRead = fread(pVaddr, 1, strideSrc, pFileIn);
            if (realRead < strideSrc)
                break;
            readSize += realRead;
            pVaddr += strideSrc;
        }
        rows = heightSrc;
        for (i = 0; i < rows; i++) {
            realRead = fread(pVaddr, 1, strideSrc >> 1, pFileIn);
            if (realRead < (strideSrc >> 1))
                break;
            readSize += realRead;
            pVaddr += (strideSrc >> 1);
        }
        break;
    case AX_FORMAT_YUV420_SEMIPLANAR:
    case AX_FORMAT_YUV420_SEMIPLANAR_VU:
        rows = heightSrc * 3 / 2;
        for (i = 0; i < rows; i++) {
            realRead = fread(pVaddr, 1, strideSrc, pFileIn);
            if (realRead < strideSrc)
                break;
            readSize += realRead;
            pVaddr += strideSrc;
        }
        break;
    case AX_FORMAT_YUV422_INTERLEAVED_YUYV:
    case AX_FORMAT_YUV422_INTERLEAVED_UYVY:
        rows = heightSrc;
        for (i = 0; i < rows; i++) {
            realRead = fread(pVaddr, 1, strideSrc, pFileIn);
            if (realRead < strideSrc)
                break;
            readSize += realRead;
            pVaddr += strideSrc;
        }
        break;
    case AX_FORMAT_YUV420_PLANAR_10BIT_I010:
        rows = heightSrc;
        for (i = 0; i < rows; i++) {
            realRead = fread(pVaddr, 1, strideSrc, pFileIn);
            if (realRead < strideSrc)
                break;
            readSize += realRead;
            pVaddr += strideSrc;
        }
        rows = heightSrc;
        for (i = 0; i < rows; i++) {
            realRead = fread(pVaddr, 1, strideSrc >> 1, pFileIn);
            if (realRead < (strideSrc >> 1))
                break;
            readSize += realRead;
            pVaddr += (strideSrc >> 1);
        }
        break;
    case AX_FORMAT_YUV420_SEMIPLANAR_10BIT_P010:
        rows = heightSrc * 3 / 2;
        for (i = 0; i < rows; i++) {
            realRead = fread(pVaddr, 1, strideSrc, pFileIn);
            if (realRead < strideSrc)
                break;
            readSize += realRead;
            pVaddr += strideSrc;
        }
        break;
    case AX_FORMAT_YUV400:
        rows = heightSrc;
        for (i = 0; i < rows; i++) {
            realRead = fread(pVaddr, 1, strideSrc, pFileIn);
            if (realRead < strideSrc)
                break;
            readSize += realRead;
            pVaddr += strideSrc;
        }
        break;
    default:
        SAMPLE_LOG_WARN("Invalid format, eFmt = %d\n", eFmt);
    }

    return readSize;
}

AX_S32 COMMON_VENC_SaveJpegFile(VENC_CHN VeChn, AX_S32 testId, AX_U64 totalStream, AX_U8 *pu8Addr, AX_S32 u32Len,
                                AX_BOOL bSaveFile)
{
    if (!bSaveFile)
        return 0;

    AX_CHAR esName[MAX_DIE_FILE_SIZE];
    AX_CHAR dirName[MAX_DIE_FILE_SIZE];
    AX_CHAR fileName[2 * MAX_DIE_FILE_SIZE];
    FILE *pStrm = NULL;

    if (NULL == pu8Addr) {
        SAMPLE_LOG_ERR("chn-%d: null pointer!\n", VeChn);
        return -1;
    }

    memset(esName, 0, MAX_DIE_FILE_SIZE);
    memset(dirName, 0, MAX_DIE_FILE_SIZE);
    memset(fileName, 0, 2 * MAX_DIE_FILE_SIZE);


    sprintf(dirName, "./ut_jpeg/");
    sprintf(esName, "es_chn%d_ut%d_cnt%lld.jpg", VeChn, testId, totalStream);
    sprintf(fileName, "%s%s", dirName, esName);

    if (access(dirName, 0) != 0) {
        if (mkdir(dirName, 0777)) {
            SAMPLE_LOG_ERR("mkdir %s dirName failed!\n", dirName);
            return -1;
        }
    }

    pStrm = fopen(fileName, "wb");
    if (NULL == pStrm) {
        SAMPLE_LOG_ERR("chn-%d: Open output file error!\n", VeChn);
        return -1;
    }

    fwrite(pu8Addr, 1, u32Len, pStrm);
    fflush(pStrm);

    if (pStrm != NULL) {
        fclose(pStrm);
        pStrm = NULL;
    }

    return AX_SUCCESS;
}

AX_S32 COMMON_VENC_WriteStream(SAMPLE_VENC_GETSTREAM_PARA_T *pstArg, AX_BOOL bCommon, AX_U64 totalStream, FILE *pFile,
                               AX_VENC_STREAM_T *pstStream)
{
    AX_PAYLOAD_TYPE_E enType = PT_BUTT;
    VENC_CHN VeChn = 0;
    AX_S32 testId = 0;
    AX_S32 s32Ret = -1;
    AX_BOOL bSaveStrm;

    if ((NULL == pstArg) || (NULL == pstStream)) {
        SAMPLE_LOG_ERR("chn-%d: null pointer!\n", VeChn);
        return -1;
    }

    bSaveStrm = pstArg->bSaveStrm;
    if (!bSaveStrm)
        return 0;

    enType = pstArg->enType;
    VeChn = pstArg->VeChn;
    testId = pstArg->testId;

    if (bSaveStrm) {
        if (bCommon && pFile) {
            if (pstArg->gopMode != AX_VENC_GOPMODE_SVC_T) {
                fwrite(pstStream->stPack.pu8Addr, 1, pstStream->stPack.u32Len, pFile);
            } else {
                if (((0 == pstArg->temporalID) && (0 == pstStream->stPack.u32TemporalID)) ||
                    ((1 == pstArg->temporalID) &&
                    ((0 == pstStream->stPack.u32TemporalID) || (1 == pstStream->stPack.u32TemporalID))) ||
                    ((2 == pstArg->temporalID) &&
                    ((0 == pstStream->stPack.u32TemporalID) || (1 == pstStream->stPack.u32TemporalID) ||
                    (2 == pstStream->stPack.u32TemporalID))))
                    fwrite(pstStream->stPack.pu8Addr, 1, pstStream->stPack.u32Len, pFile);
            }
            fflush(pFile);
        } else {
            if (PT_JPEG == enType) {
                s32Ret = COMMON_VENC_SaveJpegFile(VeChn, testId, totalStream, pstStream->stPack.pu8Addr,
                                                  pstStream->stPack.u32Len, bSaveStrm);
                if (AX_SUCCESS != s32Ret) {
                    SAMPLE_LOG_ERR("COMMON_VENC_SaveJpegFile err.\n");
                    return -1;
                }
            } else if (pFile) {
                fwrite(pstStream->stPack.pu8Addr, 1, pstStream->stPack.u32Len, pFile);
                fflush(pFile);
            }
        }
    }

    return 0;
}

AX_S32 COMMON_VENC_ReadRoimap(AX_CHAR *roimapFile, AX_VENC_ROI_ATTR_T *pstRoiAttr)
{
    FILE *fpROI;
    AX_CHAR buf[50];
    AX_U32 roiRectNum = 0;
    AX_U32 bEnable = 0;
    AX_U32 bAbsQp = 0;

    if (NULL == roimapFile || NULL == pstRoiAttr) {
        SAMPLE_LOG_ERR("NULL pointer roimapFile %p pstRoiAttr %p\n", roimapFile, pstRoiAttr);
        return -1;
    }

    fpROI = fopen(roimapFile, "r");
    if (fpROI != NULL) {
        while ((fgets(buf, 50, fpROI) != NULL) && roiRectNum < AX_MAX_VENC_ROI_NUM) {
            if (buf[0] == 'r') {
                sscanf(buf, "roi=(%d,%d,%d,%d,%d,%d,%d,%d)", &pstRoiAttr[roiRectNum].u32Index, &bEnable, &bAbsQp,
                    &pstRoiAttr[roiRectNum].s32RoiQp, &pstRoiAttr[roiRectNum].stRoiArea.u32X,
                    &pstRoiAttr[roiRectNum].stRoiArea.u32Y, &pstRoiAttr[roiRectNum].stRoiArea.u32Width,
                    &pstRoiAttr[roiRectNum].stRoiArea.u32Height);
                pstRoiAttr[roiRectNum].bEnable = bEnable;
                pstRoiAttr[roiRectNum].bAbsQp = bAbsQp;
                roiRectNum++;
            }
        }
        fclose(fpROI);
    }

    return AX_SUCCESS;
}

AX_S32 COMMON_VENC_SetAllFunc(VENC_CHN VeChn, AX_PAYLOAD_TYPE_E enType, SAMPLE_VENC_CMD_PARA_T *pCml)
{
    AX_S32 s32Ret;
    AX_S32 i;
    AX_VENC_INTRA_REFRESH_T stIntraRefresh;
    AX_VENC_DBLK_ATTR_T stDblkAttr;
    AX_VENC_INTRA_AREA_T stIntraArea;
    AX_VENC_CIR_PARAM_T stCirParam;
    AX_VENC_SAO_PARAM_T stSaoParam;
    AX_VENC_DEBREATH_EFFECT_T stDeBreathEffect;
    AX_VENC_DEBLURRING_EFFECT_T stDeBlurringEffect;
    AX_VENC_FG_PROTECT_T stFgProtect;
    AX_VENC_RDO_ATTR_T stRdoAttr;
    AX_VENC_LOCAL_PARAM_T stLocalParam;
    AX_VENC_SKIN_DETECT_ATTR_T stSkinDetectAttr;
    AX_VENC_CHROMA_PROTECT_ATTR_T stChrProtAttr;
    AX_VENC_SUBJ_QUAL_REC_ATTR_T stQualRecAttr;
    AX_VENC_PM_CTRL_ATTR_T stPmCtrlAttr;
    AX_VENC_SCENE_DETECT_ATTR_T stSceneDetectAttr;
    AX_VENC_SUBJ_SPLIT_ATTR_T stSubjSplitAttr;
    AX_VENC_INTER_STAT_ATTR_T stInterStatAttr;
    AX_VENC_HVSGAIN_PARAM_T stHvsGainParam;
    AX_U32 u32LpLevel;
    AX_VENC_ROI_ATTR_T stRoiAttr[AX_MAX_VENC_ROI_NUM];
    AX_VENC_MODEL_WEIGHT_ATTR_T stModelWeightAttr;
    AX_VENC_INTRA_PENALTY_ATTR_T stPenaltyAttr;
    // AX_VENC_ADVANCED_PARAM_T stAdvancedParam;
    AX_BOOL bRoiTotalEn = AX_FALSE;
    AX_VENC_YUV_RANGE_E enYuvRange;
    AX_VENC_VUI_PARAM_T stVuiParam;

    if (PT_JPEG == enType || PT_MJPEG == enType) {
        return 0;
    }

    s32Ret = AX_VENC_GetDeBreathEffect(VeChn, &stDeBreathEffect);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetDeBreathEffect error!\n", VeChn);
      return -1;
    }

    s32Ret = AX_VENC_GetIntraArea(VeChn, &stIntraArea);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetIntraArea error!\n", VeChn);
      return -1;
    }

    for (i = 0; i < AX_MAX_VENC_ROI_NUM; i++) {
      s32Ret = AX_VENC_GetRoiAttr(VeChn, i, &stRoiAttr[i]);
      if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("VeChn %d: AX_VENC_GetRoiAttr %d failed, ret=%x\n",
                       VeChn, i, s32Ret);
        return -1;
      }
    }

    s32Ret = AX_VENC_GetIntraRefresh(VeChn, &stIntraRefresh);
    if (AX_SUCCESS != s32Ret) {
      SAMPLE_LOG_ERR("chn-%d: AX_VENC_GetIntraRefresh failed! ret=0x%x\n", VeChn, s32Ret);
      return -1;
    }

    s32Ret = AX_VENC_GetDblkAttr(VeChn, &stDblkAttr);
    if (AX_SUCCESS != s32Ret) {
      SAMPLE_LOG_ERR("chn-%d: AX_VENC_GetDblkAttr failed! ret=0x%x\n", VeChn, s32Ret);
      return -1;
    }

    s32Ret = AX_VENC_GetModelWeightAttr(VeChn, &stModelWeightAttr);
    if (AX_SUCCESS != s32Ret) {
      SAMPLE_LOG_ERR("chn-%d: AX_VENC_GetModelWeightAttr failed! ret=0x%x\n",
                     VeChn, s32Ret);
      return -1;
    }

    s32Ret = AX_VENC_GetIntraPenaltyAttr(VeChn, &stPenaltyAttr);
    if (AX_SUCCESS != s32Ret) {
      SAMPLE_LOG_ERR("chn-%d: AX_VENC_GetIntraPenaltyAttr failed! ret=0x%x\n",
                     VeChn, s32Ret);
      return -1;
    }

    if (PT_H265 == enType) {
      s32Ret = AX_VENC_GetH265Sao(VeChn, &stSaoParam);
      if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: AX_VENC_GetH265Sao failed! ret=0x%x\n", VeChn, s32Ret);
        return -1;
      }
    }

    s32Ret = AX_VENC_GetDeBlurringEffect(VeChn, &stDeBlurringEffect);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetDeBlurringEffect error!\n", VeChn);
      return -1;
    }

    s32Ret = AX_VENC_GetFgProtectAttr(VeChn, &stFgProtect);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetFgProtectAttr error!\n", VeChn);
      return -1;
    }

    s32Ret = AX_VENC_GetVuiParam(VeChn, &stVuiParam);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetVuiParam error!\n", VeChn);
      return -1;
    }

#if 0
    s32Ret = AX_VENC_GetAdvancedParam(VeChn, &stAdvancedParam);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetAdvancedParam error!\n", VeChn);
      return -1;
    }

    s32Ret = AX_VENC_SetVuiParam(VeChn, &stVuiParam);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetVuiParam error!\n", VeChn);
      return -1;
    }
#endif

    if(pCml->roiEnable) {
        s32Ret = COMMON_VENC_ReadRoimap(pCml->vencRoiMap, &stRoiAttr[0]);
        if (AX_SUCCESS == s32Ret) {
            for (i = 0; i < AX_MAX_VENC_ROI_NUM; i++) {
                if (AX_TRUE == stRoiAttr[i].bEnable) {
                    bRoiTotalEn = AX_TRUE;
                }

                SAMPLE_LOG_DEBUG("VeChn %d: u32Index %d bEnable %d bAbsQp %d s32RoiQp %d Area %d %d %d %d\n",
                                VeChn, stRoiAttr[i].u32Index, stRoiAttr[i].bEnable, stRoiAttr[i].bAbsQp,
                                stRoiAttr[i].s32RoiQp, stRoiAttr[i].stRoiArea.u32X, stRoiAttr[i].stRoiArea.u32Y,
                                stRoiAttr[i].stRoiArea.u32Width, stRoiAttr[i].stRoiArea.u32Height);

                s32Ret = AX_VENC_SetRoiAttr(VeChn, &stRoiAttr[i]);
                if (AX_SUCCESS != s32Ret)
                {
                    SAMPLE_LOG_ERR("VeChn %d: AX_VENC_SetRoiAttr %d failed, ret=%x\n", VeChn, i, s32Ret);
                    return -1;
                }
            }
        }
    }
    
    if (pCml->bDeBreathEn > 0) {
      stDeBreathEffect.bDeBreathEn = AX_TRUE;
    } else if (0 == pCml->bDeBreathEn) {
      stDeBreathEffect.bDeBreathEn = AX_FALSE;
    }

    stDeBreathEffect.bLtrDeBreathEn = (pCml->bLtrDeBreathEn >= 0) ? pCml->bLtrDeBreathEn : stDeBreathEffect.bLtrDeBreathEn;
    stDeBreathEffect.u32DeBreathLevel = (pCml->s32DeBreathLevel >= 0) ? pCml->s32DeBreathLevel : stDeBreathEffect.u32DeBreathLevel;

    if(AX_TRUE == pCml->bIrEn) {
        stIntraArea.bEnableIntraArea = AX_TRUE;
        stIntraArea.u32X = pCml->u32IrStartX;
        stIntraArea.u32Y = pCml->u32IrStartY;
        stIntraArea.u32Width = pCml->u32IrWidth;
        stIntraArea.u32Height = pCml->u32IrHeight;
    } else {
        stIntraArea.bEnableIntraArea = AX_FALSE;
        stIntraArea.u32X = 0;
        stIntraArea.u32Y = 0;
        stIntraArea.u32Width = 0;
        stIntraArea.u32Height = 0;
    }

    if (AX_TRUE == stDeBreathEffect.bDeBreathEn) {
        if (AX_TRUE == stIntraArea.bEnableIntraArea) {
            if (pCml->bDeBreathEn < 0) {
                SAMPLE_LOG_ERR("VeChn:%d DeBreathEn is default enable, please close first and then enable Ir!\n");
            } else {
                SAMPLE_LOG_ERR("VeChn:%d IrEn(%d) and DeBreathEn(%d) cannot be enabled at the same time!\n",
                VeChn, stIntraArea.bEnableIntraArea, stDeBreathEffect.bDeBreathEn);
            }
            return -1;
        }
    }

    if (pCml->refreshNum > 0) {
        stIntraRefresh.bRefresh = AX_TRUE;
        stIntraRefresh.u32RefreshNum = pCml->refreshNum;
    } else {
        stIntraRefresh.bRefresh = AX_FALSE;
        stIntraRefresh.u32RefreshNum = 0;
    }

    if (PT_H265 == enType) {
      if (0 == pCml->bDisableDeblockEn) {
        stDblkAttr.stH265Dblk.u32SliceDBlockFiltDisabledFlg = 0;
        if (AX_FALSE == pCml->bDeblockUseDefault) {
          stDblkAttr.stH265Dblk.s32SliceBetaOffsetDiv2 = pCml->s32DeblockBetaDiv2;
          stDblkAttr.stH265Dblk.s32SliceTcOffsetDiv2 = pCml->s32DeblockTcDiv2;
        }
      } else if (1 == pCml->bDisableDeblockEn) {
        stDblkAttr.stH265Dblk.u32SliceDBlockFiltDisabledFlg = 1;
        stDblkAttr.stH265Dblk.s32SliceBetaOffsetDiv2 = 0;
        stDblkAttr.stH265Dblk.s32SliceTcOffsetDiv2 = 0;
      }

    } else if (PT_H264 == enType) {
        if(0 == pCml->bDisableDeblockEn) {
            stDblkAttr.stH264Dblk.u32DisableDBlockFiltIdc = 0;
            if(AX_FALSE == pCml->bDeblockUseDefault) {
                stDblkAttr.stH264Dblk.s32SliceAlphaC0OffsetDiv2 = pCml->s32DeblockAlphaC0Div2;
                stDblkAttr.stH264Dblk.s32SliceBetaOffsetDiv2 = pCml->s32DeblockBetaDiv2;
            }
        } else if(1 == pCml->bDisableDeblockEn) {
            stDblkAttr.stH264Dblk.u32DisableDBlockFiltIdc = 1;
            stDblkAttr.stH264Dblk.s32SliceAlphaC0OffsetDiv2 = 0;
            stDblkAttr.stH264Dblk.s32SliceBetaOffsetDiv2 = 0;
        } else if(2 == pCml->bDisableDeblockEn) {
            stDblkAttr.stH264Dblk.u32DisableDBlockFiltIdc = 2;
            if(AX_FALSE == pCml->bDeblockUseDefault)
            {
                stDblkAttr.stH264Dblk.s32SliceAlphaC0OffsetDiv2 = pCml->s32DeblockAlphaC0Div2;
                stDblkAttr.stH264Dblk.s32SliceBetaOffsetDiv2 = pCml->s32DeblockBetaDiv2;
            }
        }
    }

    if (pCml->u32CirInterval > 0) {
      stCirParam.u32CirStart = pCml->u32CirStart;
      stCirParam.u32CirInterval = pCml->u32CirInterval;
    } else {
      stCirParam.u32CirStart = 0;
      stCirParam.u32CirInterval = 0;
    }

    s32Ret = AX_VENC_SetDeBreathEffect(VeChn, &stDeBreathEffect);
    if (s32Ret) {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetDeBreathEffect error!\n", VeChn);
        return -1;
    }

    s32Ret = AX_VENC_SetIntraArea(VeChn, &stIntraArea);
    if (s32Ret) {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetIntraArea error!\n", VeChn);
        return -1;
    }

    if (AX_TRUE == pCml->bNonRoiLoRaEn) {
        if (AX_FALSE == bRoiTotalEn) {
            SAMPLE_LOG_WARN("VeChn:%d No Roi Area, But enable non-roi-area low frame rate function!\n", VeChn);
        }
        s32Ret = AX_VENC_EnableNRoiLowFrameRate(VeChn);
        if (s32Ret) {
            SAMPLE_LOG_ERR("VeChn:%d AX_VENC_EnableNRoiLowFrameRate error!\n", VeChn);
            return -1;
        }
    } else {
        s32Ret = AX_VENC_DisableNRoiLowFrameRate(VeChn);
        if (s32Ret) {
            SAMPLE_LOG_ERR("VeChn:%d AX_VENC_DisableNRoiLowFrameRate error!\n", VeChn);
            return -1;
        }
    }

    if (0 == pCml->s32YuvReMapMode) {
        enYuvRange = AX_VENC_YUV_PASS_THROUGH;
    } else if (1 == pCml->s32YuvReMapMode) {
        enYuvRange = AX_VENC_YUV_CLIP_RANGE;
    } else if (2 == pCml->s32YuvReMapMode) {
        enYuvRange = AX_VENC_YUV_EXPANSION_RANGE;
    } else {
        enYuvRange = AX_VENC_YUV_PASS_THROUGH;
    }

    s32Ret = AX_VENC_SetYuvRange(VeChn, enYuvRange);
    if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: AX_VENC_SetYuvRange failed! ret=0x%x\n", VeChn, s32Ret);
        return -1;
    }

    s32Ret = AX_VENC_SetIntraRefresh(VeChn, &stIntraRefresh);
    if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: AX_VENC_SetIntraRefresh failed! ret=0x%x\n", VeChn, s32Ret);
        return -1;
    }

    s32Ret = AX_VENC_SetDblkAttr(VeChn, &stDblkAttr);
    if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: AX_VENC_SetDblkAttr failed! ret=0x%x\n", VeChn, s32Ret);
        return -1;
    }

    s32Ret = AX_VENC_SetCirParam(VeChn, &stCirParam);
    if (AX_SUCCESS != s32Ret) {
        SAMPLE_LOG_ERR("chn-%d: AX_VENC_SetCirParam failed! ret=0x%x\n", VeChn, s32Ret);
        return -1;
    }

    if (PT_H265 == enType) {
        if(pCml->bSaoEn > 0) {
            stSaoParam.bEnableSao = AX_TRUE;
        } else if(0 == pCml->bSaoEn) {
            stSaoParam.bEnableSao = AX_FALSE;
        }

        s32Ret = AX_VENC_SetH265Sao(VeChn, &stSaoParam);
        if (AX_SUCCESS != s32Ret) {
            SAMPLE_LOG_ERR("chn-%d: AX_VENC_GetH265Sao failed! ret=0x%x\n", VeChn, s32Ret);
            return -1;
        }
    }

    if (pCml->bDeBluerEn > 0) {
        stDeBlurringEffect.bDeBlurEn = AX_TRUE;
    } else if(0 == pCml->bDeBluerEn) {
        stDeBlurringEffect.bDeBlurEn = AX_FALSE;
    }

    stDeBlurringEffect.u32DeBlurLevel = (pCml->s32DeblurLevel >= 0) ? pCml->s32DeblurLevel : stDeBlurringEffect.u32DeBlurLevel;

    s32Ret = AX_VENC_SetDeBlurringEffect(VeChn, &stDeBlurringEffect);
    if (s32Ret) {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetDeBlurringEffect error!\n", VeChn);
        return -1;
    }

    if (pCml->bFgPrtEn > 0) {
        stFgProtect.bFgProtectEn = AX_TRUE;
        stFgProtect.u32FgGain = (pCml->s32FgPrtGain >= 0) ? pCml->s32FgPrtGain : stFgProtect.u32FgGain;
        stFgProtect.u32FgOffset = (pCml->s32FgPrtOffset >= 0) ? pCml->s32FgPrtOffset : stFgProtect.u32FgOffset;
        stFgProtect.u32FgDirectThresh = (pCml->s32FgPrtThre >= 0) ? pCml->s32FgPrtThre : stFgProtect.u32FgDirectThresh;
        stFgProtect.u32CompForeMode = (pCml->s32FgPrtCmpFreMd >= 0) ? pCml->s32FgPrtCmpFreMd : stFgProtect.u32CompForeMode;
        for(i = 0; i < 16; i++) {
            stFgProtect.au32FgThdIFrame[i] = (pCml->s32FgPrtThdI[i] >= 0) ? pCml->s32FgPrtThdI[i] : stFgProtect.au32FgThdIFrame[i];
            stFgProtect.au32FgThdPFrame[i] = (pCml->s32FgPrtThdP[i] >= 0) ? pCml->s32FgPrtThdP[i] : stFgProtect.au32FgThdPFrame[i];
        }
    } else if (0 == pCml->bFgPrtEn) {
        stFgProtect.bFgProtectEn = AX_FALSE;
        stFgProtect.u32FgGain = 0;
        stFgProtect.u32FgOffset = 0;
        stFgProtect.u32FgDirectThresh = 0;
        stFgProtect.u32CompForeMode = 0;
        for(i = 0; i < 16; i++) {
            stFgProtect.au32FgThdIFrame[i] = 0;
            stFgProtect.au32FgThdPFrame[i] = 0;
        }
    }

    s32Ret = AX_VENC_SetFgProtectAttr(VeChn, &stFgProtect);
    if (s32Ret)
    {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetFgProtectAttr error!\n", VeChn);
        return -1;
    }


    s32Ret = AX_VENC_GetRdoAttr(VeChn, &stRdoAttr);
    if (s32Ret)
    {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetRdoAttr error!\n", VeChn);
        return -1;
    }

    stRdoAttr.u32IntraPu4Param = (pCml->s32RdoIraPu4Prm >= 0) ? pCml->s32RdoIraPu4Prm : stRdoAttr.u32IntraPu4Param;
    stRdoAttr.u32IntraPu8Param = (pCml->s32RdoIraPu8Prm >= 0) ? pCml->s32RdoIraPu8Prm : stRdoAttr.u32IntraPu8Param;
    stRdoAttr.u32IntraPu16Param = (pCml->s32RdoIraPu16Prm >= 0) ? pCml->s32RdoIraPu16Prm : stRdoAttr.u32IntraPu16Param;
    stRdoAttr.u32IntraCu8Penalty = (pCml->s32RdoIraCu8Pet >= 0) ? pCml->s32RdoIraCu8Pet : stRdoAttr.u32IntraCu8Penalty;
    stRdoAttr.u32IntraCu16Penalty = (pCml->s32RdoIraCu16Pet >= 0) ? pCml->s32RdoIraCu16Pet : stRdoAttr.u32IntraCu16Penalty;
    stRdoAttr.u32IntraCu32Penalty = (pCml->s32RdoIraCu32Pet >= 0) ? pCml->s32RdoIraCu32Pet : stRdoAttr.u32IntraCu32Penalty;
    stRdoAttr.u32InterCu8Penalty = (pCml->s32RdoIerCu8Pet >= 0) ? pCml->s32RdoIerCu8Pet : stRdoAttr.u32InterCu8Penalty;
    stRdoAttr.u32InterCu16Penalty = (pCml->s32RdoIerCu16Pet >= 0) ? pCml->s32RdoIerCu16Pet : stRdoAttr.u32InterCu16Penalty;
    stRdoAttr.u32InterCu32Penalty = (pCml->s32RdoIerCu32Pet >= 0) ? pCml->s32RdoIerCu32Pet : stRdoAttr.u32InterCu32Penalty;
    stRdoAttr.u32InterTuMaxDepth = (pCml->s32RdoIerTuMaxDep >= 0) ? pCml->s32RdoIerTuMaxDep : stRdoAttr.u32InterTuMaxDepth;
    stRdoAttr.u32InterTu4Penalty = (pCml->s32RdoIerTu4Pet >= 0) ? pCml->s32RdoIerTu4Pet : stRdoAttr.u32InterTu4Penalty;
    stRdoAttr.u32InterTu8Penalty = (pCml->s32RdoIerTu8Pet >= 0) ? pCml->s32RdoIerTu8Pet : stRdoAttr.u32InterTu8Penalty;
    stRdoAttr.u32InterTu16Penalty = (pCml->s32RdoIerTu16Pet >= 0) ? pCml->s32RdoIerTu16Pet : stRdoAttr.u32InterTu16Penalty;
    stRdoAttr.u32InterTu32Penalty = (pCml->s32RdoIerTu32Pet >= 0) ? pCml->s32RdoIerTu32Pet : stRdoAttr.u32InterTu32Penalty;
    stRdoAttr.u32CuSplitBlk8Weight = (pCml->s32RdoCuSplBlk8Wet >= 0) ? pCml->s32RdoCuSplBlk8Wet : stRdoAttr.u32CuSplitBlk8Weight;
    stRdoAttr.u32CuSplitBlk16Weight = (pCml->s32RdoCuSplBlk16Wet >= 0) ? pCml->s32RdoCuSplBlk16Wet : stRdoAttr.u32CuSplitBlk16Weight;
    stRdoAttr.u32CuSplitBlk32Weight = (pCml->s32RdoCuSplBlk32Wet >= 0) ? pCml->s32RdoCuSplBlk32Wet : stRdoAttr.u32CuSplitBlk32Weight;
    stRdoAttr.u32IntraPu4Weight = (pCml->s32RdoIraPu4Wet >= 0) ? pCml->s32RdoIraPu4Wet : stRdoAttr.u32IntraPu4Weight;
    stRdoAttr.u32IntraPu8Weight = (pCml->s32RdoIraPu8Wet >= 0) ? pCml->s32RdoIraPu8Wet : stRdoAttr.u32IntraPu8Weight;
    stRdoAttr.u32IntraPu16Weight = (pCml->s32RdoIraPu16Wet >= 0) ? pCml->s32RdoIraPu16Wet : stRdoAttr.u32IntraPu16Weight;
    stRdoAttr.u32IntraPu32Weight = (pCml->s32RdoIraPu32Wet >= 0) ? pCml->s32RdoIraPu32Wet : stRdoAttr.u32IntraPu32Weight;
    stRdoAttr.u32InterPu8Weight = (pCml->s32RdoIerPu8Wet >= 0) ? pCml->s32RdoIerPu8Wet : stRdoAttr.u32InterPu8Weight;
    stRdoAttr.u32InterPu16Weight = (pCml->s32RdoIerPu16Wet >= 0) ? pCml->s32RdoIerPu16Wet : stRdoAttr.u32InterPu16Weight;
    stRdoAttr.u32InterPu32Weight = (pCml->s32RdoIerPu32Wet >= 0) ? pCml->s32RdoIerPu32Wet : stRdoAttr.u32InterPu32Weight;
    stRdoAttr.u32IntraBitPenalty = (pCml->s32RdoIraBitPet >= 0) ? pCml->s32RdoIraBitPet : stRdoAttr.u32IntraBitPenalty;
    stRdoAttr.u32InterBitPenalty = (pCml->s32RdoIerBitPet >= 0) ? pCml->s32RdoIerBitPet : stRdoAttr.u32InterBitPenalty;
    stRdoAttr.u32SkipBitPenalty = (pCml->s32RdoSkpBitPet >= 0) ? pCml->s32RdoSkpBitPet : stRdoAttr.u32SkipBitPenalty;
    stRdoAttr.u32IntraWeight = (pCml->s32RdoIraWet >= 0) ? pCml->s32RdoIraWet : stRdoAttr.u32IntraWeight;
    stRdoAttr.u32InterWeight = (pCml->s32RdoIerWet >= 0) ? pCml->s32RdoIerWet : stRdoAttr.u32InterWeight;
    stRdoAttr.u32MeWeight = (pCml->s32RdoMeWet >= 0) ? pCml->s32RdoMeWet : stRdoAttr.u32MeWeight;
    stRdoAttr.u32RegionRefine0 = (pCml->s32RdoRgnRf0 >= 0) ? pCml->s32RdoRgnRf0 : stRdoAttr.u32RegionRefine0;
    stRdoAttr.u32RegionRefine1 = (pCml->s32RdoRgnRf1 >= 0) ? pCml->s32RdoRgnRf1 : stRdoAttr.u32RegionRefine1;

    s32Ret = AX_VENC_SetRdoAttr(VeChn, &stRdoAttr);
    if (s32Ret) {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetRdoAttr error!\n", VeChn);
        return -1;
    }

    s32Ret = AX_VENC_GetLocalMapParam(VeChn, &stLocalParam);
    if (s32Ret) {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetLocalMapParam error!\n", VeChn);
        return -1;
    }

    stLocalParam.u32IntraPu4Param = (pCml->s32RdoIraPu4PrmLc >= 0) ? pCml->s32RdoIraPu4PrmLc : stLocalParam.u32IntraPu4Param;
    stLocalParam.u32IntraPu8Param = (pCml->s32RdoIraPu8PrmLc >= 0) ? pCml->s32RdoIraPu8PrmLc : stLocalParam.u32IntraPu8Param;
    stLocalParam.u32IntraPu16Param = (pCml->s32RdoIraPu16PrmLc >= 0) ? pCml->s32RdoIraPu16PrmLc : stLocalParam.u32IntraPu16Param;
    stLocalParam.u32IntraCu8Penalty = (pCml->s32RdoIraCu8PetLc >= 0) ? pCml->s32RdoIraCu8PetLc : stLocalParam.u32IntraCu8Penalty;
    stLocalParam.u32IntraCu16Penalty = (pCml->s32RdoIraCu16PetLc >= 0) ? pCml->s32RdoIraCu16PetLc : stLocalParam.u32IntraCu16Penalty;
    stLocalParam.u32IntraCu32Penalty = (pCml->s32RdoIraCu32PetLc >= 0) ? pCml->s32RdoIraCu32PetLc : stLocalParam.u32IntraCu32Penalty;
    stLocalParam.u32InterCu8Penalty = (pCml->s32RdoIerCu8PetLc >= 0) ? pCml->s32RdoIerCu8PetLc : stLocalParam.u32InterCu8Penalty;
    stLocalParam.u32InterCu16Penalty = (pCml->s32RdoIerCu16PetLc >= 0) ? pCml->s32RdoIerCu16PetLc : stLocalParam.u32InterCu16Penalty;
    stLocalParam.u32InterCu32Penalty = (pCml->s32RdoIerCu32PetLc >= 0) ? pCml->s32RdoIerCu32PetLc : stLocalParam.u32InterCu32Penalty;
    stLocalParam.u32InterTu4Penalty = (pCml->s32RdoIerTu4PetLc >= 0) ? pCml->s32RdoIerTu4PetLc : stLocalParam.u32InterTu4Penalty;
    stLocalParam.u32InterTu8Penalty = (pCml->s32RdoIerTu8PetLc >= 0) ? pCml->s32RdoIerTu8PetLc : stLocalParam.u32InterTu8Penalty;
    stLocalParam.u32InterTu16Penalty = (pCml->s32RdoIerTu16PetLc >= 0) ? pCml->s32RdoIerTu16PetLc : stLocalParam.u32InterTu16Penalty;
    stLocalParam.u32InterTu32Penalty = (pCml->s32RdoIerTu32PetLc >= 0) ? pCml->s32RdoIerTu32PetLc : stLocalParam.u32InterTu32Penalty;
    stLocalParam.u32IntraPu4Weight = (pCml->s32RdoIraPu4WetLc >= 0) ? pCml->s32RdoIraPu4WetLc : stLocalParam.u32IntraPu4Weight;
    stLocalParam.u32IntraPu8Weight = (pCml->s32RdoIraPu8WetLc >= 0) ? pCml->s32RdoIraPu8WetLc : stLocalParam.u32IntraPu8Weight;
    stLocalParam.u32IntraPu16Weight = (pCml->s32RdoIraPu16WetLc >= 0) ? pCml->s32RdoIraPu16WetLc : stLocalParam.u32IntraPu16Weight;
    stLocalParam.u32IntraPu32Weight = (pCml->s32RdoIraPu32WetLc >= 0) ? pCml->s32RdoIraPu32WetLc : stLocalParam.u32IntraPu32Weight;
    stLocalParam.u32InterPu8Weight = (pCml->s32RdoIerPu8WetLc >= 0) ? pCml->s32RdoIerPu8WetLc : stLocalParam.u32InterPu8Weight;
    stLocalParam.u32InterPu16Weight = (pCml->s32RdoIerPu16WetLc >= 0) ? pCml->s32RdoIerPu16WetLc : stLocalParam.u32InterPu16Weight;
    stLocalParam.u32InterPu32Weight = (pCml->s32RdoIerPu32WetLc >= 0) ? pCml->s32RdoIerPu32WetLc : stLocalParam.u32InterPu32Weight;
    stLocalParam.u32IntraWeight = (pCml->s32RdoIraWetLc >= 0) ? pCml->s32RdoIraWetLc : stLocalParam.u32IntraWeight;
    stLocalParam.u32InterWeight = (pCml->s32RdoIerWetLc >= 0) ? pCml->s32RdoIerWetLc : stLocalParam.u32InterWeight;
    stLocalParam.u32RegionRefine0 = (pCml->s32RdoRgnRefLc0 >= 0) ? pCml->s32RdoRgnRefLc0 : stLocalParam.u32RegionRefine0;
    stLocalParam.u32RegionRefine1 = (pCml->s32RdoRgnRefLc1 >= 0) ? pCml->s32RdoRgnRefLc1 : stLocalParam.u32RegionRefine1;

    s32Ret = AX_VENC_SetLocalMapParam(VeChn, &stLocalParam);
    if (s32Ret) {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetLocalMapParam error!\n", VeChn);
        return -1;
    }

    s32Ret = AX_VENC_GetSkinDetectAttr(VeChn, &stSkinDetectAttr);
    if (s32Ret) {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetSkinDetectAttr error!\n", VeChn);
        return -1;
    }

    if(pCml->bSkinDetEn > 0) {
        stSkinDetectAttr.bSkinDetectEn = AX_TRUE;
    } else if(0 == pCml->bSkinDetEn) {
        stSkinDetectAttr.bSkinDetectEn = AX_FALSE;
    }
    stSkinDetectAttr.u32SkinCb = (pCml->s32SkinDetCb >= 0) ? pCml->s32SkinDetCb : stSkinDetectAttr.u32SkinCb;
    stSkinDetectAttr.u32SkinCr = (pCml->s32SkinDetCr >= 0) ? pCml->s32SkinDetCr : stSkinDetectAttr.u32SkinCr;
    stSkinDetectAttr.u32SkinThd1 = (pCml->s32SkinDetThd1 >= 0) ? pCml->s32SkinDetThd1 : stSkinDetectAttr.u32SkinThd1;
    stSkinDetectAttr.u32SkinThd2 = (pCml->s32SkinDetThd2 >= 0) ? pCml->s32SkinDetThd2 : stSkinDetectAttr.u32SkinThd2;
    stSkinDetectAttr.u32SkinLevel = (pCml->s32SkinDetLevel >= 0) ? pCml->s32SkinDetLevel : stSkinDetectAttr.u32SkinLevel;
    stSkinDetectAttr.u32SkinThrX = (pCml->s32SkinDetThrX >= 0) ? pCml->s32SkinDetThrX : stSkinDetectAttr.u32SkinThrX;
    stSkinDetectAttr.u32SkinThrY = (pCml->s32SkinDetThrY >= 0) ? pCml->s32SkinDetThrY : stSkinDetectAttr.u32SkinThrY;
    s32Ret = AX_VENC_SetSkinDetectAttr(VeChn, &stSkinDetectAttr);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetSkinDetectAttr error!\n", VeChn);
      return -1;
    }

    s32Ret = AX_VENC_GetChromaProtectAttr(VeChn, &stChrProtAttr);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetChromaProtectAttr error!\n", VeChn);
      return -1;
    }

    if (pCml->bChrPrtEn > 0) {
      stChrProtAttr.bChrProtectEn = AX_TRUE;
    } else if (0 == pCml->bChrPrtEn) {
      stChrProtAttr.bChrProtectEn = AX_FALSE;
    }
    stChrProtAttr.u32ChrWeight = (pCml->s32ChrPrtWet >= 0) ? pCml->s32ChrPrtWet : stChrProtAttr.u32ChrWeight;
    stChrProtAttr.u32ChrThd1 = (pCml->s32ChrPrtThd1 >= 0) ? pCml->s32ChrPrtThd1 : stChrProtAttr.u32ChrThd1;
    stChrProtAttr.u32ChrThd2 = (pCml->s32ChrPrtThd2 >= 0) ? pCml->s32ChrPrtThd2 : stChrProtAttr.u32ChrThd2;
    stChrProtAttr.u32ChrThd3 = (pCml->s32ChrPrtThd3 >= 0) ? pCml->s32ChrPrtThd3 : stChrProtAttr.u32ChrThd3;

    s32Ret = AX_VENC_SetChromaProtectAttr(VeChn, &stChrProtAttr);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetChromaProtectAttr error!\n", VeChn);
      return -1;
    }

    s32Ret = AX_VENC_GetSubjQualRecAttr(VeChn, &stQualRecAttr);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetSubjQualRecAttr error!\n", VeChn);
      return -1;
    }

    stQualRecAttr.u32SubjQualRecThr1 = (pCml->s32SubQulRecTh1 >= 0) ? pCml->s32SubQulRecTh1 : stQualRecAttr.u32SubjQualRecThr1;
    stQualRecAttr.u32SubjQualRecThr2 = (pCml->s32SubQulRecTh2 >= 0) ? pCml->s32SubQulRecTh2 : stQualRecAttr.u32SubjQualRecThr2;
    stQualRecAttr.u32QualityLevel1 = (pCml->s32SubQulLevel1 >= 0) ? pCml->s32SubQulLevel1 : stQualRecAttr.u32QualityLevel1;
    stQualRecAttr.u32QualityLevel2 = (pCml->s32SubQulLevel2 >= 0) ? pCml->s32SubQulLevel2 : stQualRecAttr.u32QualityLevel2;

    s32Ret = AX_VENC_SetSubjQualRecAttr(VeChn, &stQualRecAttr);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetSubjQualRecAttr error!\n", VeChn);
      return -1;
    }

    s32Ret = AX_VENC_GetPmCtrlAttr(VeChn, &stPmCtrlAttr);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetPmCtrlAttr error!\n", VeChn);
      return -1;
    }

    stPmCtrlAttr.u32PmInterWeight = (pCml->s32PmIerWet >= 0) ? pCml->s32PmIerWet : stPmCtrlAttr.u32PmInterWeight;
    stPmCtrlAttr.u32PmIntraWeight = (pCml->s32PmIraWet >= 0) ? pCml->s32PmIraWet : stPmCtrlAttr.u32PmIntraWeight;
    stPmCtrlAttr.u32PmSkipWeight = (pCml->s32PmSkipWet >= 0) ? pCml->s32PmSkipWet : stPmCtrlAttr.u32PmSkipWeight;
    stPmCtrlAttr.u32PmThd = (pCml->s32PmThd >= 0) ? pCml->s32PmThd : stPmCtrlAttr.u32PmThd;

    s32Ret = AX_VENC_SetPmCtrlAttr(VeChn, &stPmCtrlAttr);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetPmCtrlAttr error!\n", VeChn);
      return -1;
    }

    s32Ret = AX_VENC_GetSceneDetectAttr(VeChn, &stSceneDetectAttr);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetSceneDetectAttr error!\n", VeChn);
      return -1;
    }

    stSceneDetectAttr.u32HorzStatThr = (pCml->s32ScDetHorStatThr >= 0) ? pCml->s32ScDetHorStatThr : stSceneDetectAttr.u32HorzStatThr;
    stSceneDetectAttr.u32VertStatThr = (pCml->s32ScDetVerStatThr >= 0) ? pCml->s32ScDetVerStatThr : stSceneDetectAttr.u32VertStatThr;
    stSceneDetectAttr.u32HorzDetectThr = (pCml->s32ScDetHorThr >= 0) ? pCml->s32ScDetHorThr : stSceneDetectAttr.u32HorzDetectThr;
    stSceneDetectAttr.u32VertDetectThr = (pCml->s32ScDetVerThr >= 0) ? pCml->s32ScDetVerThr : stSceneDetectAttr.u32VertDetectThr;
    stSceneDetectAttr.u32SceneDetectThr = (pCml->s32ScDetThr >= 0) ? pCml->s32ScDetThr : stSceneDetectAttr.u32SceneDetectThr;
    stSceneDetectAttr.u32HvsAdjThr1 = (pCml->s32ScDetHvsAdjThr1 >= 0) ? pCml->s32ScDetHvsAdjThr1 : stSceneDetectAttr.u32HvsAdjThr1;
    stSceneDetectAttr.s32HvsAdjThr2 = (AX_FALSE == pCml->bScDetHvsAdjThr2Df) ? pCml->s32ScDetHvsAdjThr2 : stSceneDetectAttr.s32HvsAdjThr2;

    s32Ret = AX_VENC_SetSceneDetectAttr(VeChn, &stSceneDetectAttr);
    if (s32Ret) {
      SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetSceneDetectAttr error!\n", VeChn);
      return -1;
    }

    if (PT_H265 == enType) {
        s32Ret = AX_VENC_GetSubjSplitAttr(VeChn, &stSubjSplitAttr);
        if (s32Ret) {
            SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetSubjSplitAttr error!\n", VeChn);
            return -1;
        }

        if (pCml->bSubjSpltEn > 0) {
            stSubjSplitAttr.bSplitEn = AX_TRUE;
        } else if(0 == pCml->bSubjSpltEn) {
            stSubjSplitAttr.bSplitEn = AX_FALSE;
        }
        if (pCml->bSubjCu32UnSpltEn > 0) {
          stSubjSplitAttr.bCu32UnsplitEn = AX_TRUE;
        } else if (0 == pCml->bSubjCu32UnSpltEn) {
          stSubjSplitAttr.bCu32UnsplitEn = AX_FALSE;
        }
        stSubjSplitAttr.u32SplitFactor = (pCml->s32SubjSpltFactor >= 0) ? pCml->s32SubjSpltFactor : stSubjSplitAttr.u32SplitFactor;
        stSubjSplitAttr.u32InterPu16Thd = (pCml->s32SubjSpltIerPu16Thd >= 0) ? pCml->s32SubjSpltIerPu16Thd : stSubjSplitAttr.u32InterPu16Thd;
        stSubjSplitAttr.u32InterPu32Thd = (pCml->s32SubjSpltIerPu32Thd >= 0) ? pCml->s32SubjSpltIerPu32Thd : stSubjSplitAttr.u32InterPu32Thd;
        s32Ret = AX_VENC_SetSubjSplitAttr(VeChn, &stSubjSplitAttr);
        if (s32Ret) {
            SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetSubjSplitAttr error!\n", VeChn);
            return -1;
        }
    }

    s32Ret = AX_VENC_GetInterStatAttr(VeChn, &stInterStatAttr);
    if (s32Ret) {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetInterStatAttr error!\n", VeChn);
        return -1;
    }

    stInterStatAttr.u32RangeFactor = (pCml->s32IerStatSensit >= 0) ? pCml->s32IerStatSensit : stInterStatAttr.u32RangeFactor;
    stInterStatAttr.u32Sensitivity = (pCml->s32IerStatRageFact >= 0) ? pCml->s32IerStatRageFact : stInterStatAttr.u32Sensitivity;

    s32Ret = AX_VENC_SetInterStatAttr(VeChn, &stInterStatAttr);
    if (s32Ret) {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetInterStatAttr error!\n", VeChn);
        return -1;
    }

    s32Ret = AX_VENC_GetHVSGainParam(VeChn, &stHvsGainParam);
    if (s32Ret) {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_GetHVSGainParam error!\n", VeChn);
        return -1;
    }

    stHvsGainParam.u32HvsValue0 = (pCml->s32HvsGain0 >= 0) ? pCml->s32HvsGain0 : stHvsGainParam.u32HvsValue0;
    stHvsGainParam.u32HvsValue1 = (pCml->s32HvsGain1 >= 0) ? pCml->s32HvsGain1 : stHvsGainParam.u32HvsValue1;
    stHvsGainParam.s32HvsOffset = (AX_FALSE == pCml->bHvsOfsetDf) ? pCml->s32HvsOffset : stHvsGainParam.s32HvsOffset;

    s32Ret = AX_VENC_SetHVSGainParam(VeChn, &stHvsGainParam);
    if (s32Ret) {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetHVSGainParam error!\n", VeChn);
        return -1;
    }

    s32Ret = AX_VENC_GetLowPowerLevel(VeChn, &u32LpLevel);
    if (s32Ret) {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetHVSGainParam error!\n", VeChn);
        return -1;
    }

    u32LpLevel = (pCml->s32LpLevel >= 0) ? pCml->s32LpLevel : u32LpLevel;
    s32Ret = AX_VENC_SetLowPowerLevel(VeChn, u32LpLevel);
    if (s32Ret) {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetHVSGainParam error!\n", VeChn);
        return -1;
    }

    stModelWeightAttr.au32P1ModelWeight[0] = (pCml->s32P1ModeWet0 >= 0) ? pCml->s32P1ModeWet0 : stModelWeightAttr.au32P1ModelWeight[0];
    stModelWeightAttr.au32P1ModelWeight[1] = (pCml->s32P1ModeWet1 >= 0) ? pCml->s32P1ModeWet1 : stModelWeightAttr.au32P1ModelWeight[1];
    stModelWeightAttr.au32P1ModelWeight[2] = (pCml->s32P1ModeWet2 >= 0) ? pCml->s32P1ModeWet2 : stModelWeightAttr.au32P1ModelWeight[2];
    stModelWeightAttr.au32P2ModelWeight[0] = (pCml->s32P2ModeWet0 >= 0) ? pCml->s32P2ModeWet0 : stModelWeightAttr.au32P2ModelWeight[0];
    stModelWeightAttr.au32P2ModelWeight[1] = (pCml->s32P2ModeWet1 >= 0) ? pCml->s32P2ModeWet1 : stModelWeightAttr.au32P2ModelWeight[1];
    stModelWeightAttr.au32P2ModelWeight[2] = (pCml->s32P2ModeWet2 >= 0) ? pCml->s32P2ModeWet2 : stModelWeightAttr.au32P2ModelWeight[2];

    s32Ret = AX_VENC_SetModelWeightAttr(VeChn, &stModelWeightAttr);
    if (s32Ret) {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetHVSGainParam error!\n", VeChn);
        return -1;
    }

    stPenaltyAttr.stH26xPenalty.u32DcPenalty = (pCml->s32DcPet >= 0) ? pCml->s32DcPet : stPenaltyAttr.stH26xPenalty.u32DcPenalty;
    stPenaltyAttr.stH26xPenalty.u32DcPenaltyRoi = (pCml->s32DcPetLc >= 0) ? pCml->s32DcPetLc : stPenaltyAttr.stH26xPenalty.u32DcPenaltyRoi;
    stPenaltyAttr.stH26xPenalty.u32PlanarPenalty = (pCml->s32PlaPet >= 0) ? pCml->s32PlaPet : stPenaltyAttr.stH26xPenalty.u32PlanarPenalty;
    stPenaltyAttr.stH26xPenalty.u32PlanarPenaltyRoi = (pCml->s32PlaPetLc >= 0) ? pCml->s32PlaPetLc : stPenaltyAttr.stH26xPenalty.u32PlanarPenaltyRoi;
    stPenaltyAttr.stH26xPenalty.u32AngPenalty = (pCml->s32AngPet >= 0) ? pCml->s32AngPet : stPenaltyAttr.stH26xPenalty.u32AngPenalty;
    stPenaltyAttr.stH26xPenalty.u32AngPenaltyRoi = (pCml->s32AngPetLc >= 0) ? pCml->s32AngPetLc : stPenaltyAttr.stH26xPenalty.u32AngPenaltyRoi;
    stPenaltyAttr.u32IntraPredPenaltyMode = (pCml->s32bIraPredPetEn >= 0) ? pCml->s32bIraPredPetEn : stPenaltyAttr.u32IntraPredPenaltyMode;
    stPenaltyAttr.u32IntraChromaThd = (pCml->s32IraChrThd >= 0) ? pCml->s32IraChrThd : stPenaltyAttr.u32IntraChromaThd;
    stPenaltyAttr.u32ChromaNonDmOffset = (pCml->s32ChrNonDmOffset >= 0) ? pCml->s32ChrNonDmOffset : stPenaltyAttr.u32ChromaNonDmOffset;
    stPenaltyAttr.u32ImdUVModeRate0to3 = (pCml->s32ImdUvModRate0to3 >= 0) ? pCml->s32ImdUvModRate0to3 : stPenaltyAttr.u32ImdUVModeRate0to3;
    stPenaltyAttr.u32ImdUVModeRate4 = (pCml->s32ImdUvModRate4 >= 0) ? pCml->s32ImdUvModRate4 : stPenaltyAttr.u32ImdUVModeRate4;

    s32Ret = AX_VENC_SetIntraPenaltyAttr(VeChn, &stPenaltyAttr);
    if (s32Ret) {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetIntraPenaltyAttr error!\n", VeChn);
        return -1;
    }

#if 0
    s32Ret = AX_VENC_SetAdvancedParam(VeChn, &stAdvancedParam);
    if (s32Ret)
    {
        SAMPLE_LOG_ERR("VeChn:%d AX_VENC_SetAdvancedParam error!\n", VeChn);
        return -1;
    }
#endif
    return 0;
}
