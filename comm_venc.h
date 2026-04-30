/**************************************************************************************************
 *
 * Copyright (c) 2019-2025 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#ifndef _SAMPLE_VENC_HAL_H_
#define _SAMPLE_VENC_HAL_H_

#include <signal.h>
#include "ax_sys_api.h"

#ifdef __cplusplus
extern "C" {
#endif
#define IVPS_TC_MAX_VENC_CHN_NUM 5
AX_S32 SAMPLE_VencInit(AX_S32 chnNum, AX_S32 u32StartChn, AX_U16 width, AX_U16 height, AX_PAYLOAD_TYPE_E enType, AX_BOOL bSaveStrm);
AX_S32 SAMPLE_VencJencInit(AX_S32 chnNum, AX_S32 u32StartChn, AX_U16 width, AX_U16 height, AX_PAYLOAD_TYPE_E enType[2], AX_BOOL bSaveStrm);
AX_S32 SAMPLE_VencJencInit_ADV(AX_S32 chnNum, AX_S32 u32StartChn, AX_U16 width[IVPS_TC_MAX_VENC_CHN_NUM], AX_U16 height[IVPS_TC_MAX_VENC_CHN_NUM], AX_PAYLOAD_TYPE_E enType[IVPS_TC_MAX_VENC_CHN_NUM], AX_BOOL bSaveStrm);
AX_S32 SAMPLE_VencInitChannelNoThread(AX_S32 chn, AX_U16 width, AX_U16 height, AX_PAYLOAD_TYPE_E enType);
AX_S32 SAMPLE_VencDeinit(void);
#ifdef __cplusplus
}
#endif
#endif /* _SAMPLE_IVPS_HAL_H_ */
