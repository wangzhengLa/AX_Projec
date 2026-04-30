/**************************************************************************************************
 *
 * Copyright (c) 2019-2025 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#ifndef _SAMPLE_MAIN_H_
#define _SAMPLE_MAIN_H_
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <errno.h>
#include <unistd.h>

#include "ax_sys_api.h"
#include "ax_venc_api.h"
#include "ax_ivps_api.h"
#include "ax_isp_api.h"
#include "common_sys.h"
#include "common_venc.h"
#include "common_vin.h"
#include "common_cam.h"
#include "common_nt.h"
#include "ax_osd_type.h"
#include "common_isp.h"
#include "AXRtspWrapper.h"
// #include "sample_vo.h"

#define ALIGN_UP_16(value) ((value + 0xF) & (~0xF))
#define ALIGN_UP_64(value) ((value + 0x3F) & (~0x3F))
#define SAMPLE_VENC_CHN_NUM_MAX   (3)
/* #define SAMPLE_IVPS_CROPRESIZE_ENABLE */
/* #define SAMPLE_IVPS_CROPRESIZE_MANUAL_MODE */

#define COAX_10M_FRAME_MAX    (30 * 1077)
#define COAX_20M_FRAME_MAX    (65 * 1076)
#define COAX_CHN_CAPACITY    (COAX_20M_FRAME_MAX * 30)

#define SAMPLE_VENC_BITRATE_IN_COAX_10M     (6144)  //6Mbps
#define SAMPLE_VENC_BITRATE_IN_COAX_20M     (10240) //10Mbps
#define SAMPLE_VENC_BUF_IN_COAX_10M         (SAMPLE_VENC_BITRATE_IN_COAX_10M * 1024) 
#define SAMPLE_VENC_BUF_IN_COAX_20M         (SAMPLE_VENC_BITRATE_IN_COAX_20M * 1024) 


#define MAX_RECORD_FILE_COUNT  (5)
#define SENSOR_MAX_FRAMERATE (15)
#define SENSOR_FRAMERATE (15)
#define DETECT_FRAMERATE (15)
#define JENC_FRAMERATE (15)
#define DET_MAX_FRAME_NOBODY (5)

#define SENSOR_HDR_FRAMERATE  (20)

#define MAX_HEIGHT_DEFAULT 16384
#define MAX_WIDTH_DEFAULT 16384
#define IVPSChannelNumber (3)

typedef struct _stVencGetStreamParam
{
    AX_S32 VeChn;
    AX_BOOL bThreadStart;
    AX_PAYLOAD_TYPE_E ePayloadType;
} VENC_GETSTREAM_PARAM_T;
typedef struct
{
    AX_S32 chnNum;
    AX_BOOL bGetStrmStart;
    pthread_t getStrmPid;
} SAMPLE_VENC_SELECT_PARA_T;

typedef struct _stRCInfo
{
    SAMPLE_VENC_RC_E eRCType;
    AX_U32 nMinQp;
    AX_U32 nMaxQp;
    AX_U32 nMinIQp;
    AX_U32 nMaxIQp;
    AX_S32 nIntraQpDelta;
} RC_INFO_T;

typedef struct _stVideoConfig
{
    AX_PAYLOAD_TYPE_E ePayloadType;
    AX_U32 nGOP;
    AX_U32 nSrcFrameRate;
    AX_U32 nDstFrameRate;
    AX_U32 nStride;
    AX_S32 nInWidth;
    AX_S32 nInHeight;
    AX_S32 nOutWidth;
    AX_S32 nOutHeight;
    AX_IMG_FORMAT_E eImgFormat;
    RC_INFO_T stRCInfo;
    AX_S32 nBitrate;
} VIDEO_CONFIG_T;

typedef enum {
    SAMPLE_VIN_NONE  = -1,
    SAMPLE_VIN_SINGLE_DUMMY  = 0,
    SAMPLE_VIN_SINGLE_SC438HAI = 1,
    SAMPLE_VIN_SINGLE_OS04A10 = 2,
    SAMPLE_VIN_SINGLE_OS08A20  = 3,
    SAMPLE_VIN_SINGLE_SC223AP = 4,
    SAMPLE_VIN_SINGLE_SC835HAI = 5,
    CAM_SMARTSENS_SC4336P = 6,
    SAMPLE_VIN_BUTT
} SAMPLE_VIN_CASE_E;

typedef enum tagVoIntfType{
    VO_BT656_SDR_1080P25 = 0,
    VO_BT656_SDR_1080P30,
    VO_BT656_960H_576I50,
    VO_BT656_960H_480I60,

    VO_INTF_FMT_TYPE_MAX,
} VO_INTF_FMT_TYPE_E;

typedef enum {
    E_SNS_TISP_MODE_E = 0,
    E_SNS_AIISP_DEFAULT_SCENE_MODE_E = 1,
    E_SNS_AIISP_MANUAL_SCENE_AIISP_MODE_E = 2,
    E_SNS_AIISP_MANUAL_SCENE_TISP_MODE_E = 3,
    E_SNS_AIISP_AUTO_SCENE_MODE_E = 4,
    E_SNS_AIISP_BUTT_MODE_E,
} SNS_AIISP_MODE_E;



typedef enum {
    SAMPLE_COAX_OFF = 0,
    SAMPLE_COAX_10M_BCH_ON,
    SAMPLE_COAX_10M_BCH_OFF,
    SAMPLE_COAX_20M_BCH_ON,
    SAMPLE_COAX_20M_BCH_OFF,
} SAMPLE_VO_COAX_TYPE_E;


typedef struct {
    AX_U32 nStride;
    AX_S32 nWidth;
    AX_S32 nHeight;
    AX_F32 fFramerate;
    AX_IMG_FORMAT_E eImgFormat;
    AX_COMPRESS_MODE_E enCompressMode;
    AX_U32  u32CompressLevel;
    AX_BOOL bVenc;
    AX_S32  nJencChn;
    AX_S32  nRtspChn;
    AX_F32  fDetectWidthRatio;
    AX_F32  fDetectHeightRatio;
    AX_OSD_REGION_PARAM_T *ptRgn; // RECT RGN
} SAMPLE_CHN_ATTR_T;



typedef struct {
    SAMPLE_VIN_CASE_E eSysCase;
    COMMON_VIN_MODE_E eSysMode;
    AX_SNS_HDR_MODE_E eHdrMode;
    SAMPLE_LOAD_RAW_NODE_E eLoadRawNode;
    AX_BOOL bAiispEnable;
    AX_S32 nDumpFrameNum;
    AX_S32 nPipeId; /* For VIN */
    AX_S32 nGrpId;  /* For IVPS */
    AX_S32 nOutChnNum;
    char *pFrameInfo;
    AX_VIN_IVPS_MODE_E eMode;
    AX_IVPS_ROTATION_E eRotAngle;
    AX_U32 statDeltaPtsFrmNum;
    AX_U32 bVencSelect;
    AX_U32 bEngineDetect;
    AX_MOD_DATA_FLOW_MODE_E eDataFlowMode;
} SAMPLE_VIN_PARAM_T;

typedef struct {
    AX_U32 nX;
    AX_U32 nY;
    AX_U32 nWidth;
    AX_U32 nHeight;
    AX_S16 nCx;
    AX_S16 nCy;
    AX_F32 fSwitchRatio;
} SAMPLE_EZOOM_SWITCH_INFO_T;

typedef struct {
    AX_S32 nCaseId;
    AX_SNS_HDR_MODE_E eHdrMode;
    AX_S32 nAiIspMode;
    AX_BOOL bDetectEnable;
    AX_BOOL bJencEnable;
    AX_BOOL bVencEnable;
    AX_S32 nVinIvpsLinkMode;
    AX_S32 nIvpsVencLinkMode;
    AX_S32 nSensorFrameRate;
    AX_S32 nDetectFrameRate;
    AX_S32 nDetectFrameMax;
    AX_S32 nJencFrameRate;
    AX_S32 nVencDumpNum;
    AX_BOOL bJencDump;
    AX_S32 nCamCnt;
    AX_S32 nIvpsChnCnt;
    AX_S32 nSleepTime; // ms
    AX_S32 nAudioFlag; // 0: NONE, 1: capture only, 2: play only, 3: capture + play
    AX_S32 nHdrModeTest;
    AX_BOOL bGdcEnable;
    AX_S32 nVinGdcTest;
    AX_S32 nVinChnFrmMode;
    AX_S32 nRebootInterval;
    AX_BOOL bRandomCapNum;
    AX_S32 nCapNum;
    AX_BOOL bRtspEnable;
    AX_BOOL bUseTispInAov;
    AX_BOOL bStoreAudioInAov;
    AX_S32 nVencRcChangePolicy;
    AX_F32 nVencRcBitrateRatio;
    AX_S32 nMaxRecordFileCount;
    AX_S32 nGopInAov;
    AX_S32 nSwitchSnsId;
    AX_BOOL bAutoZoomLoopOn;
    SAMPLE_EZOOM_SWITCH_INFO_T tEzoomSwitchInfo;
    AX_S32 nSlowShutter;
    AX_S32 nAeManualShutter;
    SAMPLE_CHN_ATTR_T *pOutChnAttr;
    AX_S32 tBwlimitInfo[2][2];//normal[0] npu0 npu1 , AOV[1]: npu0 npu1
    AX_BOOL bSdOnlieMode;
#ifdef TCM_SUPPORT
    AX_BOOL bLightEnable;
    AX_S32  nLightId;
    AX_S32  nAeSensitivity;
    ax_tcm_light_config_t tLigtConfig[2];//0:normal 1:aov

    AX_S32 nSnsCtrlMode;
#endif
    AX_S32 nIvpsSharpen;
    AX_U32 nInterpolationWidth;
    AX_U32 nInterpolationHeight;
} SAMPLE_ENTRY_PARAM_T;




#endif
