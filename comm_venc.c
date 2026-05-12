/**************************************************************************************************
 *
 * Copyright (c) 2019-2025 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#include "ax_sys_api.h"
#include "ax_venc_api.h"
#include "common_venc.h"
#include "comm_venc.h"
#include "common_venc_log.h"
#include "w_log.h"
// #include "sample_vin_ivps_venc_rtsp.h"
#include "w_ss_main.h"
#include "w_ss_video.h"
#include "time.h"

#include "w_ss.h"
#include "w_log.h"
#include "w_ss_audio.h"
AX_U32 gU32ChnNum = 0;
AX_U32 gU32StartChn = 0;
AX_U64 gnTimeLast[5] = {0};
AX_U64 gnGetCntLast[5] = {0};


static SAMPLE_VENC_GETSTREAM_PARA_T gstStrmParam[AX_MAX_VENC_CHN_NUM];
AX_VENC_MOD_ATTR_T stModAttr = {
    .enVencType = AX_VENC_MULTI_ENCODER,
    .stModThdAttr.u32TotalThreadNum = 3, /* max venc thread num is 3 */
    .stModThdAttr.bExplicitSched = AX_FALSE,
};

static SAMPLE_VENC_RC_E SAMPLE_GetRcModeFromVideoCfg(const W_ST_VidEncCfg *pstCfg)
{
    if (!pstCfg) {
        return SAMPLE_RC_CBR;
    }

    if (pstCfg->s32EncType == W_PT_H265_PLUS) {
        return SAMPLE_RC_CVBR;
    }

    return SAMPLE_RC_CBR;
}

static AX_U16 SAMPLE_GetH264ProfileFromVideoCfg(W_S32 s32Profile)
{
    if (s32Profile == AX_VENC_H264_BASE_PROFILE ||
        s32Profile == AX_VENC_H264_MAIN_PROFILE ||
        s32Profile == AX_VENC_H264_HIGH_PROFILE) {
        return (AX_U16)s32Profile;
    }

    switch (s32Profile) {
    case 0:
        return AX_VENC_H264_BASE_PROFILE;
    case 1:
        return AX_VENC_H264_MAIN_PROFILE;
    case 2:
    default:
        return AX_VENC_H264_HIGH_PROFILE;
    }
}

static AX_VOID SAMPLE_ApplyVideoCfgToVencParams(VENC_CHN chn, AX_PAYLOAD_TYPE_E enType,
                                                SAMPLE_VENC_CMD_PARA_T *pstPara)
{
    const W_ST_VidEncCfg *pstCfg = AX_NULL;
    AX_U32 u32BitRate = 0;

    if (!pstPara) {
        return;
    }

    if (chn != W_VENC_CHNID_MAIN && chn != W_VENC_CHNID_SUB) {
        return;
    }

    pstCfg = &g_stVideoCfg[chn];
    pstPara->rcMode = SAMPLE_GetRcModeFromVideoCfg(pstCfg);

    if (pstCfg->s32FPS > 0) {
        pstPara->srcFrameRate = (AX_F32)pstCfg->s32FPS;
        pstPara->dstFrameRate = (AX_F32)pstCfg->s32FPS;
    }

    if (pstCfg->s32Gop > 0) {
        pstPara->gopLen = (AX_U32)pstCfg->s32Gop;
        pstPara->virILen = pstPara->gopLen > 1 ? pstPara->gopLen / 2 : 1;
    }

    if (pstCfg->s32Bitrate > 0) {
        u32BitRate = (AX_U32)pstCfg->s32Bitrate;
        pstPara->bitRate = u32BitRate;
        pstPara->ltMaxBt = u32BitRate;
        pstPara->ltMinBt = u32BitRate > 1 ? (u32BitRate * 8 / 10) : 1;
    }

    if (pstCfg->s32H264MinQP > 0) {
        pstPara->qpMin = (AX_U32)pstCfg->s32H264MinQP;
        pstPara->qpMinI = (AX_U32)pstCfg->s32H264MinQP;
    }

    if (pstCfg->s32H264MaxQP > 0) {
        pstPara->qpMax = (AX_U32)pstCfg->s32H264MaxQP;
        pstPara->qpMaxI = (AX_U32)pstCfg->s32H264MaxQP;
    }

    if (enType == PT_H264) {
        pstPara->profile = SAMPLE_GetH264ProfileFromVideoCfg(pstCfg->s32H264Profile);
    }

    W_LOGI("startup venc cfg: chn=%d type=%d rc=%u fps=%.2f gop=%u bitrate=%u profile=%u\n",
           chn, enType, pstPara->rcMode, pstPara->dstFrameRate,
           pstPara->gopLen, pstPara->bitRate, pstPara->profile);
}

static AX_VOID SAMPLE_SetDefaultVencParams(SAMPLE_VENC_CMD_PARA_T *pstPara, AX_U16 width, AX_U16 height)
{
    AX_S32 i;
    
    pstPara->output = "stream.h265";

    pstPara->picW = width;
    pstPara->picH = height;
    pstPara->maxPicW = width;
    pstPara->maxPicH = height;
    pstPara->rcMode = SAMPLE_RC_CBR;
    pstPara->chnNum = 1;
    pstPara->recvPicNum = -1;
    pstPara->srcFrameRate = 30;
    pstPara->dstFrameRate = 30;
    pstPara->maxIprop = 40;
    pstPara->minIprop = 10;
    pstPara->level = -1;
    pstPara->statTime = -1;

    pstPara->roiEnable = AX_FALSE;
    pstPara->gopLen = 30;
    pstPara->virILen = pstPara->gopLen / 2;
    pstPara->gopMode = 0; /* normal mode */
    pstPara->bitRate = 2000;
    pstPara->qpMin = 22;
    pstPara->qpMax = 51;
    pstPara->qpMinI = 10;
    pstPara->qpMaxI = 51;
    pstPara->bLinkMode = AX_TRUE;
    pstPara->bRefRingbuf = AX_TRUE;
    pstPara->startQp = 20;
    pstPara->qpDeltaRgn = 2;

    pstPara->extBitPct = 50;
    pstPara->ltStaTimeUnit = 5;

    pstPara->minStillPct = 50;
    pstPara->maxStillQp = 40;

    pstPara->blkRcSize = 2;
    pstPara->minFrmQp = 0;
    pstPara->maxFrmQp = 51;
    pstPara->minIFrmQp = 0;
    pstPara->maxIFrmQp = 51;
    pstPara->cbQpOffset = 6;
    pstPara->crQpOffset = 6;
    pstPara->motionSen = 8;
    pstPara->motionAlpha = 50;
    pstPara->stillIBitPct = 0;
    pstPara->ctuBitsRefEn = 1;
    pstPara->ctuBitsRefRgn = 5;

    pstPara->alpha = 35;
    pstPara->beta = 13;
    pstPara->weightSum = 18;

    /* advanced features */
    pstPara->deBreath = 60;
    pstPara->deBlurring = 3;
    pstPara->fgProtect = 10;

    /* cvbr */
    pstPara->shtStaTime = 3;
    pstPara->ltStaTime = 600;
    pstPara->ltMaxBt = pstPara->bitRate;
    pstPara->ltMinBt = pstPara->ltMaxBt * 0.8;
    pstPara->minQpDelta = 0;
    pstPara->maxQpDelta = 0;

    /* rate jam */
    pstPara->drpFrmMode = 0;
    pstPara->encFrmGap = 0;
    pstPara->frmThrBps = 200 * 1000; /* 200 kb */
    /* super frame */
    pstPara->pri = 0;
    pstPara->thrI = 500 * 1000; /* in bits */
    pstPara->thrP = 500 * 1000; /* in bits */
    /* multi slice */
    pstPara->sliceNum = 2;

    pstPara->bSaveStrm = AX_TRUE;
    pstPara->syncSend = -1; /* block mode */
    pstPara->syncGet = -1; /* block mode */
    pstPara->rcModeNew = SAMPLE_RC_FIXQP;
    // pstPara->IQpDelta = -2;
    // pstPara->qpDeltaRgn = 10;
    pstPara->vq = AX_VENC_VBR_QUALITY_LEVEL_INV;
    pstPara->qFactor = 90;
    pstPara->bDblkEnable = AX_FALSE;
    pstPara->bSaveNonRoiQt = AX_FALSE;
    pstPara->qRoiFactor = 90;

    pstPara->poolId = AX_INVALID_POOLID;
    pstPara->poolIdDynRes = AX_INVALID_POOLID;
    pstPara->blkQpMapId = AX_INVALID_BLOCKID;
    pstPara->poolQpMapId = AX_INVALID_POOLID;
    pstPara->qpMapQpPos = 0;
    /* user data size */
    pstPara->uDataSize = 30;
    pstPara->bitDepth = VENC_FBC_8BIT;
    
    /* VUI */
    pstPara->bSignalPresent = AX_TRUE;
    pstPara->videoFormat = 5;
    pstPara->bFullRange = AX_TRUE;
    pstPara->bColorPresent = AX_TRUE;
    pstPara->colorPrimaries = 2;
    pstPara->transferCharacter = 2;
    pstPara->matrixCoeffs = 2;
    pstPara->u32StartChan = 0;

    /* bit rate adjust pressure level */
    pstPara->chgPos = 85;

    pstPara->bFrmCrop = 0;
    pstPara->frmCropX = 64;
    pstPara->frmCropY = 64;
    pstPara->frmCropW = 256;
    pstPara->frmCropH = 256;

    pstPara->s32RdoIraPu4Prm = -1;
    pstPara->s32RdoIraPu8Prm = -1;
    pstPara->s32RdoIraPu16Prm = -1;
    pstPara->s32RdoIraCu8Pet = -1;
    pstPara->s32RdoIraCu16Pet = -1;
    pstPara->s32RdoIraCu32Pet = -1;
    pstPara->s32RdoIerCu8Pet = -1;
    pstPara->s32RdoIerCu16Pet = -1;
    pstPara->s32RdoIerCu32Pet = -1;
    pstPara->s32RdoIerTuMaxDep = -1;
    pstPara->s32RdoIerTu4Pet = -1;
    pstPara->s32RdoIerTu8Pet = -1;
    pstPara->s32RdoIerTu16Pet = -1;
    pstPara->s32RdoIerTu32Pet = -1;
    pstPara->s32RdoCuSplBlk8Wet = -1;
    pstPara->s32RdoCuSplBlk16Wet = -1;
    pstPara->s32RdoCuSplBlk32Wet = -1;
    pstPara->s32RdoIraPu4Wet = -1;
    pstPara->s32RdoIraPu8Wet = -1;
    pstPara->s32RdoIraPu16Wet = -1;
    pstPara->s32RdoIraPu32Wet = -1;
    pstPara->s32RdoIerPu8Wet = -1;
    pstPara->s32RdoIerPu16Wet = -1;
    pstPara->s32RdoIerPu32Wet = -1;
    pstPara->s32RdoIraBitPet = -1;
    pstPara->s32RdoIerBitPet = -1;
    pstPara->s32RdoSkpBitPet = -1;
    pstPara->s32RdoIraWet = -1;
    pstPara->s32RdoIerWet = -1;
    pstPara->s32RdoMeWet = -1;
    pstPara->s32RdoRgnRf0 = -1;
    pstPara->s32RdoRgnRf1 = -1;

    pstPara->s32RdoIraPu4PrmLc = -1;
    pstPara->s32RdoIraPu8PrmLc = -1;
    pstPara->s32RdoIraPu16PrmLc = -1;
    pstPara->s32RdoIraCu8PetLc = -1;
    pstPara->s32RdoIraCu16PetLc = -1;
    pstPara->s32RdoIraCu32PetLc = -1;
    pstPara->s32RdoIerCu8PetLc = -1;
    pstPara->s32RdoIerCu16PetLc = -1;
    pstPara->s32RdoIerCu32PetLc = -1;
    pstPara->s32RdoIerTu4PetLc = -1;
    pstPara->s32RdoIerTu8PetLc = -1;
    pstPara->s32RdoIerTu16PetLc = -1;
    pstPara->s32RdoIerTu32PetLc = -1;
    pstPara->s32RdoIraPu4WetLc = -1;
    pstPara->s32RdoIraPu8WetLc = -1;
    pstPara->s32RdoIraPu16WetLc = -1;
    pstPara->s32RdoIraPu32WetLc = -1;
    pstPara->s32RdoIerPu8WetLc = -1;
    pstPara->s32RdoIerPu16WetLc = -1;
    pstPara->s32RdoIerPu32WetLc = -1;
    pstPara->s32RdoIraWetLc = -1;
    pstPara->s32RdoIerWetLc = -1;
    pstPara->s32RdoRgnRefLc0 = -1;
    pstPara->s32RdoRgnRefLc1 = -1;

    /* PmCtrl */
    pstPara->s32PmIerWet = -1;
    pstPara->s32PmIraWet = -1;
    pstPara->s32PmSkipWet = -1;
    pstPara->s32PmThd = -1;

    /* Deblock */
    pstPara->bDisableDeblockEn = -1;
    pstPara->bDeblockUseDefault = AX_TRUE;
    pstPara->s32DeblockBetaDiv2 = 0;
    pstPara->s32DeblockTcDiv2 = 0;
    pstPara->s32DeblockAlphaC0Div2 = 0;

    /* Debreath */
    pstPara->bDeBreathEn = -1;
    pstPara->bLtrDeBreathEn = -1;
    pstPara->s32DeBreathLevel = -1;

    /* sao */
    pstPara->bSaoEn = -1;

    /* Deblur */
    pstPara->bDeBluerEn = -1;
    pstPara->s32DeblurLevel = -1;

    /* ForeProtect */
    pstPara->bFgPrtEn = -1;
    pstPara->s32FgPrtGain = -1;
    pstPara->s32FgPrtOffset = -1;
    pstPara->s32FgPrtThre = -1;
    pstPara->s32FgPrtCmpFreMd = -1;
    for(i = 0; i < 16; i++)
    {
        pstPara->s32FgPrtThdI[i] = -1;
        pstPara->s32FgPrtThdP[i] = -1;
    }

    /* Cir */
    pstPara->u32CirStart = 0;
    pstPara->u32CirInterval = 0;

    /* Ir */
    pstPara->bIrEn = AX_FALSE;
    pstPara->u32IrStartX = 0;
    pstPara->u32IrStartY = 0;
    pstPara->u32IrWidth = 0;
    pstPara->u32IrHeight = 0;

    /* Skin Detect */
    pstPara->bSkinDetEn = -1;
    pstPara->s32SkinDetCb = -1;
    pstPara->s32SkinDetCr = -1;
    pstPara->s32SkinDetThd1 = -1;
    pstPara->s32SkinDetThd2 = -1;
    pstPara->s32SkinDetLevel = -1;
    pstPara->s32SkinDetThrX = -1;
    pstPara->s32SkinDetThrY = -1;

    /* Non Roi Area Low Frame Rate */
    pstPara->bNonRoiLoRaEn = AX_FALSE;

    /* Chroma Protect */
    pstPara->bChrPrtEn = -1;
    pstPara->s32ChrPrtThd1 = -1;
    pstPara->s32ChrPrtThd2 = -1;
    pstPara->s32ChrPrtThd3 = -1;
    pstPara->s32ChrPrtWet = -1;

    /* SubjQualRec */
    pstPara->s32SubQulRecTh1 = -1;
    pstPara->s32SubQulRecTh2 = -1;
    pstPara->s32SubQulLevel1 = -1;
    pstPara->s32SubQulLevel2 = -1;

    /* SceneDetect */
    pstPara->s32ScDetHorStatThr = -1;
    pstPara->s32ScDetVerStatThr = -1;
    pstPara->s32ScDetHorThr = -1;
    pstPara->s32ScDetVerThr = -1;
    pstPara->s32ScDetThr = -1;
    pstPara->s32ScDetHvsAdjThr1 = -1;
    pstPara->bScDetHvsAdjThr2Df = AX_TRUE;
    pstPara->s32ScDetHvsAdjThr2 = -1;

    /* SubjSplit */
    pstPara->bSubjSpltEn = -1;
    pstPara->bSubjCu32UnSpltEn = -1;
    pstPara->s32SubjSpltFactor = -1;
    pstPara->s32SubjSpltIerPu16Thd = -1;
    pstPara->s32SubjSpltIerPu32Thd = -1;

    /* HvsGain */
    pstPara->s32HvsGain0 = -1;
    pstPara->s32HvsGain1 = -1;
    pstPara->bHvsOfsetDf = AX_TRUE;
    pstPara->s32HvsOffset = -1;

    /* Low Power Level */
    pstPara->s32LpLevel = -1;

    pstPara->s32IerStatSensit = -1;
    pstPara->s32IerStatRageFact = -1;

    pstPara->s32P1ModeWet0 = -1;
    pstPara->s32P1ModeWet1 = -1;
    pstPara->s32P1ModeWet2 = -1;
    pstPara->s32P2ModeWet0 = -1;
    pstPara->s32P2ModeWet1 = -1;
    pstPara->s32P2ModeWet2 = -1;

    pstPara->s32DcPet = -1;
    pstPara->s32DcPetLc = -1;
    pstPara->s32PlaPet = -1;
    pstPara->s32PlaPetLc = -1;
    pstPara->s32AngPet = -1;
    pstPara->s32AngPetLc = -1;
    pstPara->s32bIraPredPetEn = -1;
    pstPara->s32IraChrThd = -1;
    pstPara->s32ChrNonDmOffset = -1;
    pstPara->s32ImdUvModRate0to3 = -1;
    pstPara->s32ImdUvModRate4 = -1;

    pstPara->s32YuvReMapMode = 0;
    pstPara->u32ParmSetMode = 0;
}

static AX_VOID SAMPLE_GetStreamInit(VENC_CHN VeChn, AX_PAYLOAD_TYPE_E enType, AX_BOOL bSaveStrm, SAMPLE_VENC_GETSTREAM_PARA_T *pstArg)
{
    pstArg->bGetStrmStart = AX_TRUE;
    pstArg->enType = enType;
    pstArg->syncType = 1000;
    pstArg->VeChn = VeChn;
    pstArg->bSaveStrm = bSaveStrm;
}

AX_S32 SAMPLE_VencStreamSave(SAMPLE_VENC_GETSTREAM_PARA_T *pstArg, AX_U64 totalStream, FILE *pFile,
                                    AX_VENC_STREAM_T *pstStream)
{
    if ((NULL == pstArg) || (NULL == pstStream))
    {
        SAMPLE_LOG_ERR("pstStream or pstArg is NULL!");
        return -1;
    }
    if (NULL == pFile)
    {
        SAMPLE_LOG_ERR("chn-%d: pFile is NULL!", pstArg->VeChn);
        return -2;
    }

    printf("Venc Stream Save, SeqNum:%lld gopMode:%d temporalID:%d\n", pstStream->stPack.u64SeqNum, pstArg->gopMode, pstArg->temporalID);

    if (pstArg->gopMode != AX_VENC_GOPMODE_SVC_T)
    {
        fwrite(pstStream->stPack.pu8Addr, 1, pstStream->stPack.u32Len, pFile);
    }
    else
    {
        if (((0 == pstArg->temporalID) && (0 == pstStream->stPack.u32TemporalID)) ||
            ((1 == pstArg->temporalID) &&
             ((0 == pstStream->stPack.u32TemporalID) || (1 == pstStream->stPack.u32TemporalID))) ||
            ((2 == pstArg->temporalID) &&
             ((0 == pstStream->stPack.u32TemporalID) || (1 == pstStream->stPack.u32TemporalID) ||
              (2 == pstStream->stPack.u32TemporalID))))
            fwrite(pstStream->stPack.pu8Addr, 1, pstStream->stPack.u32Len, pFile);
    }
    fflush(pFile);
    return 0;
}

#define CLOCK_MONOTONIC			1
AX_U64 GetCurTimeUs(AX_VOID)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (ts.tv_sec * 1000000 + ts.tv_nsec / 1000);
}


static AX_VOID *SAMPLE_VencGetStreamProc(AX_VOID *arg)
{
    AX_S32 s32Ret = -1;
    AX_VENC_STREAM_T stStream;
    FILE *pStrm = NULL;
    AX_U64 totalGetStream = 0;
    SAMPLE_VENC_GETSTREAM_PARA_T *pstArg = (SAMPLE_VENC_GETSTREAM_PARA_T *)arg;
    VENC_CHN VeChn = pstArg->VeChn;
    AX_S32 testId = pstArg->testId;
    AX_PAYLOAD_TYPE_E enType = pstArg->enType;
    AX_CHAR esName[50];
    AX_U64 nTimeCur = 0;
    AX_U64 nIntRate = 0;

    memset(&stStream, 0, sizeof(stStream));
    memset(esName, 0, 50);

    if (pstArg->bSaveStrm) {
        if (PT_H264 == enType)
            sprintf(esName, "./vdec_ivps_venc_chn%d_ut%d.264", VeChn, testId);
        else if (PT_H265 == enType)
            sprintf(esName, "./vdec_ivps_venc_chn%d_ut%d.265", VeChn, testId);
        else if (PT_MJPEG == enType)
            sprintf(esName, "./vdec_ivps_venc_chn%d_ut%d.mjpg", VeChn, testId);
        else if (PT_JPEG == enType)
            sprintf(esName, "./vdec_ivps_venc_chn%d_ut%d_%lld.jpg", VeChn, testId, totalGetStream);

        pStrm = fopen(esName, "wb");
        if (NULL == pStrm) {
            SAMPLE_LOG_ERR("CHN[%d] Open output file error!", VeChn);
        }
    }
    while (pstArg->bGetStrmStart)
    {
        nTimeCur = GetCurTimeUs();
        s32Ret = AX_VENC_GetStream(VeChn, &stStream, pstArg->syncType);
        if (AX_SUCCESS == s32Ret) {
            if (pstArg->bSaveStrm && pStrm) {
                s32Ret = SAMPLE_VencStreamSave(pstArg, totalGetStream, pStrm, &stStream);
                if (0 != s32Ret)
                    SAMPLE_LOG_ERR("CHN[%d] SAMPLE_VencStreamSave error", VeChn);
            }

            totalGetStream++;

            if(PT_JPEG == enType && pstArg->bSaveStrm){
                if (pStrm != NULL)
                {
                    fclose(pStrm);
                    pStrm = NULL;
                }
                sprintf(esName, "./vdec_ivps_venc_chn%d_ut%d_%lld.jpg", VeChn, testId, totalGetStream);
                pStrm = fopen(esName, "wb");
                if (NULL == pStrm) {
                    SAMPLE_LOG_ERR("CHN[%d] Open output file error!", VeChn);
                }
            }
            // printf("CHN[%d] Get stream success, addr=%p, len=%u, codeType=%d. seqNum %lld pts %lld pRtspHandle=%p\n", VeChn,
            //       stStream.stPack.pu8Addr, stStream.stPack.u32Len, stStream.stPack.enCodingType,
            //       stStream.stPack.u64SeqNum, stStream.stPack.u64PTS, gExternParam.pRtspHandle);
            W_SS_Video_FeedHeartbeat(VeChn);
            /* Send to RTSP */
            if (gExternParam.pRtspHandle) {
                AX_BOOL bIFrame = (AX_VENC_INTRA_FRAME == stStream.stPack.enCodingType) ? AX_TRUE : AX_FALSE;
                W_SS_Video_PublishFrame(VeChn,
                        stStream.stPack.pu8Addr,
                        stStream.stPack.u32Len,
                        stStream.stPack.u64PTS,
                        bIFrame);
            }

            s32Ret = AX_VENC_ReleaseStream(VeChn, &stStream);
            if (AX_SUCCESS != s32Ret) {
                SAMPLE_LOG_ERR("CHN[%d] AX_VENC_ReleaseStream failed!", VeChn);
                goto EXIT;
            }

            if ((nTimeCur - gnTimeLast[VeChn]) >= 1000000 || 1 == totalGetStream) {

                nIntRate = totalGetStream - gnGetCntLast[VeChn];

                //printf("\nVenc Chn[%d] IntRate[%lld] cost time:%lld >= 1 s\n", VeChn, nIntRate, (nTimeCur - gnTimeLast[VeChn]));

                gnGetCntLast[VeChn] = totalGetStream;
                gnTimeLast[VeChn] = nTimeCur;
            }

            if (totalGetStream > gExternParam.RunFrmNum
                && gExternParam.RunFrmNum > 0)
            {
                kill(getpid(), SIGINT);
                printf("Venc CHN[%d] totalGetStream:%lld > %d pthread kill!!!!\n", VeChn, totalGetStream, gExternParam.RunFrmNum);
            }
        } else if (AX_ERR_VENC_FLOW_END == s32Ret) {
            SAMPLE_LOG_WARN("CHN[%d] AX_VENC_GetStream AX_ERR_VENC_FLOW_END, ret=%x\n", VeChn, s32Ret);
            goto EXIT;
        }
    }
EXIT:
    if (pStrm != NULL)
    {
        fclose(pStrm);
        pStrm = NULL;
    }

    SAMPLE_LOG_INFO("CHN[%d] Total get %llu encoded frames. getStream Exit!\n", VeChn, totalGetStream);
    return (void *)(intptr_t)s32Ret;
}

static AX_S32 SAMPLE_VencStartGetStream(SAMPLE_VENC_GETSTREAM_PARA_T *pstArg)
{
    AX_S32 s32Ret;
    s32Ret = pthread_create(&pstArg->getStrmPid, 0, SAMPLE_VencGetStreamProc, (AX_VOID *)pstArg);

    return s32Ret;
}

AX_S32 SAMPLE_VencInit(AX_S32 chnNum, AX_S32 u32StartChn, AX_U16 width, AX_U16 height, AX_PAYLOAD_TYPE_E enType, AX_BOOL bSaveStrm)
{
    int i = 0;
    VENC_CHN chn = 0;
    AX_S32 s32Ret = AX_SUCCESS;
    SAMPLE_VENC_RC_E enRcMode = 0;
    SAMPLE_VENC_CMD_PARA_T stCmdPara;

    memset(&stCmdPara, 0x0, sizeof(SAMPLE_VENC_CMD_PARA_T));
    SAMPLE_SetDefaultVencParams(&stCmdPara, width, height);
    enRcMode = stCmdPara.rcMode;

    SAMPLE_LOG_INFO("chn %d %d \n", chnNum, u32StartChn);

    s32Ret = AX_VENC_Init(&stModAttr);
    if (AX_SUCCESS != s32Ret)
    {
        SAMPLE_LOG_ERR("AX_VENC_Init error");
        return s32Ret;
    }

    for(i = 0; i < chnNum; i++)
    {
        chn = i + u32StartChn;
        stCmdPara.profile = AX_VENC_H264_HIGH_PROFILE;
        s32Ret = COMMON_VENC_Start(chn, enType, enRcMode, &stCmdPara);
        if (AX_SUCCESS != s32Ret)
        {
            SAMPLE_LOG_ERR("chn-%d: COMMON_VENC_Start failed", chn);
            s32Ret = -1;
            goto FREE;
        }

        SAMPLE_GetStreamInit(chn, enType, bSaveStrm, &gstStrmParam[chn]);

        s32Ret = SAMPLE_VencStartGetStream(&gstStrmParam[chn]);
        if (AX_SUCCESS != s32Ret)
        {
            SAMPLE_LOG_ERR("chn-%d: COMMON_VENC_StartGetStream err", chn);
            s32Ret = -1;
            goto FREE;
        }
    }

    gU32ChnNum = chnNum;
    gU32StartChn = u32StartChn;
    SAMPLE_LOG_INFO("venc init finished\n");

    return s32Ret;

FREE:
    for (i = 0; i < chnNum; i++) {
        chn = i + u32StartChn;
        COMMON_VENC_StopGetStream(&gstStrmParam[chn]);
        COMMON_VENC_Stop(chn);
    }

    return s32Ret;
}


AX_S32 SAMPLE_VencJencInit_ADV(AX_S32 chnNum, AX_S32 u32StartChn, AX_U16 width[IVPS_TC_MAX_VENC_CHN_NUM], AX_U16 height[IVPS_TC_MAX_VENC_CHN_NUM], AX_PAYLOAD_TYPE_E enType[IVPS_TC_MAX_VENC_CHN_NUM], AX_BOOL bSaveStrm)
{
    int i = 0;
    VENC_CHN chn = 0;
    AX_S32 s32Ret = AX_SUCCESS;
    SAMPLE_VENC_RC_E enRcMode = 0;
    SAMPLE_VENC_CMD_PARA_T stCmdPara;

    SAMPLE_LOG_INFO("chn %d %d \n", chnNum, u32StartChn);

    s32Ret = AX_VENC_Init(&stModAttr);
    if (AX_SUCCESS != s32Ret)
    {
        SAMPLE_LOG_ERR("AX_VENC_Init error");
        return s32Ret;
    }
    for(i = 0; i < chnNum; i++)
    {
        memset(&stCmdPara, 0x0, sizeof(SAMPLE_VENC_CMD_PARA_T));
        SAMPLE_SetDefaultVencParams(&stCmdPara, width[i], height[i]);
        chn = i + u32StartChn;
        SAMPLE_ApplyVideoCfgToVencParams(chn, enType[i], &stCmdPara);
        enRcMode = stCmdPara.rcMode;
        if (enType[i] == PT_H264 && stCmdPara.profile == 0) {
            stCmdPara.profile = AX_VENC_H264_HIGH_PROFILE;
        }
        s32Ret = COMMON_VENC_Start(chn, enType[i], enRcMode, &stCmdPara);
        if (AX_SUCCESS != s32Ret)
        {
            SAMPLE_LOG_ERR("chn-%d: COMMON_VENC_Start failed", chn);
            s32Ret = -1;
            goto FREE;
        }

        if (PT_JPEG == enType[i]) {
            /*
             * JPEG channel is used for on-demand snapshot only.
             * If we leave RecvFrame running without a GetStream thread,
             * the JPEG stream buffer can fill up and stall the shared pipeline.
             * Stop it here and let W_SS_Jpeg_SaveFile() start/stop it per snapshot.
             */
            s32Ret = AX_VENC_StopRecvFrame(chn);
            if (AX_SUCCESS != s32Ret &&
                AX_ERR_VENC_NOT_PERMIT != s32Ret &&
                AX_ERR_VENC_UNEXIST != s32Ret) {
                SAMPLE_LOG_ERR("chn-%d: AX_VENC_StopRecvFrame for jpeg failed: 0x%x", chn, s32Ret);
                s32Ret = -1;
                goto FREE;
            }
        } else {
            SAMPLE_GetStreamInit(chn, enType[i], bSaveStrm, &gstStrmParam[chn]);
            s32Ret = SAMPLE_VencStartGetStream(&gstStrmParam[chn]);
            if (AX_SUCCESS != s32Ret)
            {
                SAMPLE_LOG_ERR("chn-%d: COMMON_VENC_StartGetStream err", chn);
                s32Ret = -1;
                goto FREE;
            }
        }
    }

    gU32ChnNum = chnNum;
    gU32StartChn = u32StartChn;
    SAMPLE_LOG_INFO("venc init finished\n");

    return s32Ret;

FREE:
    for (i = 0; i < chnNum; i++) {
        chn = i + u32StartChn;
        COMMON_VENC_StopGetStream(&gstStrmParam[chn]);
        COMMON_VENC_Stop(chn);
    }

    return s32Ret;
}

AX_S32 SAMPLE_VencJencInit(AX_S32 chnNum, AX_S32 u32StartChn, AX_U16 width, AX_U16 height, AX_PAYLOAD_TYPE_E enType[2], AX_BOOL bSaveStrm)
{
    int i = 0;
    VENC_CHN chn = 0;
    AX_S32 s32Ret = AX_SUCCESS;
    SAMPLE_VENC_RC_E enRcMode = 0;
    SAMPLE_VENC_CMD_PARA_T stCmdPara;

    memset(&stCmdPara, 0x0, sizeof(SAMPLE_VENC_CMD_PARA_T));
    SAMPLE_SetDefaultVencParams(&stCmdPara, width, height);
    enRcMode = stCmdPara.rcMode;

    SAMPLE_LOG_INFO("chn %d %d \n", chnNum, u32StartChn);

    s32Ret = AX_VENC_Init(&stModAttr);
    if (AX_SUCCESS != s32Ret)
    {
        SAMPLE_LOG_ERR("AX_VENC_Init error");
        return s32Ret;
    }

    for(i = 0; i < chnNum; i++)
    {
        chn = i + u32StartChn;
        stCmdPara.profile = AX_VENC_H264_HIGH_PROFILE;
        s32Ret = COMMON_VENC_Start(chn, enType[i], enRcMode, &stCmdPara);
        if (AX_SUCCESS != s32Ret)
        {
            SAMPLE_LOG_ERR("chn-%d: COMMON_VENC_Start failed", chn);
            s32Ret = -1;
            goto FREE;
        }

        if (PT_JPEG == enType[i]) {
            s32Ret = AX_VENC_StopRecvFrame(chn);
            if (AX_SUCCESS != s32Ret &&
                AX_ERR_VENC_NOT_PERMIT != s32Ret &&
                AX_ERR_VENC_UNEXIST != s32Ret) {
                SAMPLE_LOG_ERR("chn-%d: AX_VENC_StopRecvFrame for jpeg failed: 0x%x", chn, s32Ret);
                s32Ret = -1;
                goto FREE;
            }
        } else {
            SAMPLE_GetStreamInit(chn, enType[i], bSaveStrm, &gstStrmParam[chn]);

            s32Ret = SAMPLE_VencStartGetStream(&gstStrmParam[chn]);
            if (AX_SUCCESS != s32Ret)
            {
                SAMPLE_LOG_ERR("chn-%d: COMMON_VENC_StartGetStream err", chn);
                s32Ret = -1;
                goto FREE;
            }
        }
    }

    gU32ChnNum = chnNum;
    gU32StartChn = u32StartChn;
    SAMPLE_LOG_INFO("venc init finished\n");

    return s32Ret;

FREE:
    for (i = 0; i < chnNum; i++) {
        chn = i + u32StartChn;
        COMMON_VENC_StopGetStream(&gstStrmParam[chn]);
        COMMON_VENC_Stop(chn);
    }

    return s32Ret;
}
//抓拍
AX_S32 SAMPLE_VencInitChannelNoThread(AX_S32 chn, AX_U16 width, AX_U16 height, AX_PAYLOAD_TYPE_E enType)
{
    AX_S32 s32Ret = AX_SUCCESS;
    SAMPLE_VENC_RC_E enRcMode = SAMPLE_RC_CBR;
    SAMPLE_VENC_CMD_PARA_T stCmdPara;

    memset(&stCmdPara, 0x0, sizeof(SAMPLE_VENC_CMD_PARA_T));
    SAMPLE_SetDefaultVencParams(&stCmdPara, width, height);
    enRcMode = stCmdPara.rcMode;
    stCmdPara.profile = AX_VENC_H264_HIGH_PROFILE;

    s32Ret = COMMON_VENC_Create((VENC_CHN)chn, enType, enRcMode, &stCmdPara);
    if (AX_SUCCESS != s32Ret)
    {
        SAMPLE_LOG_ERR("chn-%d: COMMON_VENC_Create failed", chn);
        return -1;
    }


    return AX_SUCCESS;
}

AX_S32 SAMPLE_VencDeinit(void)
{
    AX_S32 s32Ret = AX_SUCCESS;
    VENC_CHN chn = 0;
    int i = 0;

    for (i = 0; i < gU32ChnNum; i++) {
        chn = i + gU32StartChn;
        COMMON_VENC_StopGetStream(&gstStrmParam[chn]);
        COMMON_VENC_Stop(chn);
    }

    s32Ret = AX_VENC_Deinit();
    if (AX_SUCCESS != s32Ret)
    {
        SAMPLE_LOG_ERR("AX_VENC_Deinit failed! Error Code:0x%X", s32Ret);
        return -1;
    }

    return s32Ret;
}
