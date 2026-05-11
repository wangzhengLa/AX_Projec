/**
* @file			w_ss_msg.c
* @brief		stream server消息处理实现
* @details 	    详细描述
* @author		HuangGang
* @date			2018/04/20
* @version		V1.0
* @par			Copyright (c):
				2014-2018 Suzhou Wandianzhang Network Technology Co., Ltd.
				All rights reserved
* @par 			History:
*   			版本|作者|日期|描述
				--|--|--|--|
				V1.0|HuangGang|2018/04/20|初始发布
*/
#include <arpa/inet.h>
#include <pthread.h>

#include "w_msg_type_ipc.h"
#include "w_msg.h"
#include "w_log.h"
#include "w_ss.h"
#include "w_ss_msg.h"
#include "w_ss_isp.h"
#include "w_ss_audio.h"
#include "w_ss_video.h"
#include "w_ss_media.h"
#include "w_errcode.h"

// #include "mi_isp_datatype.h"
// #include "mi_isp_iq.h"

#define RESP_BUFFER_SIZE_GET_DAYNIGHT_CONFIG    (256)
#define RESP_BUFFER_SIZE_GET_ALARM_CONFIG       (1024)

typedef struct W_IPCSS_MsgProcFuncTab_ST{
	W_U32 u32MsgType;
	W_MsgLocalSocketServerMsgProcFunc func;
} W_ST_IPCSS_MsgProcFuncTab;

static W_S32 W_IPCSSMsgProcSnapshot(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSSnapshotReq *pstSnapshotReq = (W_ST_MsgIPCSSSnapshotReq*)pu8MsgData;

	if(W_SS_Video_Snapshot(pstSnapshotReq->cFilePath) != W_SUCC){
		stCommACK.u8Result = W_MSG_RESP_NAK;
	}
	else{
		stCommACK.u8Result = W_MSG_RESP_ACK;
	}
	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_ACT_STREAM_SNAPSHOT_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSMsgRequestIDR(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
    W_S32 s32ChnId = 0;
    W_ST_MsgIPCSSCommonACK stCommACK;
    W_ST_MsgIPCSSCommonCfgReq *pstReq = (W_ST_MsgIPCSSCommonCfgReq*)pu8MsgData;

    s32ChnId = pstReq->u8CfgReq;

    if(W_SS_Video_RequestIDR(s32ChnId) == W_TRUE){
        W_LOGI("W_SS_Video_RequestIDR(%d) succ.\n", s32ChnId);
        stCommACK.u8Result = W_MSG_RESP_ACK;
    }
    else{
        W_LOGI("W_SS_Video_RequestIDR(%d) fail.\n", s32ChnId);
        stCommACK.u8Result = W_MSG_RESP_NAK;
    }

    if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_REQUEST_IDR_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
        return W_FAIL;
    }
    return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetFDVer(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_MsgIPCSSGetFDVerResp stResp;

	stResp.u8Result = W_MSG_RESP_ACK;
	stResp.s32Ver = 0;
	
	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_FD_VER_ACK, sizeof(W_ST_MsgIPCSSGetFDVerResp), (W_U8*)&stResp) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetVideoFormat(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_MsgIPCSSCommonCfgACK stACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;

	stACK.u8Result = W_MSG_RESP_ACK;
	stACK.u8CfgResp = pstHandler->stFRConf.stISPCfg.u8VideoFormat;

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_VIDEO_FORMAT_ACK, sizeof(W_ST_MsgIPCSSCommonCfgACK), (W_U8*)&stACK) != W_SUCC){
		return W_FAIL;
	}

	return W_SUCC;
}

//设置视频制式
static W_S32 W_IPCSSMsgProcSetVideoFormat(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_S32 s32Ret = W_SUCC;
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSCommonCfgReq *pstReq = (W_ST_MsgIPCSSCommonCfgReq*)pu8MsgData;
	W_ST_ISPCfg stISPCfg = pstHandler->stFRConf.stISPCfg;

	W_BOOL bResult = W_FALSE;

	bResult = W_SS_ISP_SetVideoFormat(pstReq->u8CfgReq);
	if (bResult != W_TRUE) {
		W_LOGE("W_SS_ISP_SetVideoFormat fail.\n");
		stCommACK.u8Result = W_MSG_RESP_NAK;
	} else {
		stCommACK.u8Result = W_MSG_RESP_ACK;
		stISPCfg.u8VideoFormat = pstReq->u8CfgReq;
		s32Ret = W_CfgDumpISP(SS_CFG_INI, &stISPCfg);
		if (s32Ret != W_SUCC) {
			W_LOGE("W_CfgDumpISP fail: %d\n", s32Ret);
			stCommACK.u8Result = W_MSG_RESP_NAK;
		} else {
			pstHandler->stFRConf.stISPCfg = stISPCfg;
		}
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_VIDEO_FORMAT_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
		return W_FAIL;
	}

	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcUpdateUsrPwd(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
    W_S32 s32Ret = W_SUCC;
    W_ST_MsgIPCSSUpdateUsrPwdReq *pStReq = (W_ST_MsgIPCSSUpdateUsrPwdReq *)pu8MsgData;
    W_ST_MsgIPCSSCommonACK stCommACK;
    W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;

    W_SS_Media_Stop();
    if(W_TRUE == W_SS_Media_Start(&pstHandler->stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_MAIN], &pstHandler->stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_SUB], &pstHandler->stFRConf.stAudEncCfg))
    {
        stCommACK.u8Result = W_MSG_RESP_ACK;
    }
    else
    {
        W_LOGI("W_SS_Media_ModifyUserPasswd fail.\n");
        stCommACK.u8Result = W_MSG_RESP_NAK;
    }

    if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_UPDATE_USER_PASSWORD_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
        return W_FAIL;
    }

    return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetUsrPwd(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen, W_U8* pu8MsgData, W_VOID *pvUserParam)
{
    W_S32 s32Ret = W_SUCC;
    W_ST_MsgIPCSSGetUsrPwdResp stResp;

    if(W_SS_Media_GetUserPasswd(stResp.s8UserName, sizeof(stResp.s8UserName), stResp.s8Password, sizeof(stResp.s8Password)) == W_TRUE)
    {
        stResp.u8Result = W_MSG_RESP_ACK;
    }
    else
    {
        stResp.u8Result = W_MSG_RESP_NAK;
    }

    if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_USER_PASSWORD_ACK, sizeof(W_ST_MsgIPCSSGetUsrPwdResp), (W_U8*)&stResp) != W_SUCC){
        return W_FAIL;
    }

    return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetCenterFlip(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_MsgIPCSSCommonCfgACK stACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;

	stACK.u8Result = W_MSG_RESP_ACK;

	stACK.u8CfgResp = 0;
	if (pstHandler->stFRConf.stISPCfg.bFlip && pstHandler->stFRConf.stISPCfg.bMirror) {
		stACK.u8CfgResp = 1;
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_CENTERFLIP_ACK, sizeof(W_ST_MsgIPCSSCommonCfgACK), (W_U8*)&stACK) != W_SUCC){
		return W_FAIL;
	}

	return W_SUCC;
}
//画面旋转 180°  中心翻转
static W_S32 W_IPCSSMsgProcSetCenterFlip(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_S32 s32Ret = W_SUCC;
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSCommonCfgReq *pstReq = (W_ST_MsgIPCSSCommonCfgReq*)pu8MsgData;
	W_ST_ISPCfg stISPCfg = pstHandler->stFRConf.stISPCfg;
	W_BOOL bFlip = pstReq->u8CfgReq ? W_TRUE : W_FALSE;
	W_BOOL bMirror = pstReq->u8CfgReq ? W_TRUE : W_FALSE;
	W_BOOL bResult = W_FALSE;

	if (stISPCfg.bFlip == bFlip && stISPCfg.bMirror == bMirror) {
		stCommACK.u8Result = W_MSG_RESP_ACK;
		goto EXIT;
	}

	bResult = W_SS_Video_SetOrien(bMirror, bFlip);
	if (bResult != W_TRUE) {
		W_LOGE("W_Video_SetFlipMirror fail.\n");
		stCommACK.u8Result = W_MSG_RESP_NAK;
	} else {
		stCommACK.u8Result = W_MSG_RESP_ACK;
		stISPCfg.bFlip = bFlip;
		stISPCfg.bMirror = bMirror;
		s32Ret = W_CfgDumpISP(SS_CFG_INI, &stISPCfg);
		if (s32Ret != W_SUCC) {
			W_LOGE("W_CfgDumpISP fail: %d\n", s32Ret);
			stCommACK.u8Result = W_MSG_RESP_NAK;
		} else {
			pstHandler->stFRConf.stISPCfg = stISPCfg;
		}
	}
EXIT:
	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_CENTERFLIP_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
		return W_FAIL;
	}

	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetBrightness(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_MsgIPCSSCommonCfgACK stACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_U32 u32Brightness;

	stACK.u8Result = W_MSG_RESP_ACK;
	if (!pstHandler) {
		W_LOGE("input is NULL\n");
		stACK.u8Result = W_MSG_RESP_NAK;
	} else {
		if( W_SS_ISP_GetBrightness(&u32Brightness)==W_FALSE){
			stACK.u8Result = W_MSG_RESP_NAK;
		}
	}

	stACK.u8CfgResp = u32Brightness;
	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_BRIGHTNESS_ACK, sizeof(W_ST_MsgIPCSSCommonCfgACK), (W_U8*)&stACK) != W_SUCC){
		return W_FAIL;
	}

	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcSetBrightness(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_BOOL bRet = W_FALSE;
	W_S32 s32Array[16]={0};
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSCommonCfgReq *pstReq = (W_ST_MsgIPCSSCommonCfgReq*)pu8MsgData;

	stCommACK.u8Result = W_MSG_RESP_ACK;
	if (!pstHandler) {
		W_LOGE("input is NULL\n");
		stCommACK.u8Result = W_MSG_RESP_NAK;
	} else {
		s32Array[0] = pstReq->u8CfgReq;
		if(s32Array[0]==W_CFG_DEFAULT_ISP_INVALID_VALUE)
		{
			bRet = W_SS_ISP_SetBrightness(s32Array, 0);
		}
		else
		{
			bRet = W_SS_ISP_SetBrightness(s32Array, 1);
		}
		if(bRet == W_TRUE){
			memcpy(pstHandler->stFRConf.stISPCfg.s32Brightness, s32Array, sizeof(pstHandler->stFRConf.stISPCfg.s32Brightness));
			W_CfgDumpISP(SS_CFG_INI, &pstHandler->stFRConf.stISPCfg);
		}
		else{
			W_LOGI("W_SS_ISP_SetBrightness fail.\n");
			stCommACK.u8Result = W_MSG_RESP_NAK;
		}
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_BRIGHTNESS_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetContrast(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_MsgIPCSSCommonCfgACK stACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_U32 u32Contrast;

	stACK.u8Result = W_MSG_RESP_ACK;
	if (!pstHandler) {
		W_LOGE("input is NULL\n");
		stACK.u8Result = W_MSG_RESP_NAK;
	} else {
		if(W_SS_ISP_GetContrast(&u32Contrast)==W_FALSE){
			stACK.u8Result = W_MSG_RESP_NAK;
		}
	}
	stACK.u8CfgResp = u32Contrast;

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_CONTRAST_ACK, sizeof(W_ST_MsgIPCSSCommonCfgACK), (W_U8*)&stACK) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcSetContrast(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_BOOL bRet = W_FALSE;
	W_S32 s32Array[16]={0};
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSCommonCfgReq *pstReq = (W_ST_MsgIPCSSCommonCfgReq*)pu8MsgData;

	stCommACK.u8Result = W_MSG_RESP_ACK;
	if (!pstHandler) {
		W_LOGE("input is NULL\n");
		stCommACK.u8Result = W_MSG_RESP_NAK;
	} else {
		s32Array[0] = pstReq->u8CfgReq;
		if(s32Array[0]==W_CFG_DEFAULT_ISP_INVALID_VALUE)
		{
			bRet = W_SS_ISP_SetContrast(s32Array, 0);
		}
		else
		{
			bRet = W_SS_ISP_SetContrast(s32Array, 1);
		}
		if(bRet == W_TRUE){
			memcpy(pstHandler->stFRConf.stISPCfg.s32Contrast, s32Array, sizeof(pstHandler->stFRConf.stISPCfg.s32Contrast));
			W_CfgDumpISP(SS_CFG_INI, &pstHandler->stFRConf.stISPCfg);
		}
		else{
			W_LOGI("W_SS_ISP_SetContrast fail.\n");
			stCommACK.u8Result = W_MSG_RESP_NAK;
		}
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_CONTRAST_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}


static W_S32 W_IPCSSMsgProcGetWhiteBalance(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_MsgIPCSSWBLvlParamResp stACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_ISPCfg stIspCfg;

	stACK.u8Result = W_MSG_RESP_ACK;
	if (!pstHandler) {
		W_LOGE("input is NULL\n");
		stACK.u8Result = W_MSG_RESP_NAK;
	} else {
		if(W_SS_ISP_GetWhiteBalance(&stIspCfg)==W_TRUE){
			stACK.stCfg.u8ManualMode = pstHandler->stFRConf.stISPCfg.s32WBMode;
			stACK.stCfg.u32BGain = stIspCfg.s32WBBgain;
			stACK.stCfg.u32RGain = stIspCfg.s32WBRgain;
		}else{
			stACK.u8Result = W_MSG_RESP_NAK;
		}
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_WBLVL_ACK, sizeof(W_ST_MsgIPCSSWBLvlParamResp), (W_U8*)&stACK) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcSetWhiteBalance(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_BOOL bRet = W_FALSE;
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSWBLvlParamReq *pstReq = (W_ST_MsgIPCSSWBLvlParamReq*)pu8MsgData;
	W_ST_ISPCfg stIspCfg;

	stCommACK.u8Result = W_MSG_RESP_ACK;
	if (!pstHandler) {
		W_LOGE("input is NULL\n");
		stCommACK.u8Result = W_MSG_RESP_NAK;
	} else {
		if( (pstReq->stCfg.u8ManualMode==0 || pstReq->stCfg.u8ManualMode==1) &&
			(pstReq->stCfg.u32BGain>=0 && pstReq->stCfg.u32BGain<=255) &&
			(pstReq->stCfg.u32RGain>=0 && pstReq->stCfg.u32RGain<=255)){
				stIspCfg = pstHandler->stFRConf.stISPCfg;
				stIspCfg.s32WBMode = pstReq->stCfg.u8ManualMode;
				stIspCfg.s32WBBgain = pstReq->stCfg.u32BGain;
				stIspCfg.s32WBRgain = pstReq->stCfg.u32RGain;
			if(W_SS_ISP_SetWhiteBalance(&stIspCfg) == W_TRUE){
				pstHandler->stFRConf.stISPCfg = stIspCfg;
				W_CfgDumpISP(SS_CFG_INI, &pstHandler->stFRConf.stISPCfg);
			}
			else{
				W_LOGI("W_SS_ISP_SetWhiteBalance fail.\n");
				stCommACK.u8Result = W_MSG_RESP_NAK;
			}
		}else{
			W_LOGI("invalid white balance parameters, mode:%d, Rgain:%d, Bgain:%d.\n",
				pstReq->stCfg.u8ManualMode, pstReq->stCfg.u32RGain, pstReq->stCfg.u32BGain);
		}

	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_WBLVL_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSReadHue(void *pvArg1, void *pvArg2) { return W_SUCC; }
static W_S32 W_IPCSSMsgProcGetHue(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_MsgIPCSSCommonCfgACK stACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;

	stACK.u8Result = W_MSG_RESP_ACK;
	W_IPCSSReadHue(&pstHandler->stIPCSSConf, &stACK.u8CfgResp);
	stACK.u8CfgResp = 50;

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_HUE_ACK, sizeof(W_ST_MsgIPCSSCommonCfgACK), (W_U8*)&stACK) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSWriteHue(void *pvArg1, W_U8 pvArg2) { return W_SUCC; }
static W_S32 W_IPCSSMsgProcSetHue(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_S32 s32Ret = W_SUCC;
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSCommonCfgReq *pstReq = (W_ST_MsgIPCSSCommonCfgReq*)pu8MsgData;

	s32Ret = W_IPCSSWriteHue(&pstHandler->stIPCSSConf, pstReq->u8CfgReq);
	if(s32Ret != W_SUCC){
		stCommACK.u8Result = W_MSG_RESP_NAK;
	}
	else{
		stCommACK.u8Result = W_MSG_RESP_ACK;
	}
	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_HUE_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetSharpness(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_MsgIPCSSSharpnessResp stResp;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_U32 u32Sharpness;

	stResp.u8Result = W_MSG_RESP_ACK;
	if (!pstHandler) {
		W_LOGE("input is NULL\n");
		stResp.u8Result = W_MSG_RESP_NAK;
	} else {
		if(W_SS_ISP_GetSharpness(&u32Sharpness)==W_FALSE){
			stResp.u8Result = W_MSG_RESP_NAK;
		}
	}
	stResp.stCfg.u8Sharpness = u32Sharpness;
	stResp.stCfg.u8bManualSharpness = 1; // 0-自动, 1-手动

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_SHARPNESS_ACK, sizeof(W_ST_MsgIPCSSSharpnessResp), (W_U8*)&stResp) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcSetSharpness(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_BOOL bRet = W_FALSE;
	W_S32 s32Array[16]={0};
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSSharpnessReq *pstReq = (W_ST_MsgIPCSSSharpnessReq*)pu8MsgData;

	stCommACK.u8Result = W_MSG_RESP_ACK;
	if (!pstHandler) {
		W_LOGE("input is NULL\n");
		stCommACK.u8Result = W_MSG_RESP_NAK;
	} else {
		s32Array[0] = pstReq->stCfg.u8Sharpness;
		if(s32Array[0]==W_CFG_DEFAULT_ISP_INVALID_VALUE)
		{
			bRet = W_SS_ISP_SetSharpness(s32Array, 0);
		}
		else
		{
			bRet = W_SS_ISP_SetSharpness(s32Array, 1);
		}
		if(bRet == W_TRUE){
			memcpy(pstHandler->stFRConf.stISPCfg.s32Sharpness, s32Array, sizeof(pstHandler->stFRConf.stISPCfg.s32Sharpness));
			W_CfgDumpISP(SS_CFG_INI, &pstHandler->stFRConf.stISPCfg);
		}
		else{
			W_LOGI("W_SS_ISP_SetSharpness fail.\n");
			stCommACK.u8Result = W_MSG_RESP_NAK;
		}
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_SHARPNESS_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetSaturation(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_MsgIPCSSCommonCfgACK stACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_U32 u32Saturation;

	stACK.u8Result = W_MSG_RESP_ACK;
	if (!pstHandler) {
		W_LOGE("input is NULL\n");
		stACK.u8Result = W_MSG_RESP_NAK;
	} else {
		if(W_SS_ISP_GetSaturation(&u32Saturation)==W_FALSE){
			stACK.u8Result = W_MSG_RESP_NAK;
		}
	}
	stACK.u8CfgResp = u32Saturation;

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_SATURATION_ACK, sizeof(W_ST_MsgIPCSSCommonCfgACK), (W_U8*)&stACK) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcSetSaturation(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_BOOL bRet = W_FALSE;
	W_S32 s32Array[16]={0};
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSCommonCfgReq *pstReq = (W_ST_MsgIPCSSCommonCfgReq*)pu8MsgData;

	stCommACK.u8Result = W_MSG_RESP_ACK;
	if (!pstHandler) {
		W_LOGE("input is NULL\n");
		stCommACK.u8Result = W_MSG_RESP_NAK;
	} else{
		s32Array[0] = pstReq->u8CfgReq;
		if(s32Array[0]==W_CFG_DEFAULT_ISP_INVALID_VALUE)
		{
			bRet = W_SS_ISP_SetSaturation(s32Array, 0);
		}
		else
		{
			bRet = W_SS_ISP_SetSaturation(s32Array, 1);
		}
		if(bRet == W_TRUE){
			memcpy(pstHandler->stFRConf.stISPCfg.s32Saturation, s32Array, sizeof(pstHandler->stFRConf.stISPCfg.s32Saturation));
			W_CfgDumpISP(SS_CFG_INI, &pstHandler->stFRConf.stISPCfg);
		}
		else{
			W_LOGI("W_SS_ISP_SetSaturation fail.\n");
			stCommACK.u8Result = W_MSG_RESP_NAK;
		}
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_SATURATION_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetLdcMode(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen, W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_MsgIPCSSCommonCfgACK stACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;

	stACK.u8Result = W_MSG_RESP_ACK;
	if (!pstHandler) {
		W_LOGE("input is NULL\n");
		stACK.u8Result = W_MSG_RESP_NAK;
	} else {
		stACK.u8CfgResp = 0;
		if (pstHandler->stFRConf.stISPCfg.bLDC == W_TRUE) {
			stACK.u8CfgResp = 1;
		}
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_LDC_ACK, sizeof(W_ST_MsgIPCSSCommonCfgACK), (W_U8*)&stACK) != W_SUCC){
		return W_FAIL;
	}

	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcSetLdcMode(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen, W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_S32 s32Ret = W_SUCC, s32WDRMode = 0;;
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSCommonCfgReq *pstReq = (W_ST_MsgIPCSSCommonCfgReq*)pu8MsgData;
	W_ST_ISPCfg stISPCfg = pstHandler->stFRConf.stISPCfg;

	stCommACK.u8Result = W_MSG_RESP_ACK;
	if (pstReq->u8CfgReq != stISPCfg.bLDC)
	{
		stISPCfg.bLDC = pstReq->u8CfgReq ? W_TRUE : W_FALSE;
#if 1
        if(W_SS_ISP_SetLdc(stISPCfg.bLDC) == W_TRUE)
        {
            s32Ret = W_CfgDumpISP(SS_CFG_INI, &stISPCfg);
			if (s32Ret != W_SUCC) {
				W_LOGE("W_CfgDumpISP fail: %d\n", s32Ret);
				stCommACK.u8Result = W_MSG_RESP_NAK;
			}
			else{
				pstHandler->stFRConf.stISPCfg = stISPCfg;
			}
        }
        else
        {
            W_LOGE("W_SS_ISP_SetLdc fail\n");
            stCommACK.u8Result = W_MSG_RESP_NAK;
        }
#else
		W_SS_Media_Stop();
		W_SS_ISP_Stop();
		W_SS_Video_Stop();
		if (W_TRUE != W_SS_Video_Start(&pstHandler->stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_MAIN], &pstHandler->stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_SUB],
								&pstHandler->stFRConf.stAlarmCfg, &stISPCfg)) {
			W_LOGE("W_SS_Video_Start fail\n");
			stCommACK.u8Result = W_MSG_RESP_NAK;
		}
		else
		{
			W_SS_ISP_Start(&pstHandler->stFRConf.stISPCfg, &pstHandler->stFRConf.stDNCfg);
			W_SS_OSD_Refresh(&pstHandler->stFRConf.stOSDCfg);
			s32Ret = W_CfgDumpISP(SS_CFG_INI, &stISPCfg);
			if (s32Ret != W_SUCC) {
				W_LOGE("W_CfgDumpISP fail: %d\n", s32Ret);
				stCommACK.u8Result = W_MSG_RESP_NAK;
			}
			else{
				W_SS_Media_Start(&pstHandler->stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_MAIN], &pstHandler->stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_SUB], &pstHandler->stFRConf.stAudEncCfg);
				pstHandler->stFRConf.stISPCfg = stISPCfg;
			}
		}
#endif
	}
	W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_LDC_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK);

	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetWDRMode(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_MsgIPCSSCommonCfgACK stACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;

	stACK.u8Result = W_MSG_RESP_ACK;
#if 1
	stACK.u8CfgResp = 0;
#else
	if (!pstHandler) {
		W_LOGE("input is NULL\n");
		stACK.u8Result = W_MSG_RESP_NAK;
	} else {
		stACK.u8CfgResp = 1;
		if (pstHandler->stFRConf.stISPCfg.s32WDRMode == 0) {
			stACK.u8CfgResp = 0;
		}
	}
#endif

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_WDRMODE_ACK, sizeof(W_ST_MsgIPCSSCommonCfgACK), (W_U8*)&stACK) != W_SUCC){
		return W_FAIL;
	}

	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcSetWDRMode(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_S32 s32Ret = W_SUCC, s32WDRMode = 0;;
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSCommonCfgReq *pstReq = (W_ST_MsgIPCSSCommonCfgReq*)pu8MsgData;
	W_ST_ISPCfg stISPCfg = pstHandler->stFRConf.stISPCfg;

#if 1
    stCommACK.u8Result = W_MSG_RESP_ACK;
#else
	stISPCfg.s32WDRMode = 0;
	if (pstReq->u8CfgReq) {
		stISPCfg.s32WDRMode = 1;
	}

	//由于配置宽动态需要切换iqBin, 导致参数跟iqBin一致, 所以需要刷新整个ISP参数(包括设置宽动态模式)
	s32Ret = W_SS_ISP_RefreshImageConfig(&stISPCfg);
	if(s32Ret != W_TRUE){
		stCommACK.u8Result = W_MSG_RESP_NAK;
	}
	else{
		stCommACK.u8Result = W_MSG_RESP_ACK;
		s32Ret = W_CfgDumpISP(SS_CFG_INI, &stISPCfg);
		if (s32Ret) {
			W_LOGE("W_CfgDumpISP failed, s32Ret = %d\n", s32Ret);
			stCommACK.u8Result = W_MSG_RESP_NAK;
		} else {
			pstHandler->stFRConf.stISPCfg = stISPCfg;
		}
	}
#endif
	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_WDRMODE_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
		return W_FAIL;
	}

	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetImgScene(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_MsgIPCSSCommonCfgACK stACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;

	stACK.u8Result = W_MSG_RESP_ACK;
	if (!pstHandler) {
		W_LOGE("input is NULL\n");
		stACK.u8Result = W_MSG_RESP_NAK;
	} else {
		stACK.u8CfgResp = pstHandler->stFRConf.stISPCfg.s32Scene;
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_SCENE_ACK, sizeof(W_ST_MsgIPCSSCommonCfgACK), (W_U8*)&stACK) != W_SUCC){
		return W_FAIL;
	}

	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcSetImgScene(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_S32 s32Ret = W_SUCC;
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSCommonCfgReq *pstReq = (W_ST_MsgIPCSSCommonCfgReq*)pu8MsgData;
	W_ST_ISPCfg stISPCfg = pstHandler->stFRConf.stISPCfg;

	stISPCfg.s32Scene = pstReq->u8CfgReq;

	s32Ret = W_SS_ISP_SetScene(&stISPCfg);
	if(s32Ret != W_TRUE){
		stCommACK.u8Result = W_MSG_RESP_NAK;
	}
	else{
		stCommACK.u8Result = W_MSG_RESP_ACK;
		s32Ret = W_CfgDumpISP(SS_CFG_INI, &stISPCfg);
		if (s32Ret) {
			W_LOGE("W_CfgDumpISP failed, s32Ret = %d\n", s32Ret);
			stCommACK.u8Result = W_MSG_RESP_NAK;
		} else {
			pstHandler->stFRConf.stISPCfg = stISPCfg;
		}
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_SCENE_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
		return W_FAIL;
	}

	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetEvComp(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_MsgIPCSSCommonIntCfgACK stACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;

	stACK.u8Result = W_MSG_RESP_ACK;
	if (!pstHandler) {
		W_LOGE("input is NULL\n");
		stACK.u8Result = W_MSG_RESP_NAK;
	} else {
		stACK.s32CfgResp = pstHandler->stFRConf.stISPCfg.s32EvComp;
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_EV_COMP_ACK, sizeof(W_ST_MsgIPCSSCommonIntCfgACK), (W_U8*)&stACK) != W_SUCC){
		return W_FAIL;
	}

	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcSetEvComp(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
    W_S32 s32Ret = W_SUCC;
    W_ST_MsgIPCSSCommonACK stCommACK;
    W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
    W_ST_MsgIPCSSCommonIntCfgReq *pstReq = (W_ST_MsgIPCSSCommonIntCfgReq*)pu8MsgData;
    W_ST_ISPCfg stISPCfg = pstHandler->stFRConf.stISPCfg;

    if(pstReq->s32CfgReq != stISPCfg.s32EvComp)
    {
        s32Ret = W_SS_ISP_SetEvComp(pstReq->s32CfgReq);
        if(s32Ret != W_TRUE){
            stCommACK.u8Result = W_MSG_RESP_NAK;
        }
        else{
            stCommACK.u8Result = W_MSG_RESP_ACK;
            stISPCfg.s32EvComp = pstReq->s32CfgReq;
            s32Ret = W_CfgDumpISP(SS_CFG_INI, &stISPCfg);
            if (s32Ret) {
                W_LOGE("W_CfgDumpISP failed, s32Ret = %d\n", s32Ret);
                stCommACK.u8Result = W_MSG_RESP_NAK;
            } else {
                pstHandler->stFRConf.stISPCfg = stISPCfg;
            }
        }
    }
    else
    {
        stCommACK.u8Result = W_MSG_RESP_ACK;
    }

    if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_EV_COMP_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
        return W_FAIL;
    }

    return W_SUCC;
}

static W_VOID W_DumpOSDParams(W_ST_MsgIPCSSOSDParams *pstOSDParams)
{
	int i;
	for (i = 0; i < pstOSDParams->s32OSDNum; i++) {
		W_LOGI("osd[%d].enable = %d\n", i, pstOSDParams->astOSDParam[i].bEnable);
		W_LOGI("osd[%d].s32PosX = %d\n", i, pstOSDParams->astOSDParam[i].s32PosX);
		W_LOGI("osd[%d].s32PosY = %d\n", i, pstOSDParams->astOSDParam[i].s32PosY);
		W_LOGI("osd[%d].s32Width = %d\n", i, pstOSDParams->astOSDParam[i].s32Width);
		W_LOGI("osd[%d].s32Height = %d\n", i, pstOSDParams->astOSDParam[i].s32Height);
		W_LOGI("osd[%d].s32FontSize = %d\n", i, pstOSDParams->astOSDParam[i].s32FontSize);
		W_LOGI("osd[%d].au8Type = \"%s\"\n", i, pstOSDParams->astOSDParam[i].au8Type);
		W_LOGI("osd[%d].au8Content = \"%s\"\n", i, pstOSDParams->astOSDParam[i].au8Content);
	}
}

static W_S32 W_IPCSSReadOSDParams(W_VOID *pvUserParam, W_ST_MsgIPCSSOSDParams *pstParam)
{
	W_S32 s32Ret = 0;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSOSDParam *pstOSDParam = NULL;
	W_ST_OSDCfg stCfg = {0};
	W_ST_OSDCfg *pstCfg = &stCfg;

	if (!pstHandler || !pstParam) {
		W_LOGE("input is NULL\n");
		return W_FAIL;
	}

	s32Ret = W_CfgParseOSD(SS_CFG_INI, pstCfg);
	if(s32Ret != W_SUCC){
		W_LOGE("fail at: W_CfgParseOSD, errno=%d\n",s32Ret);
		return W_FAIL;
	}

	int i = 0;
	int num = 0;
	for (i = 0; i < pstCfg->osdnum; i++) {
		/* v0.1 只支持 time类型和 text类型的设置 */
		if (0 == strcmp((char *)pstCfg->osdRgn[i].cntType, "image")) {
			continue;
		}

		pstOSDParam = &(pstParam->astOSDParam[num]);

		pstOSDParam->bEnable = pstCfg->osdRgn[i].enable;
		pstOSDParam->s32PosX = pstCfg->osdRgn[i].positonX;
		pstOSDParam->s32PosY = pstCfg->osdRgn[i].positonY;
		pstOSDParam->s32Width = pstCfg->osdRgn[i].width;
		pstOSDParam->s32Height = pstCfg->osdRgn[i].height;
		pstOSDParam->s32FontSize = pstCfg->osdRgn[i].fontSize;
		memset(pstOSDParam->au8Type, 0, sizeof(pstOSDParam->au8Type));
		strncpy((char *)pstOSDParam->au8Type, (char *)pstCfg->osdRgn[i].cntType, sizeof(pstOSDParam->au8Type));
		pstOSDParam->au8Type[sizeof(pstOSDParam->au8Type)- 1] = '\0';

		memset(pstOSDParam->au8Content, 0, sizeof(pstOSDParam->au8Content));
		strncpy((char *)pstOSDParam->au8Content, (char *)pstCfg->osdRgn[i].content, sizeof(pstOSDParam->au8Content));
		pstOSDParam->au8Content[sizeof(pstOSDParam->au8Content) - 1] = '\0';
		num++;
	}

	pstParam->s32OSDNum = num;

	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetOSDParams(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_S32 s32Ret = W_SUCC;
	W_ST_MsgIPCSSOSDParamsResp stResp;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;

	s32Ret = W_IPCSSReadOSDParams(pstHandler, &stResp.stCfg);
	if(s32Ret != W_SUCC){
		stResp.u8Result = W_MSG_RESP_NAK;
	}
	else{
		stResp.u8Result = W_MSG_RESP_ACK;
		W_LOGI("========== read osd params ==========\n");
		W_DumpOSDParams(&stResp.stCfg);
		W_LOGI("=====================================\n");
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_OSD_PARAMS_ACK, sizeof(W_ST_MsgIPCSSOSDParamsResp), (W_U8*)&stResp) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSWriteOSDParams(W_VOID *pvUserParam, W_ST_MsgIPCSSOSDParams *pstParam)
{
	W_S32 s32Ret = 0;
	W_S32 i = 0;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_OSDCfg *pstCfg = NULL;
	W_ST_MsgIPCSSOSDParam *pstOSDParam = NULL;
	char *pc = NULL;

	if (!pstHandler || !pstParam) {
		W_LOGE("input is NULL\n");
		return W_FAIL;
	}

	if(pstParam->s32OSDNum>W_MAX_OSD_NUM) {
		W_LOGE("osd number is exceed.\n");
		return W_FAIL;
	}

	pstCfg = &pstHandler->stFRConf.stOSDCfg;
	pstCfg->osdnum = pstParam->s32OSDNum;
	for (i = 0; i < pstParam->s32OSDNum; i++) {
		pstOSDParam = &(pstParam->astOSDParam[i]);

		pstCfg->osdRgn[i].enable = pstOSDParam->bEnable;
		if(pstOSDParam->s32PosX<2560 && pstOSDParam->s32PosY<1440){
			pstCfg->osdRgn[i].positonX = pstOSDParam->s32PosX;
			pstCfg->osdRgn[i].positonY = pstOSDParam->s32PosY;
		}
		pstCfg->osdRgn[i].width = pstOSDParam->s32Width;
		pstCfg->osdRgn[i].height = pstOSDParam->s32Height;
		pstCfg->osdRgn[i].fontSize = pstOSDParam->s32FontSize;
		memset(pstCfg->osdRgn[i].cntType, 0, sizeof(pstCfg->osdRgn[i].cntType));
		strncpy((char *)pstCfg->osdRgn[i].cntType, (char *)pstOSDParam->au8Type, sizeof(pstCfg->osdRgn[i].cntType));
		pstCfg->osdRgn[i].cntType[sizeof(pstCfg->osdRgn[i].cntType)- 1] = '\0';

		if(strlen((char *)pstOSDParam->au8Content)==0) {
			W_LOGE("osd content is null.\n");
			return W_FAIL;
		}
		memset(pstCfg->osdRgn[i].content, 0, sizeof(pstCfg->osdRgn[i].content));
		strncpy((char *)pstCfg->osdRgn[i].content, (char *)pstOSDParam->au8Content, sizeof(pstCfg->osdRgn[i].content));
		pstCfg->osdRgn[i].content[sizeof(pstCfg->osdRgn[i].content) - 1] = '\0';
		pc = strchr((char *)pstCfg->osdRgn[i].content, '\r');
		if (pc)
			*pc = '\0';
		pc = strchr((char *)pstCfg->osdRgn[i].content, '\n');
		if (pc)
			*pc = '\0';
	}

	s32Ret = W_SS_OSD_Refresh(pstCfg);
	if (s32Ret != W_TRUE) {
		W_LOGE("W_Video_VencRestart fail: %d\n", s32Ret);
		return W_FAIL;
	}

	s32Ret = W_CfgDumpOSD(SS_CFG_INI, pstCfg);
	if (s32Ret != W_SUCC) {
		W_LOGE("W_CfgDumpOSD fail: %d\n", s32Ret);
		return W_FAIL;
	}

	return W_SUCC;
}

static W_S32 W_OsdParamsSort(const W_ST_MsgIPCSSOSDParams *pstSrc, W_ST_MsgIPCSSOSDParams *pstDst)
{
	W_S32 i = 0, j = 0;
	W_S32 timeIdx = -1;

	if (!pstSrc || !pstDst) {
		W_LOGE("input is NULL\n");
		return W_FAIL;
	}

	for (i = 0; i < pstSrc->s32OSDNum; i++) {
		if (pstSrc->astOSDParam[i].bEnable &&
			!strcmp((const char *)pstSrc->astOSDParam[i].au8Type, "time")) {
			timeIdx = i;
			break;
		}
	}

	/* 未找到 time，或 time 本来就在第 0 个，直接保持原顺序 */
	if (timeIdx <= 0) {
		memcpy(pstDst, pstSrc, sizeof(W_ST_MsgIPCSSOSDParams));
		return W_SUCC;
	}

	/* [0]: 时间 */
	pstDst->s32OSDNum = pstSrc->s32OSDNum;
	memcpy(&pstDst->astOSDParam[0], &pstSrc->astOSDParam[timeIdx], sizeof(W_ST_MsgIPCSSOSDParam));
	for (i = 0, j = 1; i < pstSrc->s32OSDNum; i++) {
		if (i != timeIdx) {
			memcpy(&pstDst->astOSDParam[j++], &pstSrc->astOSDParam[i], sizeof(W_ST_MsgIPCSSOSDParam));
		}
	}

	return W_SUCC;
}


static W_S32 W_IPCSSMsgProcSetOSDParams(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_S32 s32Ret = W_SUCC;
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSOSDParamsReq *pstReq = (W_ST_MsgIPCSSOSDParamsReq*)pu8MsgData;
	W_ST_MsgIPCSSOSDParams stOsdParams = {0};

	W_OsdParamsSort(&pstReq->stCfg, &stOsdParams);
	W_LOGI("########### write osd params ###########\n");
	W_DumpOSDParams(&stOsdParams);
	W_LOGI("########################################\n");
	s32Ret = W_IPCSSWriteOSDParams(pstHandler, &stOsdParams);
	if (s32Ret != W_SUCC) {
		stCommACK.u8Result = W_MSG_RESP_NAK;
	} else {
		stCommACK.u8Result = W_MSG_RESP_ACK;
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_OSD_PARAMS_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_VOID W_DumpVideoParams(W_ST_MsgIPCSSVideoParams *pstVideoParams)
{
	W_LOGI("u32Channel = %u\n", pstVideoParams->u32Channel);
	W_LOGI("u32Width = %u\n", pstVideoParams->u32Width);
	W_LOGI("u32Height = %u\n", pstVideoParams->u32Height);
	W_LOGI("u32BitrateCtl = %u\n", pstVideoParams->u32BitrateCtl);
	W_LOGI("u32MaxBitrate = %u\n", pstVideoParams->u32MaxBitrate);
	W_LOGI("u32MaxQP = %u\n", pstVideoParams->u32MaxQP);
	W_LOGI("u32MinQP = %u\n", pstVideoParams->u32MinQP);
	W_LOGI("u32FPS = %u\n", pstVideoParams->u32FPS);
	W_LOGI("u32Profile = %u\n", pstVideoParams->u32Profile);
	W_LOGI("u32GOP = %u\n", pstVideoParams->u32GOP);
	int i;
	for (i = 0; i < pstVideoParams->s32ResolutionNum; i++) {
		W_LOGI("resulotion[%d] = {%u x %u}\n", i, pstVideoParams->a2u8Resolution[i][0], pstVideoParams->a2u8Resolution[i][1]);
	}
}

static W_VOID W_DumpAudioParams(W_ST_MsgIPCSSAudioParams *pstAudioParams)
{
	W_LOGI("s32EncType = %u\n", pstAudioParams->s32EncType);
	W_LOGI("s32SampleRate = %u\n", pstAudioParams->s32SampleRate);
	W_LOGI("s32InputVolume = %u\n", pstAudioParams->s32InputVolume);
	W_LOGI("s32OutputVolume = %u\n", pstAudioParams->s32OutputVolume);
	W_LOGI("bInputMuteOn = %u\n", pstAudioParams->bInputMuteOn);
	W_LOGI("bOutPutMuteOn = %u\n", pstAudioParams->bOutPutMuteOn);
}

static W_S32 W_IPCSSReadVideoParams(W_VOID *pvUserParam, W_ST_MsgIPCSSVideoParams *pstVideoParams)
{
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_VidEncCfg *pstVideoConf = NULL;
	W_S32 s32VencChn = 0;
	W_S32 i;

	if (!pstHandler || !pstVideoParams) {
		W_LOGE("input is NULL\n");
		return W_FAIL;
	}

	/* channel:
	 * <0: 主流
	 * <1: 辅流
	 **/
	if (pstVideoParams->u32Channel > W_VIDEO_CHN_ID_MAX) {
		W_LOGE("stream input channel = %u is invalid!\n", pstVideoParams->u32Channel);
		return W_FAIL;
	}
	/* MAIN=0, SUB=1 */
	s32VencChn = pstVideoParams->u32Channel;
	pstVideoConf = &pstHandler->stFRConf.stVidEncCfg[s32VencChn];
	W_LOGI("pstHandler: %p, vidCfg[%d]: %p\n", pstHandler, s32VencChn, pstVideoConf);

	pstVideoParams->u32Width = pstVideoConf->s32Width;
	pstVideoParams->u32Height = pstVideoConf->s32Height;
	pstVideoParams->u32BitrateCtl = pstVideoConf->s32BitrateControl;
	pstVideoParams->u32MaxBitrate = pstVideoConf->s32Bitrate;
	pstVideoParams->u32MaxQP = pstVideoConf->s32H264MaxQP;
	pstVideoParams->u32MinQP = pstVideoConf->s32H264MinQP;
	pstVideoParams->u32FPS = pstVideoConf->s32FPS;
	pstVideoParams->u32Profile = pstVideoConf->s32H264Profile;
	pstVideoParams->u32GOP = pstVideoConf->s32Gop;
	pstVideoParams->s32ResolutionNum = pstVideoConf->s32ResolutionNum;
	for (i = 0; i < pstVideoParams->s32ResolutionNum; i++) {
		pstVideoParams->a2u8Resolution[i][0] = pstVideoConf->a2s32Resolution[i][0];
		pstVideoParams->a2u8Resolution[i][1] = pstVideoConf->a2s32Resolution[i][1];
	}

	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetVideoParams(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_S32 s32Ret = W_SUCC;
	W_ST_MsgIPCSSVideoParamsResp stResp;
	W_ST_MsgIPCSSVideoParamsResp *pstResp = (W_ST_MsgIPCSSVideoParamsResp *) pu8MsgData;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;

	stResp.stCfg.u32Channel = pstResp->stCfg.u32Channel;
	s32Ret = W_IPCSSReadVideoParams(pstHandler, &stResp.stCfg);
	if(s32Ret != W_SUCC){
		stResp.u8Result = W_MSG_RESP_NAK;
	}
	else{
		stResp.u8Result = W_MSG_RESP_ACK;
		// W_LOGI("========== read video params ==========\n");
		// W_DumpVideoParams(&stResp.stCfg);
		// W_LOGI("=======================================\n\n");
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_VIDEO_PARAM_ACK, sizeof(W_ST_MsgIPCSSVideoParamsResp), (W_U8*)&stResp) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSReadVideoParamsV2(W_VOID *pvUserParam, W_ST_MsgIPCSSVideoParamsV2 *pstVideoParams)
{
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_VidEncCfg *pstVideoConf = NULL;
	W_S32 s32VencChn = 0;
	W_S32 i;

	if (!pstHandler || !pstVideoParams) {
		W_LOGE("input is NULL\n");
		return W_FAIL;
	}

	/* channel:
	 * <0: 主流
	 * <1: 辅流
	 **/
	if (pstVideoParams->u32Channel > W_VIDEO_CHN_ID_MAX) {
		W_LOGE("stream input channel = %u is invalid!\n", pstVideoParams->u32Channel);
		return W_FAIL;
	}
	/* MAIN=0, SUB=1 */
	s32VencChn = pstVideoParams->u32Channel;
	pstVideoConf = &pstHandler->stFRConf.stVidEncCfg[s32VencChn];
	W_LOGD("pstHandler: %p, vidCfg[%d]: %p\n", pstHandler, s32VencChn, pstVideoConf);

	pstVideoParams->u32Width = pstVideoConf->s32Width;
	pstVideoParams->u32Height = pstVideoConf->s32Height;
	pstVideoParams->u32BitrateCtl = pstVideoConf->s32BitrateControl;
	pstVideoParams->u32MaxBitrate = pstVideoConf->s32Bitrate;
	pstVideoParams->u32MaxQP = pstVideoConf->s32H264MaxQP;
	pstVideoParams->u32MinQP = pstVideoConf->s32H264MinQP;
	pstVideoParams->u32FPS = pstVideoConf->s32FPS;
	pstVideoParams->u32Profile = pstVideoConf->s32H264Profile;
	pstVideoParams->u32GOP = pstVideoConf->s32Gop;
	pstVideoParams->s32ResolutionNum = pstVideoConf->s32ResolutionNum;
	for (i = 0; i < pstVideoParams->s32ResolutionNum; i++) {
		pstVideoParams->a2u8Resolution[i][0] = pstVideoConf->a2s32Resolution[i][0];
		pstVideoParams->a2u8Resolution[i][1] = pstVideoConf->a2s32Resolution[i][1];
	}

	if(pstVideoConf->s32EncType==W_PT_H265_PLUS)
		snprintf(pstVideoParams->s8Format, sizeof(pstVideoParams->s8Format)-1, "h265+");
	else if(pstVideoConf->s32EncType==W_PT_H265)
		snprintf(pstVideoParams->s8Format, sizeof(pstVideoParams->s8Format)-1, "h265");
	else
		snprintf(pstVideoParams->s8Format, sizeof(pstVideoParams->s8Format)-1, "h264");

	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetVideoParamsV2(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_S32 s32Ret = W_SUCC;
	W_ST_MsgIPCSSVideoParamsV2Resp stResp;
	W_ST_MsgIPCSSVideoParamsV2Resp *pstResp = (W_ST_MsgIPCSSVideoParamsV2Resp *) pu8MsgData;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;

	stResp.stCfg.u32Channel = pstResp->stCfg.u32Channel;
	s32Ret = W_IPCSSReadVideoParamsV2(pstHandler, &stResp.stCfg);
	if(s32Ret != W_SUCC){
		stResp.u8Result = W_MSG_RESP_NAK;
	}
	else{
		stResp.u8Result = W_MSG_RESP_ACK;
		// W_LOGI("========== read video params ==========\n");
		// W_DumpVideoParams(&stResp.stCfg);
		// W_LOGI("=======================================\n\n");
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_VIDEO_PARAM_V2_ACK, sizeof(W_ST_MsgIPCSSVideoParamsV2Resp), (W_U8*)&stResp) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcSetVideoParams(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSVideoParamsReq *pstReq = (W_ST_MsgIPCSSVideoParamsReq*)pu8MsgData;

	stCommACK.u8Result = W_MSG_RESP_ACK;

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_VIDEO_PARAM_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSWriteVideoParamsV2(W_VOID *pvUserParam, W_ST_MsgIPCSSVideoParamsV2 *pstVideoParams)
{
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_VidEncCfg stOldVideoConf = {0}, stNewVideoConf={0};
	W_ST_VidEncCfg *pstOldVideoConf = &stOldVideoConf;
	W_S32 s32VencChn = 0;
	W_S32 s32Ret = W_FAIL;

	if (!pstHandler || !pstVideoParams) {
		W_LOGE("input is NULL\n");
		return W_FAIL;
	}

	/* channel:
	 * <0: 主流
	 * <1: 辅流
	 **/
	if (pstVideoParams->u32Channel > W_VIDEO_CHN_ID_MAX) {
		W_LOGE("stream input channel = %u is invalid!\n", pstVideoParams->u32Channel);
		return W_FAIL;
	}
	/* MAIN=0, SUB=1 */
	s32VencChn = pstVideoParams->u32Channel;

	memcpy(pstOldVideoConf, &pstHandler->stFRConf.stVidEncCfg[s32VencChn], sizeof(W_ST_VidEncCfg));

	/* 超出最大 w x h  */
	if (pstVideoParams->u32Width > pstOldVideoConf->a2s32Resolution[W_VIDEO_CHN_ID_MAIN][0]
		|| pstVideoParams->u32Height > pstOldVideoConf->a2s32Resolution[W_VIDEO_CHN_ID_MAIN][1]) {
		W_LOGE("%ux%u > %dx%d\n", pstVideoParams->u32Width, pstVideoParams->u32Height,
			pstOldVideoConf->a2s32Resolution[W_VIDEO_CHN_ID_MAIN][0], pstOldVideoConf->a2s32Resolution[W_VIDEO_CHN_ID_MAIN][1]);
		return W_FAIL;
	}

	memcpy(&stNewVideoConf, &pstHandler->stFRConf.stVidEncCfg[s32VencChn], sizeof(W_ST_VidEncCfg));
	stNewVideoConf.s32EncType 		= (strcmp(pstVideoParams->s8Format, "h265+")==0) ? W_PT_H265_PLUS :
        ((strcmp(pstVideoParams->s8Format, "h265")==0) ? W_PT_H265 : W_PT_H264);
	stNewVideoConf.s32Width 			= pstVideoParams->u32Width;
	stNewVideoConf.s32Height 		= pstVideoParams->u32Height;
	stNewVideoConf.s32BitrateControl = pstVideoParams->u32BitrateCtl;
	stNewVideoConf.s32Bitrate 		= pstVideoParams->u32MaxBitrate;
	stNewVideoConf.s32H264MaxQP 		= pstVideoParams->u32MaxQP;
	stNewVideoConf.s32H264MinQP 		= pstVideoParams->u32MinQP;
	stNewVideoConf.s32FPS 			= pstVideoParams->u32FPS;
	stNewVideoConf.s32H264Profile 	= pstVideoParams->u32Profile ;
	stNewVideoConf.s32Gop 			= pstVideoParams->u32GOP;
	memcpy(&pstHandler->stFRConf.stVidEncCfg[s32VencChn], &stNewVideoConf, sizeof(W_ST_VidEncCfg));

#if 1
    if( (stNewVideoConf.s32Width != pstOldVideoConf->s32Width) ||
        (stNewVideoConf.s32Height != pstOldVideoConf->s32Height))
    {
        W_SS_OSD_Stop();
    }

    if(0 == W_SS_Video_SetParams(&pstHandler->stFRConf.stVidEncCfg[0], &pstHandler->stFRConf.stVidEncCfg[1]))
    {

        if(stNewVideoConf.s32EncType != stOldVideoConf.s32EncType)
        {
            W_SS_Media_Stop();
            W_SS_Media_Start(&pstHandler->stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_MAIN],
                &pstHandler->stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_SUB], &pstHandler->stFRConf.stAudEncCfg);
        }

        if( (stNewVideoConf.s32Width != pstOldVideoConf->s32Width) ||
            (stNewVideoConf.s32Height != pstOldVideoConf->s32Height))
        {
            W_SS_OSD_Start(&pstHandler->stFRConf.stOSDCfg);
        }

        s32Ret = W_CfgDumpVideo(SS_CFG_INI, pstHandler->stFRConf.stVidEncCfg, pstHandler->stFRConf.s32VidCnt);
        if (s32Ret != W_SUCC) {
            W_LOGE("W_CfgDumpVideo fail: %d\n", s32Ret);
            memcpy(&pstHandler->stFRConf.stVidEncCfg[s32VencChn], pstOldVideoConf, sizeof(W_ST_VidEncCfg));
            return W_FAIL;
        }

        return W_SUCC;
    }

    W_LOGE("W_SS_Video_setParams fail.\n");
    return W_FAIL;
#else
	memcpy(&pstHandler->stFRConf.stVidEncCfg[s32VencChn], &stNewVideoConf, sizeof(W_ST_VidEncCfg));

	W_SS_Media_Stop();
	W_SS_ISP_Stop();
	W_SS_Video_Stop();
	if (W_TRUE != W_SS_Video_Start(&pstHandler->stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_MAIN], &pstHandler->stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_SUB],
                            &pstHandler->stFRConf.stAlarmCfg, &pstHandler->stFRConf.stISPCfg)) {
		W_LOGE("W_SS_Video_Start fail\n");
		memcpy(&pstHandler->stFRConf.stVidEncCfg[s32VencChn], pstOldVideoConf, sizeof(W_ST_VidEncCfg));
		return W_FAIL;
	}
	W_SS_ISP_Start(&pstHandler->stFRConf.stISPCfg, &pstHandler->stFRConf.stDNCfg);

	W_SS_OSD_Refresh(&pstHandler->stFRConf.stOSDCfg);

	s32Ret = W_CfgDumpVideo(SS_CFG_INI, pstHandler->stFRConf.stVidEncCfg, pstHandler->stFRConf.s32VidCnt);
	if (s32Ret != W_SUCC) {
		W_LOGE("W_CfgDumpVideo fail: %d\n", s32Ret);
		return W_FAIL;
	}
	W_SS_Media_Start(&pstHandler->stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_MAIN], &pstHandler->stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_SUB], &pstHandler->stFRConf.stAudEncCfg);

	return W_SUCC;
#endif
}

static W_S32 W_IPCSSMsgProcSetVideoParamsV2(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_S32 s32Ret = W_SUCC;
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSVideoParamsV2Req *pstReq = (W_ST_MsgIPCSSVideoParamsV2Req*)pu8MsgData;

	// W_LOGI("########### write video params ###########\n");
	// W_DumpVideoParams(&pstReq->stCfg);
	// W_LOGI("##########################################\n\n");
	s32Ret = W_IPCSSWriteVideoParamsV2(pstHandler, &pstReq->stCfg);
	if (s32Ret != W_SUCC) {
		stCommACK.u8Result = W_MSG_RESP_NAK;
	} else {
		stCommACK.u8Result = W_MSG_RESP_ACK;
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_VIDEO_PARAM_V2_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}


static W_S32 W_IPCSSReadAudioParams(W_VOID *pvUserParam, W_ST_MsgIPCSSAudioParams *pstAudioParams)
{
	W_S32 s32Ret = 0;
	W_ST_AudEncCfg stAudioConf = {0};
	W_ST_AudEncCfg *pstAudioConf = &stAudioConf;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;

	if (!pstHandler || !pstAudioParams) {
		W_LOGE("input is NULL\n");
		return W_FAIL;
	}

	s32Ret = W_CfgParseAudio(SS_CFG_INI, pstAudioConf);
	if(s32Ret != W_SUCC){
		W_LOGE("fail at: W_CfgParseAudio, errno=%d\n",s32Ret);
		return W_FAIL;
	}

	pstAudioParams->s32EncType = pstAudioConf->s32EncType;
	pstAudioParams->s32SampleRate = pstAudioConf->s32SampleRate;
	pstAudioParams->s32InputVolume = pstAudioConf->s32InputVolume;
	pstAudioParams->s32OutputVolume = pstAudioConf->s32OutputVolume;
	pstAudioParams->bInputMuteOn = pstAudioConf->bInputMuteOn;
	pstAudioParams->bOutPutMuteOn = pstAudioConf->bOutPutMuteOn;

	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcGetAudioParams(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_S32 s32Ret = W_SUCC;
	W_ST_MsgIPCSSAudioParamsResp stResp;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;

	s32Ret = W_IPCSSReadAudioParams(pstHandler, &stResp.stCfg);
	if(s32Ret != W_SUCC){
		stResp.u8Result = W_MSG_RESP_NAK;
	}
	else{
		stResp.u8Result = W_MSG_RESP_ACK;
		// W_LOGI("========== read audio params ==========\n");
		// W_DumpAudioParams(&stResp.stCfg);
		// W_LOGI("=======================================\n\n");
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_AUDIO_PARAM_ACK, sizeof(W_ST_MsgIPCSSAudioParamsResp), (W_U8*)&stResp) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_IPCSSVerifyAudioParams(W_ST_MsgIPCSSAudioParams *pstAudioParams)
{
	if(NULL == pstAudioParams){
		return W_ERR_COMM_ILLEGAL_PARAM;
	}

	if (pstAudioParams->s32SampleRate >= W_IPCSS_AU_SAMPERATE_BUTT || pstAudioParams->s32SampleRate < 0) {
		W_LOGE("s32SampleRate = %u\n", pstAudioParams->s32SampleRate);
		return W_ERR_COMM_ILLEGAL_PARAM;
	}

	if (pstAudioParams->s32EncType != W_PT_G711A && pstAudioParams->s32EncType != W_PT_G711U) {
		W_LOGE("s32EncType = %u\n", pstAudioParams->s32EncType);
		return W_ERR_COMM_ILLEGAL_PARAM;
	}

	if (pstAudioParams->s32InputVolume > 100 || pstAudioParams->s32InputVolume < 0) {
		W_LOGE("s32InputVolume = %u\n", pstAudioParams->s32InputVolume);
		return W_ERR_COMM_ILLEGAL_PARAM;
	}

	if (pstAudioParams->s32OutputVolume > 100 || pstAudioParams->s32OutputVolume < 0) {
		W_LOGE("s32OutputVolume = %u\n", pstAudioParams->s32OutputVolume);
		return W_ERR_COMM_ILLEGAL_PARAM;
	}

	if (pstAudioParams->bInputMuteOn > 1 || pstAudioParams->bInputMuteOn < 0) {
		W_LOGE("bInputMuteOn = %u\n", pstAudioParams->bInputMuteOn);
		return W_ERR_COMM_ILLEGAL_PARAM;
	}

	if (pstAudioParams->bOutPutMuteOn > 1 || pstAudioParams->bOutPutMuteOn < 0) {
		W_LOGE("bOutPutMuteOn = %u\n", pstAudioParams->bOutPutMuteOn);
		return W_ERR_COMM_ILLEGAL_PARAM;
	}

	return W_SUCC;
}

static W_S32 W_Audio_SetParam(W_ST_AudEncCfg *pstAudioConf)
{
#if W_SS_ENABLE_AUDIO
    W_SS_Audio_Stop();
    return W_SS_Audio_Start(pstAudioConf->s32EncType, pstAudioConf->s32SampleRate, pstAudioConf->s32InputVolume);
#else
    return 0;
#endif
}

static W_S32 W_IPCSSWriteAudioParams(W_VOID *pvUserParam, W_ST_MsgIPCSSAudioParams *pstAudioParams)
{
	W_S32 s32Ret = 0;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_AudEncCfg stAudioConf = {0};
	W_ST_AudEncCfg *pstAudioConf = &stAudioConf;

	if (!pstHandler || !pstAudioParams) {
		W_LOGE("input is NULL\n");
		return W_FAIL;
	}

	if(W_IPCSSVerifyAudioParams(pstAudioParams) != W_SUCC){
		W_LOGE("Err config\n");
		return W_FAIL;
	}

	pstAudioConf->s32EncType = pstAudioParams->s32EncType;
	pstAudioConf->s32SampleRate = pstAudioParams->s32SampleRate;
	pstAudioConf->s32InputVolume = pstAudioParams->s32InputVolume;
	pstAudioConf->s32OutputVolume = pstAudioParams->s32OutputVolume;
	pstAudioConf->bInputMuteOn = pstAudioParams->bInputMuteOn;
	pstAudioConf->bOutPutMuteOn = pstAudioParams->bOutPutMuteOn;

	W_SS_Media_Stop();
	s32Ret = W_Audio_SetParam(pstAudioConf);
	if (AX_SUCCESS != s32Ret) {
		W_LOGE("W_Audio_SetParam failed\n");
		return W_FAIL;
	}

	s32Ret = W_CfgDumpAudio(SS_CFG_INI, pstAudioConf);
	if (s32Ret != W_SUCC) {
		W_LOGE("W_CfgDumpAudio fail: %d\n", s32Ret);
		return W_FAIL;
	}

	memcpy(&pstHandler->stFRConf.stAudEncCfg, pstAudioParams, sizeof(pstHandler->stFRConf.stAudEncCfg));
	W_SS_Media_Start(&pstHandler->stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_MAIN], &pstHandler->stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_SUB], &pstHandler->stFRConf.stAudEncCfg);

	return W_SUCC;
}

static W_S32 W_IPCSSMsgProcSetAudioParams(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_S32 s32Ret = W_SUCC;
	W_ST_MsgIPCSSCommonACK stCommACK;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgIPCSSAudioParamsReq *pstReq = (W_ST_MsgIPCSSAudioParamsReq*)pu8MsgData;

	// W_LOGI("########### write video params ###########\n");
	// W_DumpAudioParams(&pstReq->stCfg);
	// W_LOGI("##########################################\n\n");
	pstReq->stCfg.s32SampleRate = W_IPCSS_AU_SAMPERATE_8000;        // 客户端只支持8K PCMA/PCMU 采样率,强制设置为8K
	s32Ret = W_IPCSSWriteAudioParams(pstHandler, &pstReq->stCfg);
	if (s32Ret != W_SUCC) {
		stCommACK.u8Result = W_MSG_RESP_NAK;
	} else {
		stCommACK.u8Result = W_MSG_RESP_ACK;
	}

	if(W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_AUDIO_PARAM_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stCommACK) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}

static W_S32 W_Msg_GetAlarmCfg(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgCommonReq *pstReq = (W_ST_MsgCommonReq *)pu8MsgData;

	W_S8 respBuffer[sizeof(W_ST_MsgCommonResp) + RESP_BUFFER_SIZE_GET_ALARM_CONFIG] = {0};
	W_ST_MsgCommonResp *pstResp = (W_ST_MsgCommonResp *) respBuffer;
	pstResp->u32TotalLen = sizeof(respBuffer);
	W_DEV_MD_CFG_S *pstMdCfg = &pstHandler->stFRConf.stAlarmCfg.stMdCfg;
	char *pJson = NULL;

	if (!pstHandler || !pstReq) {
		W_LOGE("input param is invalid\n");
		snprintf(pstResp->as8Data, RESP_BUFFER_SIZE_GET_ALARM_CONFIG, "{\"result\":400000, \"errno\":400000, \"msg\":\"input param is invalid\"}");
		goto EXIT;
	}

	if (0 != W_Video_MDCfgToJson(pstMdCfg, &pJson)) {
		W_LOGE("W_Video_MDCfgToJson failed\n");
		snprintf(pstResp->as8Data, RESP_BUFFER_SIZE_GET_ALARM_CONFIG, "{\"result\":400000, \"errno\":400000, \"msg\":\"W_Video_MDCfgToJson failed\"}");
		goto EXIT;
	}

	snprintf(pstResp->as8Data, RESP_BUFFER_SIZE_GET_ALARM_CONFIG, "{\"result\":200000, \"errno\":200000, \"msg\":\"success\", \"data\":%s}", pJson);

EXIT:
	if (pJson) {
		free(pJson);
		pJson = NULL;
	}
	pstResp->u32DataLen = strlen(pstResp->as8Data);
	W_LOGI(">>> %s\n", pstResp->as8Data);
	return W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_ALARM_CFG_ACK, pstResp->u32TotalLen, (W_U8*) pstResp);
}

static W_S32 W_Msg_SetAlarmCfg(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_S32 s32Ret = 0;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgCommonReq *pstReq = (W_ST_MsgCommonReq *)pu8MsgData;
	W_DEV_MD_CFG_S stMdCfg = {0};

	W_S8 respBuffer[sizeof(W_ST_MsgCommonResp) + 128] = {0};
	W_ST_MsgCommonResp *pstResp = (W_ST_MsgCommonResp *) respBuffer;
	pstResp->u32TotalLen = sizeof(respBuffer);

	if (!pstHandler || !pstReq) {
		W_LOGE("input param is invalid\n");
		snprintf(pstResp->as8Data, 128, "{\"result\":400000, \"errno\":400000, \"msg\":\"input param is invalid\"}");
		goto EXIT;
	}

	W_LOGI("<<< %s\n", pstReq->as8Data);
	s32Ret = W_Video_JsonToMDCfg((const char *)pstReq->as8Data, &stMdCfg);
	if (s32Ret) {
		W_LOGE("W_Video_JsonToMDCfg failed\n");
		snprintf(pstResp->as8Data, 128, "{\"result\":400000, \"errno\":400000, \"msg\":\"W_Video_JsonToMDCfg failed\"}");
		goto EXIT;
	}

	/* 写入文件 */
	s32Ret =  W_Video_WriteJsonFile(ALARM_MD_CFG_JSON, (const char *)pstReq->as8Data);
	if (s32Ret) {
		W_LOGE("W_Video_WriteJsonFile failed\n");
		snprintf(pstResp->as8Data, 128, "{\"result\":400000, \"errno\":400000, \"msg\":\"W_Video_WriteJsonFile failed\"}");
		goto EXIT;
	}

	/* 更新配置 */
	memcpy(&pstHandler->stFRConf.stAlarmCfg.stMdCfg, &stMdCfg, sizeof(stMdCfg));
	W_SS_Alarm_Refresh(&pstHandler->stFRConf.stAlarmCfg);

	snprintf(pstResp->as8Data, 128, "{\"result\":200000, \"errno\":200000, \"msg\":\"success\"}");

EXIT:
	pstResp->u32DataLen = strlen(pstResp->as8Data);
	return W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_ALARM_CFG_ACK, pstResp->u32TotalLen, (W_U8*) pstResp);
}

static W_S32 W_Msg_GetDayNightCfg(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgCommonReq *pstReq = (W_ST_MsgCommonReq *)pu8MsgData;

	W_S8 respBuffer[sizeof(W_ST_MsgCommonResp) + RESP_BUFFER_SIZE_GET_DAYNIGHT_CONFIG] = {0};
	W_ST_MsgCommonResp *pstResp = (W_ST_MsgCommonResp *) respBuffer;
	pstResp->u32TotalLen = sizeof(respBuffer);
	W_ST_DayNightCfg *pstDNCfg = &pstHandler->stFRConf.stDNCfg;
	char *pJson = NULL;

	if (!pstHandler || !pstReq) {
		W_LOGE("input param is invalid\n");
		snprintf(pstResp->as8Data, RESP_BUFFER_SIZE_GET_DAYNIGHT_CONFIG, "{\"result\":400000, \"errno\":400000, \"msg\":\"input param is invalid\"}");
		goto EXIT;
	}

	if (0 != W_Video_DNCfgToJson(pstDNCfg, &pJson)) {
		W_LOGE("W_Video_MDCfgToJson failed\n");
		snprintf(pstResp->as8Data, RESP_BUFFER_SIZE_GET_DAYNIGHT_CONFIG, "{\"result\":400000, \"errno\":400000, \"msg\":\"W_Video_MDCfgToJson failed\"}");
		goto EXIT;
	}

	snprintf(pstResp->as8Data, RESP_BUFFER_SIZE_GET_DAYNIGHT_CONFIG, "{\"result\":200000, \"errno\":200000, \"msg\":\"success\", \"data\":%s}", pJson);

EXIT:
	if (pJson) {
		free(pJson);
		pJson = NULL;
	}
	pstResp->u32DataLen = strlen(pstResp->as8Data);
	W_LOGI(">>> %s\n", pstResp->as8Data);
	return W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_DAYNIGHT_CFG_ACK, pstResp->u32TotalLen, (W_U8*) pstResp);
}

static W_S32 W_Msg_SetDayNightCfg(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
	W_S32 s32Ret = 0;
	W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
	W_ST_MsgCommonReq *pstReq = (W_ST_MsgCommonReq *)pu8MsgData;
	W_ST_DayNightCfg stDNCfg = {0};

	W_S8 respBuffer[sizeof(W_ST_MsgCommonResp) + 128] = {0};
	W_ST_MsgCommonResp *pstResp = (W_ST_MsgCommonResp *) respBuffer;
	pstResp->u32TotalLen = sizeof(respBuffer);

	if (!pstHandler || !pstReq) {
		W_LOGE("input param is invalid\n");
		snprintf(pstResp->as8Data, 128, "{\"result\":400000, \"errno\":400000, \"msg\":\"input param is invalid\"}");
		goto EXIT;
	}

	W_LOGI("<<< %s\n", pstReq->as8Data);
	s32Ret = W_Video_JsonToDNCfg((const char *)pstReq->as8Data, &stDNCfg);
	if (s32Ret) {
		W_LOGE("W_Video_JsonToMDCfg failed\n");
		snprintf(pstResp->as8Data, 128, "{\"result\":400000, \"errno\":400000, \"msg\":\"W_Video_JsonToMDCfg failed\"}");
		goto EXIT;
	}

	/* 写入文件 */
	s32Ret =  W_Video_WriteJsonFile(DAYNIGHT_CFG_JSON, (const char *)pstReq->as8Data);
	if (s32Ret) {
		W_LOGE("W_Video_WriteJsonFile failed\n");
		snprintf(pstResp->as8Data, 128, "{\"result\":400000, \"errno\":400000, \"msg\":\"W_Video_WriteJsonFile failed\"}");
		goto EXIT;
	}

	/* 更新配置 */
	pstHandler->stFRConf.stDNCfg = stDNCfg;
	W_SS_ISP_RefreshDayNightConfig(&stDNCfg);

	snprintf(pstResp->as8Data, 128, "{\"result\":200000, \"errno\":200000, \"msg\":\"success\"}");

EXIT:
	pstResp->u32DataLen = strlen(pstResp->as8Data);
	return W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_DAYNIGHT_CFG_ACK, pstResp->u32TotalLen, (W_U8*) pstResp);
}

static W_S32 W_Msg_GetAlgoCapabilites(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen,
										W_U8* pu8MsgData, W_VOID *pvUserParam)
{
    W_S32 idx = 0;
    W_ST_FRHandler *pstHandler = (W_ST_FRHandler *)pvUserParam;
    W_ST_MsgAlgoCapabiliteReq *pstReq = (W_ST_MsgAlgoCapabiliteReq *)pu8MsgData;
    W_ST_MsgAlgoCapabiliteReq stReq = {0};

    if (!pstHandler || !pstReq) {
		W_LOGE("input param is invalid\n");
		pstReq = &stReq;
		pstReq->u32TotalLen = sizeof(W_ST_MsgAlgoCapabiliteReq);
		pstReq->u32Result = W_FACE_ERROR_COMM_INTERNAL_PARAM_INVALID;
		goto EXIT;
    }

    pstReq->stAlgoCapa.algoNum = 0;
    pstReq->u32Result = W_FACE_ERROR_COMM_SUCC;
    W_LOGI("u32TotalLen = %u, num = %d\n", pstReq->u32TotalLen, pstReq->stAlgoCapa.algoNum);

EXIT:
	return W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_ALGO_CAPA_ACK, pstReq->u32TotalLen, (W_U8*) pstReq);
}

static W_ST_IPCSS_MsgProcFuncTab W_IPCSS_MsgProcTab[]={
	{W_MSG_IPC_SS_ACT_STREAM_SNAPSHOT_REQ,						W_IPCSSMsgProcSnapshot}, 		/* 完成 */

	{W_MSG_IPC_SS_REQUEST_IDR_REQ,								W_IPCSSMsgRequestIDR}, 			/* 完成 */

	{W_MSG_IPC_SS_GET_FD_VER_REQ,								W_IPCSSMsgProcGetFDVer},		/* 兼容性 */

	{W_MSG_IPC_SS_GET_CENTERFLIP_REQ,							W_IPCSSMsgProcGetCenterFlip},	/* 完成 */
	{W_MSG_IPC_SS_SET_CENTERFLIP_REQ,							W_IPCSSMsgProcSetCenterFlip},	/* 完成 */

	{W_MSG_IPC_SS_GET_IMG_BRIGHTNESS_REQ,						W_IPCSSMsgProcGetBrightness},	/* 完成 */
	{W_MSG_IPC_SS_SET_IMG_BRIGHTNESS_REQ,						W_IPCSSMsgProcSetBrightness},	/* 完成 */

	{W_MSG_IPC_SS_GET_IMG_CONTRAST_REQ,							W_IPCSSMsgProcGetContrast},		/* 完成 */
	{W_MSG_IPC_SS_SET_IMG_CONTRAST_REQ,							W_IPCSSMsgProcSetContrast},		/* 完成 */

	{W_MSG_IPC_SS_GET_IMG_WBLVL_REQ,							W_IPCSSMsgProcGetWhiteBalance},	/* 完成 */
	{W_MSG_IPC_SS_SET_IMG_WBLVL_REQ,							W_IPCSSMsgProcSetWhiteBalance},		/* 完成 */

	{W_MSG_IPC_SS_GET_IMG_HUE_REQ,								W_IPCSSMsgProcGetHue},			/* --废弃-- */
	{W_MSG_IPC_SS_SET_IMG_HUE_REQ,								W_IPCSSMsgProcSetHue},			/* --废弃-- */

	{W_MSG_IPC_SS_GET_IMG_SHARPNESS_REQ,						W_IPCSSMsgProcGetSharpness},	/* 完成 */
	{W_MSG_IPC_SS_SET_IMG_SHARPNESS_REQ,						W_IPCSSMsgProcSetSharpness},	/* 完成 */

	{W_MSG_IPC_SS_GET_IMG_SATURATION_REQ,						W_IPCSSMsgProcGetSaturation},	/* 完成 */
	{W_MSG_IPC_SS_SET_IMG_SATURATION_REQ,						W_IPCSSMsgProcSetSaturation},	/* 完成 */

	{W_MSG_IPC_SS_GET_IMG_WDRMODE_REQ,							W_IPCSSMsgProcGetWDRMode},		/* 完成 */
	{W_MSG_IPC_SS_SET_IMG_WDRMODE_REQ,							W_IPCSSMsgProcSetWDRMode},		/* 完成 */

	{W_MSG_IPC_SS_GET_OSD_PARAMS_REQ,							W_IPCSSMsgProcGetOSDParams},	/* 完成 */
	{W_MSG_IPC_SS_SET_OSD_PARAMS_REQ,							W_IPCSSMsgProcSetOSDParams},	/* 完成 */

	{W_MSG_IPC_SS_GET_VIDEO_PARAM_REQ,							W_IPCSSMsgProcGetVideoParams},	/* 完成 */
	{W_MSG_IPC_SS_SET_VIDEO_PARAM_REQ,							W_IPCSSMsgProcSetVideoParams},	/* 完成 */

	{W_MSG_IPC_SS_GET_VIDEO_PARAM_V2_REQ,						W_IPCSSMsgProcGetVideoParamsV2},/* 完成 */
	{W_MSG_IPC_SS_SET_VIDEO_PARAM_V2_REQ,						W_IPCSSMsgProcSetVideoParamsV2},/* 完成 */

	{W_MSG_IPC_SS_GET_AUDIO_PARAM_REQ,							W_IPCSSMsgProcGetAudioParams},	/* 完成 */
	{W_MSG_IPC_SS_SET_AUDIO_PARAM_REQ,							W_IPCSSMsgProcSetAudioParams},	/* 完成 */

	{W_MSG_IPC_SS_GET_VIDEO_FORMAT_REQ,							W_IPCSSMsgProcGetVideoFormat},	/* 完成 */
	{W_MSG_IPC_SS_SET_VIDEO_FORMAT_REQ,							W_IPCSSMsgProcSetVideoFormat},	/* 完成 */

	{W_MSG_IPC_SS_UPDATE_USER_PASSWORD_REQ,						W_IPCSSMsgProcUpdateUsrPwd},	/* 完成 */
	{W_MSG_IPC_SS_GET_USER_PASSWORD_REQ,						W_IPCSSMsgProcGetUsrPwd},		/* 完成 */

	{W_MSG_IPC_SS_GET_ALARM_CFG_REQ,							W_Msg_GetAlarmCfg},
	{W_MSG_IPC_SS_SET_ALARM_CFG_REQ,							W_Msg_SetAlarmCfg},

	{W_MSG_IPC_SS_GET_DAYNIGHT_CFG_REQ,							W_Msg_GetDayNightCfg},
	{W_MSG_IPC_SS_SET_DAYNIGHT_CFG_REQ,							W_Msg_SetDayNightCfg},

	{W_MSG_IPC_SS_GET_IMG_LDC_REQ,								W_IPCSSMsgProcGetLdcMode},
	{W_MSG_IPC_SS_SET_IMG_LDC_REQ,								W_IPCSSMsgProcSetLdcMode},

	{W_MSG_IPC_SS_GET_SCENE_REQ,								W_IPCSSMsgProcGetImgScene},
	{W_MSG_IPC_SS_SET_SCENE_REQ,								W_IPCSSMsgProcSetImgScene},

	{W_MSG_IPC_SS_GET_EV_COMP_REQ,								W_IPCSSMsgProcGetEvComp},
	{W_MSG_IPC_SS_SET_EV_COMP_REQ,								W_IPCSSMsgProcSetEvComp},

    {W_MSG_IPC_SS_GET_ALGO_CAPA_REQ,                            W_Msg_GetAlgoCapabilites},

	{W_MSG_NULL, 												NULL},
};

pthread_mutex_t g_procTabLock = PTHREAD_MUTEX_INITIALIZER;

static W_S32 W_IPCSSMsgServerProcFunc(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen, W_U8* pu8MsgData, W_VOID *pvUserParam)
{
    W_S32 s32Ret = W_FAIL;
    W_ST_IPCSS_MsgProcFuncTab *pstTab = W_IPCSS_MsgProcTab;

    while (pstTab->u32MsgType!= W_MSG_NULL){
        if(pstTab->u32MsgType == u32MsgType){
            W_LOGD("receive the msg:%u\n", u32MsgType);

            if( (u32MsgType==W_MSG_IPC_SS_SET_VIDEO_PARAM_V2_REQ) || (u32MsgType==W_MSG_IPC_SS_GET_VIDEO_PARAM_REQ) || (u32MsgType==W_MSG_IPC_SS_SET_AUDIO_PARAM_REQ) ||
                (u32MsgType==W_MSG_IPC_SS_GET_VIDEO_PARAM_V2_REQ) || (u32MsgType==W_MSG_IPC_SS_SET_VIDEO_PARAM_REQ) || (u32MsgType==W_MSG_IPC_SS_GET_AUDIO_PARAM_REQ) ||
                (u32MsgType==W_MSG_IPC_SS_UPDATE_USER_PASSWORD_REQ) || (u32MsgType==W_MSG_IPC_SS_SET_IMG_LDC_REQ))
            {
                pthread_mutex_lock(&g_procTabLock);
            }

            s32Ret = pstTab->func(s32PeerSocket, u32MsgType, u32MsgDataLen, pu8MsgData, pvUserParam);

            if( (u32MsgType==W_MSG_IPC_SS_SET_VIDEO_PARAM_V2_REQ) || (u32MsgType==W_MSG_IPC_SS_GET_VIDEO_PARAM_REQ) || (u32MsgType==W_MSG_IPC_SS_SET_AUDIO_PARAM_REQ) ||
                (u32MsgType==W_MSG_IPC_SS_GET_VIDEO_PARAM_V2_REQ) || (u32MsgType==W_MSG_IPC_SS_SET_VIDEO_PARAM_REQ) || (u32MsgType==W_MSG_IPC_SS_GET_AUDIO_PARAM_REQ) ||
                (u32MsgType==W_MSG_IPC_SS_UPDATE_USER_PASSWORD_REQ) || (u32MsgType==W_MSG_IPC_SS_SET_IMG_LDC_REQ))
            {
                pthread_mutex_unlock(&g_procTabLock);
            }
            return s32Ret;
        }
        pstTab++;
    }
    return W_FAIL;
}

W_S32 W_IPCSSMsgServerSetup(W_ST_FRHandler *pstHandler)
{
	pstHandler->stMsgServer = W_MsgLocalSocketServerSetup(W_IPCSS_MSG_SERVER_NAME, 100, W_IPCSSMsgServerProcFunc, pstHandler);

	return pstHandler->stMsgServer == NULL ? W_FAIL : W_SUCC;
}


