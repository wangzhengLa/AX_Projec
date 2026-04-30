/**
* @file			w_msg_ipc.h
* @brief		万店掌IPC消息通讯库头文件实现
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


#include "w_msg_ipc.h"
#include "w_msg_type_ipc.h"
#include "w_msg.h"
#include "w_net.h"
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <errno.h>

#define W_MSG_WAIT_TIMEOUT						(3000)
#define W_MSG_WAIT_TIMEOUT_MID					(6000)
#define W_MSG_WAIT_TIMEOUT_LONG					(10000)
W_S32 W_MsgIPCStreamSnapshot(W_CHAR* pcSnapFile)
{
	W_ST_MsgIPCSSSnapshotReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}
	memset(&stReq, 0, sizeof(stReq));
	strncpy(stReq.cFilePath, pcSnapFile, sizeof(stReq.cFilePath));
	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_ACT_STREAM_SNAPSHOT_REQ, sizeof(W_ST_MsgIPCSSSnapshotReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_ACT_STREAM_SNAPSHOT_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, 10000, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

W_S32 W_MsgIPCStreamSnapshotFace(W_CHAR* pcSnapPath)
{
	W_ST_MsgIPCSSSnapshotFaceReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}
	memset(&stReq, 0, sizeof(stReq));
	strncpy(stReq.cDirPath, pcSnapPath, sizeof(stReq.cDirPath));
	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_ACT_STREAM_SNAPSHOT_FACE_REQ, sizeof(W_ST_MsgIPCSSSnapshotFaceReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_ACT_STREAM_SNAPSHOT_FACE_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT + 2000, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

W_S32 W_MsgIPCStreamGetFaceDetectionConfig(W_ST_MSGIPCSSFDCfg *pstCfg)
{
	W_ST_MsgIPCSSGetFDCfgResp stResp;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_FD_CFG_REQ, 0, NULL);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_FD_CFG_ACK, sizeof(W_ST_MsgIPCSSGetFDCfgResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stResp.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			pstCfg->u8Sensitivity = stResp.stCfg.u8Sensitivity;
			pstCfg->u16DetectSize = stResp.stCfg.u16DetectSize;
			pstCfg->u16DetectSizeMax = stResp.stCfg.u16DetectSizeMax;
			pstCfg->u8SnapMode = stResp.stCfg.u8SnapMode;
			pstCfg->u16SnapFPS = stResp.stCfg.u16SnapFPS;
			pstCfg->u8SnapType = stResp.stCfg.u8SnapType;
			pstCfg->u16DetectAreaX = stResp.stCfg.u16DetectAreaX;
			pstCfg->u16DetectAreaY = stResp.stCfg.u16DetectAreaY;
			pstCfg->u16DetectAreaWidth = stResp.stCfg.u16DetectAreaWidth;
			pstCfg->u16DetectAreaHeight = stResp.stCfg.u16DetectAreaHeight;
			pstCfg->u8YawOffset = stResp.stCfg.u8YawOffset;
			pstCfg->u16TrackIDReservedFrames = stResp.stCfg.u16TrackIDReservedFrames;
			pstCfg->fFilterScore = stResp.stCfg.fFilterScore;
			pstCfg->u8FirstSnap = stResp.stCfg.u8FirstSnap;
			pstCfg->u8EncProfile = stResp.stCfg.u8EncProfile;
			pstCfg->fScale = stResp.stCfg.fScale;

			pstCfg->s32AreaNum = stResp.stCfg.s32AreaNum;
			int i;
			for (i = 0; i < pstCfg->s32AreaNum; i++) {
				pstCfg->stAreas[i].s32PosX = stResp.stCfg.stAreas[i].s32PosX;
				pstCfg->stAreas[i].s32PosY = stResp.stCfg.stAreas[i].s32PosY;
				pstCfg->stAreas[i].s32Width = stResp.stCfg.stAreas[i].s32Width;
				pstCfg->stAreas[i].s32Height = stResp.stCfg.stAreas[i].s32Height;
			}
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

W_S32 W_MsgIPCStreamSetFaceDetectionConfig(W_ST_MSGIPCSSFDCfg stCfg)
{
	W_ST_MsgIPCSSSetFDCfgReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.stCfg.u8Sensitivity = stCfg.u8Sensitivity;
	stReq.stCfg.u16DetectSize = stCfg.u16DetectSize;
	stReq.stCfg.u16DetectSizeMax = stCfg.u16DetectSizeMax;
	stReq.stCfg.u8SnapMode = stCfg.u8SnapMode;
	stReq.stCfg.u16SnapFPS = stCfg.u16SnapFPS;
	stReq.stCfg.u8SnapType = stCfg.u8SnapType;
	stReq.stCfg.u16DetectAreaX = stCfg.u16DetectAreaX;
	stReq.stCfg.u16DetectAreaY = stCfg.u16DetectAreaY;
	stReq.stCfg.u16DetectAreaWidth = stCfg.u16DetectAreaWidth;
	stReq.stCfg.u16DetectAreaHeight = stCfg.u16DetectAreaHeight;
	stReq.stCfg.u8YawOffset = stCfg.u8YawOffset;
	stReq.stCfg.u16TrackIDReservedFrames = stCfg.u16TrackIDReservedFrames;
	stReq.stCfg.fFilterScore = stCfg.fFilterScore;
	stReq.stCfg.u8FirstSnap = stCfg.u8FirstSnap;
	stReq.stCfg.u8EncProfile = stCfg.u8EncProfile;
	stReq.stCfg.fScale = stCfg.fScale;

	stReq.stCfg.s32AreaNum = stCfg.s32AreaNum;
	int i;
	for (i = 0; i < stCfg.s32AreaNum; i++) {
		stReq.stCfg.stAreas[i].s32PosX = stCfg.stAreas[i].s32PosX;
		stReq.stCfg.stAreas[i].s32PosY = stCfg.stAreas[i].s32PosY;
		stReq.stCfg.stAreas[i].s32Width = stCfg.stAreas[i].s32Width;
		stReq.stCfg.stAreas[i].s32Height = stCfg.stAreas[i].s32Height;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_FD_CFG_REQ, sizeof(W_ST_MsgIPCSSSetFDCfgReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_FD_CFG_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

W_S32 W_MsgIPCStreamGetFaceDetectionVer(W_S32 *s32Ver)
{
	W_ST_MsgIPCSSGetFDVerResp stResp;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_FD_VER_REQ, 0, NULL);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_FD_VER_ACK, sizeof(W_ST_MsgIPCSSGetFDVerResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stResp.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			*s32Ver = stResp.s32Ver;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}


static W_S32 W_MsgIPCStreamSetCommCfg(W_U32 u32Req, W_U32 u32ACK, W_U8 u8Cfg)
{
	W_ST_MsgIPCSSCommonCfgReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.u8CfgReq = u8Cfg;

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, u32Req, sizeof(W_ST_MsgIPCSSCommonCfgReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, u32ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

#include <stdio.h>
static W_S32 W_MsgIPCStreamGetCommCfg(W_U32 u32Req, W_U32 u32ACK, W_U8 *pu8Cfg)
{
	W_ST_MsgIPCSSCommonCfgACK stACK;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, u32Req, 0, NULL);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, u32ACK, sizeof(W_ST_MsgIPCSSCommonCfgACK), (W_U8*)&stACK, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stACK.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			*pu8Cfg = stACK.u8CfgResp;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

static W_S32 W_MsgIPCStreamGetIntCommCfg(W_U32 u32Req, W_U32 u32ACK, W_S32 *s32Cfg)
{
	W_ST_MsgIPCSSCommonIntCfgACK stACK;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, u32Req, 0, NULL);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, u32ACK, sizeof(W_ST_MsgIPCSSCommonIntCfgACK), (W_U8*)&stACK, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stACK.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			*s32Cfg = stACK.s32CfgResp;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

static W_S32 W_MsgIPCStreamSetIntCommCfg(W_U32 u32Req, W_U32 u32ACK, W_S32 s32Cfg)
{
	W_ST_MsgIPCSSCommonIntCfgReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.s32CfgReq = s32Cfg;

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, u32Req, sizeof(W_ST_MsgIPCSSCommonIntCfgReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, u32ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}


W_S32 W_MsgIPCStreamGetEvComp(W_S32 *ps32EvComp)
{
    return W_MsgIPCStreamGetIntCommCfg(W_MSG_IPC_SS_GET_EV_COMP_REQ, W_MSG_IPC_SS_GET_EV_COMP_ACK, ps32EvComp);
}

W_S32 W_MsgIPCStreamSetEvComp(W_S32 s32EvComp)
{
    return W_MsgIPCStreamSetIntCommCfg(W_MSG_IPC_SS_SET_EV_COMP_REQ, W_MSG_IPC_SS_SET_EV_COMP_ACK, s32EvComp);
}

/**
* @brief	获取当前对比度
* @param	pu8Contrast		返回当前对比度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetContrast(W_U8 *pu8Contrast)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_IMG_CONTRAST_REQ, W_MSG_IPC_SS_GET_IMG_CONTRAST_ACK, pu8Contrast);
}

/**
* @brief	设置对比度
* @param	pu8Contrast		需要设置的对比度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetContrast(W_U8 u8Contrast)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_IMG_CONTRAST_REQ, W_MSG_IPC_SS_SET_IMG_CONTRAST_ACK, u8Contrast);
}

/**
* @brief	获取当前亮度
* @param	pu8Brightness	返回当前亮度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetBrightness(W_U8 *pu8Brightness)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_IMG_BRIGHTNESS_REQ, W_MSG_IPC_SS_GET_IMG_BRIGHTNESS_ACK, pu8Brightness);
}


/**
* @brief	设置亮度
* @param	u8Brightness	需要设置的亮度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetBrightness(W_U8 u8Brightness)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_IMG_BRIGHTNESS_REQ, W_MSG_IPC_SS_SET_IMG_BRIGHTNESS_ACK, u8Brightness);
}

/**
* @brief	获取当前饱和度
* @param	pu8Saturation	当前设置的饱和度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetSaturation(W_U8 *pu8Saturation)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_IMG_SATURATION_REQ, W_MSG_IPC_SS_GET_IMG_SATURATION_ACK, pu8Saturation);
}

/**
* @brief	设置饱和度
* @param	u8Saturation	需要设置的饱和度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetSaturation(W_U8 u8Saturation)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_IMG_SATURATION_REQ, W_MSG_IPC_SS_SET_IMG_SATURATION_ACK, u8Saturation);
}

/**
* @brief	获取当前锐度
* @param	pu8Sharpness	当前设置的锐度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetSharpness(W_ST_MSGIPCSSSharpness *pstCfg)
{
	W_ST_MsgIPCSSSharpnessResp stResp;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_SHARPNESS_REQ, 0, NULL);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_SHARPNESS_ACK, sizeof(W_ST_MsgIPCSSSharpnessResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stResp.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			pstCfg->u8bManualSharpness = stResp.stCfg.u8bManualSharpness;
			pstCfg->u8Sharpness = stResp.stCfg.u8Sharpness;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

/**
* @brief	设置锐度
* @param	pu8Sharpness	需要设置的锐度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetSharpness(W_ST_MSGIPCSSSharpness stCfg)
{
	W_ST_MsgIPCSSSharpnessReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.stCfg.u8bManualSharpness = stCfg.u8bManualSharpness;
	stReq.stCfg.u8Sharpness = stCfg.u8Sharpness;


	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_SHARPNESS_REQ, sizeof(W_ST_MsgIPCSSSharpnessReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_SHARPNESS_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}


/**
* @brief	获取当前色度
* @param	pu8Hue			当前色度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetHue(W_U8 *pu8Hue)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_IMG_HUE_REQ, W_MSG_IPC_SS_GET_IMG_HUE_ACK, pu8Hue);
}

/**
* @brief	设置色度
* @param	u8Hue			需要设置的色度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetHue(W_U8 u8Hue)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_IMG_HUE_REQ, W_MSG_IPC_SS_SET_IMG_HUE_ACK, u8Hue);
}

/**
* @brief	获取当前快门信息
* @param	pstCfg	        快门参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetShutterParam(W_ST_MSGIPCSSShutterParam *pstCfg)
{
	W_ST_MsgIPCSSShutterParamResp stResp;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_SHUTTER_REQ, 0, NULL);
	if(s32Ret != W_SUCC){
		printf("W_MsgIPCStreamGetShutterParam:W_MsgLocalSocketSend error!\n");
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_SHUTTER_ACK, sizeof(W_ST_MsgIPCSSShutterParamResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stResp.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			pstCfg->u8ShutterMode= stResp.stCfg.u8ShutterMode;
			pstCfg->u32ShutterMax= stResp.stCfg.u32ShutterMax;
			pstCfg->u32ShutterMin= stResp.stCfg.u32ShutterMin;
			pstCfg->u32ShutterVal = stResp.stCfg.u32ShutterVal;
		}
	}
	else
	{
		printf("W_MsgIPCStreamGetShutterParam:W_MsgLocalMsgRecv error!\n");
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}
/**
* @brief	设置快门
* @param	pstCfg	        快门参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetShutterParam(W_ST_MSGIPCSSShutterParam stCfg)
{
	W_ST_MsgIPCSSShutterParamReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.stCfg.u8ShutterMode = stCfg.u8ShutterMode;
	stReq.stCfg.u32ShutterMax = stCfg.u32ShutterMax;
	stReq.stCfg.u32ShutterMin = stCfg.u32ShutterMin;
	stReq.stCfg.u32ShutterVal = stCfg.u32ShutterVal;

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_SHUTTER_REQ, sizeof(W_ST_MsgIPCSSShutterParamReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		printf("W_MsgIPCStreamSetShutterParam:W_MsgLocalSocketSend error!\n");
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_SHUTTER_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
	else
	{
		printf("W_MsgIPCStreamSetShutterParam:W_MsgLocalMsgRecv error!\n");
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

/**
* @brief	获取当前增益信息
* @param	pstCfg	        增益参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetGainParam(W_ST_MSGIPCSSGainParam *pstCfg)
{
	W_ST_MsgIPCSSGainParamResp stResp;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_GAIN_REQ, 0, NULL);
	if(s32Ret != W_SUCC){
		printf("W_MsgIPCStreamGetGainParam:W_MsgLocalSocketSend error!\n");

		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_GAIN_ACK, sizeof(W_ST_MsgIPCSSGainParamResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stResp.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			pstCfg->u8GainMode= stResp.stCfg.u8GainMode;
			pstCfg->u32GainMax= stResp.stCfg.u32GainMax;
			pstCfg->u32GainVal = stResp.stCfg.u32GainVal;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}
/**
* @brief	设置增益
* @param	pstCfg	        增益参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetGainParam(W_ST_MSGIPCSSGainParam stCfg)
{
	W_ST_MsgIPCSSGainParamReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.stCfg.u8GainMode = stCfg.u8GainMode;
	stReq.stCfg.u32GainMax = stCfg.u32GainMax;
	stReq.stCfg.u32GainVal = stCfg.u32GainVal;


	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_GAIN_REQ, sizeof(W_ST_MsgIPCSSGainParamReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_GAIN_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

/**
* @brief	获取当前增益信息
* @param	pstCfg	        增益参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetDefogParam(W_ST_MSGIPCSSDefogParam *pstCfg)
{
	W_ST_MsgIPCSSDefogParamResp stResp;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){

		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_DEFOG_REQ, 0, NULL);
	if(s32Ret != W_SUCC){
		printf("W_MsgIPCStreamGetDefogParam:W_MsgLocalSocketSend error!\n");

		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_DEFOG_ACK, sizeof(W_ST_MsgIPCSSDefogParamResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stResp.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			pstCfg->u8DefogMode= stResp.stCfg.u8DefogMode;
			pstCfg->u32DefogValue= stResp.stCfg.u32DefogValue;
		}
	}
	else
	{
		printf("W_MsgIPCStreamGetDefogParam:W_MsgLocalMsgRecv error!\n");
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}
/**
* @brief	设置增益
* @param	pstCfg	        增益参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetDefogParam(W_ST_MSGIPCSSDefogParam stCfg)
{
	W_ST_MsgIPCSSDefogParamReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.stCfg.u8DefogMode = stCfg.u8DefogMode;
	stReq.stCfg.u32DefogValue = stCfg.u32DefogValue;



	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_DEFOG_REQ, sizeof(W_ST_MsgIPCSSDefogParamReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_DEFOG_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

/**
* @brief	获取当前视频制式
* @param	u8VideoFormat	        视频制式 取值范围 50/60
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetVideoFormat(W_U8 *u8VideoFormat)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_VIDEO_FORMAT_REQ, W_MSG_IPC_SS_GET_VIDEO_FORMAT_ACK, u8VideoFormat);
}
/**
* @brief	设置当前视频制式
* @param	u8VideoFormat	        视频制式 取值范围 50/60
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetVideoFormat(W_U8 u8VideoFormat)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_VIDEO_FORMAT_REQ, W_MSG_IPC_SS_SET_VIDEO_FORMAT_ACK, u8VideoFormat);
}
/**
* @brief	获取当前白平衡模式
* @param	u8WBMode	        白平衡模式 取值范围 0-4
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetWBMode(W_U8 *u8WBMode)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_IMG_WBMODE_REQ, W_MSG_IPC_SS_GET_IMG_WBMODE_ACK, u8WBMode);
}
/**
* @brief	设置白平衡模式
* @param	u8WBMode	        白平衡模式 取值范围 0-4
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetWBMode(W_U8 u8WBMode)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_IMG_WBMODE_REQ, W_MSG_IPC_SS_SET_IMG_WBMODE_ACK, u8WBMode);
}
/**
* @brief	获取当前增益信息
* @param	pstCfg	        增益参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetWBLevel(W_ST_MSGIPCSSWBLvlParam *pstCfg)
{
	W_ST_MsgIPCSSWBLvlParamResp stResp;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_WBLVL_REQ, 0, NULL);
	if(s32Ret != W_SUCC){
		printf("W_MsgIPCStreamGetWBLevel:W_MsgLocalSocketSend error!\n");
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_WBLVL_ACK, sizeof(W_ST_MsgIPCSSWBLvlParamResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stResp.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			pstCfg->u32RGain= stResp.stCfg.u32RGain;
			pstCfg->u32BGain= stResp.stCfg.u32BGain;
			pstCfg->u8ManualMode= stResp.stCfg.u8ManualMode;
		}
	}
	else
	{
		printf("W_MsgIPCStreamGetWBLevel:W_MsgLocalMsgRecv error!\n");
	}

EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}
/**
* @brief	设置增益
* @param	pstCfg	        增益参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetWBLevel(W_ST_MSGIPCSSWBLvlParam stCfg)
{
	W_ST_MsgIPCSSWBLvlParamReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.stCfg.u32RGain = stCfg.u32RGain;
	stReq.stCfg.u32BGain = stCfg.u32BGain;
	stReq.stCfg.u8ManualMode = stCfg.u8ManualMode;

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_WBLVL_REQ, sizeof(W_ST_MsgIPCSSWBLvlParamReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_WBLVL_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

/**
* @brief	设置3DNR模式
* @param	u8_3DNRMode	        3DNR模式 0为关闭 1为开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSet3DNRMode(W_U8 u8_3DNRMode)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_IMG_3DNRMODE_REQ, W_MSG_IPC_SS_SET_IMG_3DNRMODE_ACK, u8_3DNRMode);
}

/**
* @brief	获取3DNR模式
* @param	u8_3DNRMode	        3DNR模式 0为关闭 1为开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGet3DNRMode(W_U8 *u8_3DNRMode)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_IMG_3DNRMODE_REQ, W_MSG_IPC_SS_GET_IMG_3DNRMODE_ACK, u8_3DNRMode);
}

/**
* @brief	获取当前2D去噪强度
* @param	u82DNR	        2D去噪强度 取值范围 0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGet2DNRParam(W_U8 *u82DNR)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_IMG_2DNR_REQ, W_MSG_IPC_SS_GET_IMG_2DNR_ACK, u82DNR);
}
/**
* @brief	设置2D去噪强度
* @param	u82DNR	        2D去噪强度 取值范围 0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSet2DNRParam(W_U8 u82DNR)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_IMG_2DNR_REQ, W_MSG_IPC_SS_SET_IMG_2DNR_ACK, u82DNR);
}

/**
* @brief	获取当前Gamma曲线序号
* @param	u8Gamma	        gamma曲线的序号 取值范围 0-2
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetGammaParam(W_U8 *u8Gamma)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_IMG_GAMMA_REQ, W_MSG_IPC_SS_GET_IMG_GAMMA_ACK, u8Gamma);
}
/**
* @brief	设置gamma曲线序号
* @param	u8Gamma	        gamma曲线的序号 取值范围 0-2
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetGammaParam(W_U8 u8Gamma)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_IMG_GAMMA_REQ, W_MSG_IPC_SS_SET_IMG_GAMMA_ACK, u8Gamma);
}

/**
* @brief	获取当前DRC参数
* @param	pstCfg	        drc参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetDRCParam(W_ST_MSGIPCSSDRCParam *pstCfg)
{
	W_ST_MsgIPCSSDRCParamResp stResp;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_DRC_REQ, 0, NULL);
	if(s32Ret != W_SUCC){
		printf("W_MsgIPCStreamGetDRCParam:W_MsgLocalSocketSend error!\n");
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_DRC_ACK, sizeof(W_ST_MsgIPCSSDRCParamResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stResp.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			pstCfg->u8DRCMode= stResp.stCfg.u8DRCMode;
			pstCfg->u32DRCVal= stResp.stCfg.u32DRCVal;
		}
	}
	else
	{
		printf("W_MsgIPCStreamGetDRCParam:W_MsgLocalMsgRecv error!\n");
	}

EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}


/**
* @brief	设置当前DRC参数
* @param	pstCfg	        drc参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetDRCParam(W_ST_MSGIPCSSDRCParam stCfg)
{
	W_ST_MsgIPCSSDRCParamReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.stCfg.u8DRCMode = stCfg.u8DRCMode;
	stReq.stCfg.u32DRCVal = stCfg.u32DRCVal;



	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_DRC_REQ, sizeof(W_ST_MsgIPCSSDRCParamReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_DRC_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

/**
* @brief	获取当前BLC参数
* @param	pstCfg	        blc参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetBLCParam(W_ST_MSGIPCSSBLCParam *pstCfg)
{
	W_ST_MsgIPCSSBLCParamResp stResp;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_BLC_REQ, 0, NULL);
	if(s32Ret != W_SUCC){
		printf("W_MsgIPCStreamGetBLCParam:W_MsgLocalSocketSend error!\n");
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_IMG_BLC_ACK, sizeof(W_ST_MsgIPCSSBLCParamResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stResp.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			pstCfg->u8BLCMode= (W_U8)stResp.stCfg.eBlcMode;
			pstCfg->u32AutoBLCVal = stResp.stCfg.s32AutoBlcStr;
			pstCfg->stRect.u32ImageWidth = stResp.stCfg.stBlcRect.u32ImageWidth;
			pstCfg->stRect.u32ImageHeight = stResp.stCfg.stBlcRect.u32ImageHeight;
			pstCfg->stRect.u32BLCRectX = stResp.stCfg.stBlcRect.u32BLCRectX;
			pstCfg->stRect.u32BLCRectY = stResp.stCfg.stBlcRect.u32BLCRectY;
			pstCfg->stRect.u32BLCRectW = stResp.stCfg.stBlcRect.u32BLCRectW;
			pstCfg->stRect.u32BLCRectH = stResp.stCfg.stBlcRect.u32BLCRectH;
			pstCfg->u32BLCVal= stResp.stCfg.s32BlcStr;
			pstCfg->u32HLCVal = stResp.stCfg.s32HlcStr;
		}
	}
	else
	{
		printf("W_MsgIPCStreamGetBLCParam:W_MsgLocalMsgRecv error!\n");
	}

EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;

}

/**
* @brief	设置当前BLC参数
* @param	pstCfg	        blc参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetBLCParam(W_ST_MSGIPCSSBLCParam stCfg)
{
	W_ST_MsgIPCSSBLCParamReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.stCfg.eBlcMode = stCfg.u8BLCMode;
	stReq.stCfg.s32AutoBlcStr = stCfg.u32AutoBLCVal;
	stReq.stCfg.stBlcRect.u32ImageWidth = stCfg.stRect.u32ImageWidth;
	stReq.stCfg.stBlcRect.u32ImageHeight = stCfg.stRect.u32ImageHeight;
	stReq.stCfg.stBlcRect.u32BLCRectX = stCfg.stRect.u32BLCRectX;
	stReq.stCfg.stBlcRect.u32BLCRectY = stCfg.stRect.u32BLCRectY;
	stReq.stCfg.stBlcRect.u32BLCRectW = stCfg.stRect.u32BLCRectW;
	stReq.stCfg.stBlcRect.u32BLCRectH = stCfg.stRect.u32BLCRectH;
	stReq.stCfg.s32BlcStr = stCfg.u32BLCVal;
	stReq.stCfg.s32HlcStr = stCfg.u32HLCVal;

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_BLC_REQ, sizeof(W_ST_MsgIPCSSBLCParamReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_IMG_BLC_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

/**
* @brief	获取聚焦模式
* @param	u8FocusMode	        聚焦模式, 0-工厂调焦模式, 1-正常模式
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetFocusMode(W_U8 *u8FocusMode)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_IMG_FOCUS_MODE_REQ, W_MSG_IPC_SS_GET_IMG_FOCUS_MODE_ACK, u8FocusMode);
}

/**
* @brief	设置聚焦模式
* @param	u8FocusMode	        聚焦模式, 0-工厂调焦模式, 1-正常模式
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetFocusMode(W_U8 u8FocusMode)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_IMG_FOCUS_MODE_REQ, W_MSG_IPC_SS_SET_IMG_FOCUS_MODE_ACK, u8FocusMode);
}




/**
* @brief	获取当前中心翻转状态
* @param	pu8CenterFlip	返回当前中心翻转状态，0：关闭，1：开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetCenterFlip(W_U8 *pu8CenterFlip)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_CENTERFLIP_REQ, W_MSG_IPC_SS_GET_CENTERFLIP_ACK, pu8CenterFlip);
}

/**
* @brief	设置当前中心翻转状态
* @param	u8CenterFlip	中心翻转状态，0：关闭，1：开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetCenterFlip(W_U8 u8CenterFlip)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_CENTERFLIP_REQ, W_MSG_IPC_SS_SET_CENTERFLIP_ACK, u8CenterFlip);
}


/**
* @brief	获取当前WDR模式
* @param	pu8WDRMode		返回当前WDR模式，0：关闭，1：开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetWDRMode(W_U8 *pu8WDRMode)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_IMG_WDRMODE_REQ, W_MSG_IPC_SS_GET_IMG_WDRMODE_ACK, pu8WDRMode);
}

/**
* @brief	设置当前WDR模式
* @param	u8WDRMode		WDR模式，0：关闭，1：开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetWDRMode(W_U8 u8WDRMode)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_IMG_WDRMODE_REQ, W_MSG_IPC_SS_SET_IMG_WDRMODE_ACK, u8WDRMode);
}


W_S32 W_MsgIPCStreamGetLdcMode(W_U8 *pu8WDRMode)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_IMG_LDC_REQ, W_MSG_IPC_SS_GET_IMG_LDC_ACK, pu8WDRMode);
}

W_S32 W_MsgIPCStreamSetLdcMode(W_U8 u8WDRMode)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_IMG_LDC_REQ, W_MSG_IPC_SS_SET_IMG_LDC_ACK, u8WDRMode);
}

W_S32 W_MsgIPCStreamGetScene(W_U8 *pu8Scene)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_SCENE_REQ, W_MSG_IPC_SS_GET_SCENE_ACK, pu8Scene);
}

W_S32 W_MsgIPCStreamSetScene(W_U8 u8Scene)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_SCENE_REQ, W_MSG_IPC_SS_SET_SCENE_ACK, u8Scene);
}

/**
* @brief	获取当前亮度补偿值
* @param	pu8LuminCps		返回当前亮度补偿值(0-100)
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetLuminCps(W_U8 *pu8LuminCps)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_IMG_LUMINCPS_REQ, W_MSG_IPC_SS_GET_IMG_LUMINCPS_ACK, pu8LuminCps);
}

/**
* @brief	设置亮度补偿值
* @param	u8LuminCps		设置亮度补偿值(0-100)
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetLuminCps(W_U8 u8LuminCps)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_IMG_LUMINCPS_REQ, W_MSG_IPC_SS_SET_IMG_LUMINCPS_ACK, u8LuminCps);
}

/* 备用 */
static W_S32 W_MsgIPCPTZSetCommCfg(W_U32 u32Req, W_U32 u32ACK, W_U8 u8Cfg)
{
	W_ST_MsgIPCPTZCommonCfgReq stReq;
	W_ST_MsgIPCPTZCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_PTZ_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.u8CfgReq = u8Cfg;

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, u32Req, sizeof(W_ST_MsgIPCPTZCommonCfgReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, u32ACK, sizeof(W_ST_MsgIPCPTZCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

/**
* @brief	变倍
* @param	s32Direction	方向: 0-拉远, 1-拉近
* @param	s32Step			步数: 0-小步, 1-大步
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamPTZZoom(W_S32 s32Direction, W_S32 s32Step)
{
	W_ST_MsgIPCPTZCfgReq stReq;
	W_ST_MsgIPCPTZCommonACK stAck;
	W_S32 s32Stop = 0;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_PTZ_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.stCfg.s32Direction = s32Direction;
	stReq.stCfg.s32Step = s32Step;


	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_PTZ_ZOOM_REQ, sizeof(W_ST_MsgIPCPTZCfgReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}

	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_PTZ_ZOOM_ACK, sizeof(W_ST_MsgIPCPTZCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}


/**
* @brief	聚焦
* @param	s32Direction	方向: 0-聚远, 1-聚近
* @param	s32Step			步数: 0-小步, 1-大步
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamPTZFocus(W_S32 s32Direction, W_S32 s32Step)
{
	W_ST_MsgIPCPTZCfgReq stReq;
	W_ST_MsgIPCPTZCommonACK stAck;
	W_S32 s32Stop = 0;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_PTZ_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.stCfg.s32Direction = s32Direction;
	stReq.stCfg.s32Step = s32Step;

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_PTZ_FOCUS_REQ, sizeof(W_ST_MsgIPCPTZCfgReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_PTZ_FOCUS_ACK, sizeof(W_ST_MsgIPCPTZCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

/**
* @brief	变倍/聚焦 复位
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamPTZFZReset()
{
	return W_MsgIPCPTZSetCommCfg(W_MSG_IPC_PTZ_FZRESET_REQ, W_MSG_IPC_PTZ_FZRESET_ACK, 0);
}

/**
* @brief	自动聚焦
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamPTZAutoFocus()
{
	return 0;//当前设备之间存在公差，自动聚焦无法通用
	W_ST_MsgIPCPTZCommonCfgReq stReq;
	W_ST_MsgIPCPTZCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_PTZ_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.u8CfgReq = 0;

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_PTZ_AUTO_FOCUS_REQ, sizeof(W_ST_MsgIPCPTZCommonCfgReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_PTZ_AUTO_FOCUS_ACK, sizeof(W_ST_MsgIPCPTZCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}


/**
* @brief	获取当前是否保留人脸图片
* @param	pu8ReserveFace	返回当前是否保留人脸图片, 0:否, 1:是
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetReserveFace(W_U8 *pu8ReserveFace)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_RESERVE_FACE_REQ, W_MSG_IPC_SS_GET_RESERVE_FACE_ACK, pu8ReserveFace);
}

/**
* @brief	设置是否保留人脸图片
* @param	u8ReserveFace	保留人脸图片, 0:否, 1:是
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetReserveFace(W_U8 u8ReserveFace)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_RESERVE_FACE_REQ, W_MSG_IPC_SS_SET_RESERVE_FACE_ACK, u8ReserveFace);
}

/**
* @brief	获取当前是否绘制人脸框
* @param	pu8DrawFaceRange	返回当前是否绘制人脸框, 0:否, 1:是
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetDrawFaceRange(W_U8 *pu8DrawFaceRange)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_DRWA_FACE_RANGE_REQ, W_MSG_IPC_SS_GET_DRWA_FACE_RANGE_ACK, pu8DrawFaceRange);
}

/**
* @brief	设置是否绘制人脸框
* @param	u8DrawFaceRange	绘制人脸框, 0:否, 1:是
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetDrawFaceRange(W_U8 u8DrawFaceRange)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_DRWA_FACE_RANGE_REQ, W_MSG_IPC_SS_SET_DRWA_FACE_RANGE_ACK, u8DrawFaceRange);
}

W_S32 W_MsgIPCStreamGetPflowHotEnable(W_U8 *pu8PflowHotEnable)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_PFLOWHOT_ENABLE_REQ, W_MSG_IPC_SS_GET_PFLOWHOT_ENABLE_ACK, pu8PflowHotEnable);
}

W_S32 W_MsgIPCStreamSetPflowHotEnable(W_U8 u8PflowHotEnable)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_PFLOWHOT_ENABLE_REQ, W_MSG_IPC_SS_SET_PFLOWHOT_ENABLE_ACK, u8PflowHotEnable);
}

// static void W_DumpOSDParams(W_ST_MSGIPCSSOSDParams *pstOSDParams)
// {
//     int i;
//     for (i = 0; i < pstOSDParams->s32OSDNum; i++) {
//         printf("osd[%d].enable = %d\n", i, pstOSDParams->astOSDParam[i].bEnable);
//         printf("osd[%d].s32PosX = %d\n", i, pstOSDParams->astOSDParam[i].s32PosX);
//         printf("osd[%d].s32PosY = %d\n", i, pstOSDParams->astOSDParam[i].s32PosY);
//         printf("osd[%d].s32Width = %d\n",i,  pstOSDParams->astOSDParam[i].s32Width);
//         printf("osd[%d].s32Height = %d\n", i, pstOSDParams->astOSDParam[i].s32Height);
//         printf("osd[%d].au8Type = \"%s\"\n", i, pstOSDParams->astOSDParam[i].au8Type);
//         printf("osd[%d].au8Content = \"%s\"\n", i, pstOSDParams->astOSDParam[i].au8Content);
//     }
// }
/**
* @brief	获取OSD参数
* @param	pstOSDParams		当前OSD配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetOSDParams(W_ST_MSGIPCSSOSDParams *pstOSDParams)
{
	W_ST_MsgIPCSSOSDParamsResp stResp;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_OSD_PARAMS_REQ, 0, NULL);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_OSD_PARAMS_ACK, sizeof(W_ST_MsgIPCSSOSDParamsResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stResp.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			pstOSDParams->s32OSDNum = stResp.stCfg.s32OSDNum;
			int i;
			for (i = 0; i < pstOSDParams->s32OSDNum; i++) {
				pstOSDParams->astOSDParam[i].bEnable = stResp.stCfg.astOSDParam[i].bEnable;
				pstOSDParams->astOSDParam[i].s32PosX = stResp.stCfg.astOSDParam[i].s32PosX;
				pstOSDParams->astOSDParam[i].s32PosY = stResp.stCfg.astOSDParam[i].s32PosY;
				pstOSDParams->astOSDParam[i].s32Width = stResp.stCfg.astOSDParam[i].s32Width;
				pstOSDParams->astOSDParam[i].s32Height = stResp.stCfg.astOSDParam[i].s32Height;
				pstOSDParams->astOSDParam[i].s32FontSize = stResp.stCfg.astOSDParam[i].s32FontSize;
				strncpy((char *) pstOSDParams->astOSDParam[i].au8Type, (const char *) stResp.stCfg.astOSDParam[i].au8Type, sizeof(pstOSDParams->astOSDParam[i].au8Type));
				strncpy((char *) pstOSDParams->astOSDParam[i].au8Content, (const char *) stResp.stCfg.astOSDParam[i].au8Content, sizeof(pstOSDParams->astOSDParam[i].au8Content));
			}
			// W_DumpOSDParams(pstOSDParams);
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

/**
* @brief	设置OSD参数
* @param	stOSDParams	需要设置OSD配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetOSDParams(W_ST_MSGIPCSSOSDParams stOSDParams)
{
	W_ST_MsgIPCSSOSDParamsReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.stCfg.s32OSDNum = stOSDParams.s32OSDNum;
	int i;
	for (i = 0; i < stOSDParams.s32OSDNum; i++) {
		stReq.stCfg.astOSDParam[i].bEnable = stOSDParams.astOSDParam[i].bEnable;
		stReq.stCfg.astOSDParam[i].s32PosX = stOSDParams.astOSDParam[i].s32PosX;
		stReq.stCfg.astOSDParam[i].s32PosY = stOSDParams.astOSDParam[i].s32PosY;
		stReq.stCfg.astOSDParam[i].s32Width = stOSDParams.astOSDParam[i].s32Width;
		stReq.stCfg.astOSDParam[i].s32Height = stOSDParams.astOSDParam[i].s32Height;
		stReq.stCfg.astOSDParam[i].s32FontSize = stOSDParams.astOSDParam[i].s32FontSize;
		strncpy((char *) stReq.stCfg.astOSDParam[i].au8Type, (const char *) stOSDParams.astOSDParam[i].au8Type, sizeof(stReq.stCfg.astOSDParam[i].au8Type));
		strncpy((char *) stReq.stCfg.astOSDParam[i].au8Content, (const char *) stOSDParams.astOSDParam[i].au8Content, sizeof(stReq.stCfg.astOSDParam[i].au8Content));
	}

	// W_DumpOSDParams((W_ST_MSGIPCSSOSDParams *)&stReq.stCfg);
	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_OSD_PARAMS_REQ, sizeof(W_ST_MsgIPCSSOSDParamsReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_OSD_PARAMS_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT_MID, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}


/**
* @brief	获取VDA参数
* @param	pstVDAParams		当前VDA配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetVDAParams(W_ST_MSGIPCSSVDAParams *pstVDAParams)
{
	W_ST_MsgIPCSSVDAParamsResp stResp;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_VDA_PARAMS_REQ, 0, NULL);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_VDA_PARAMS_ACK, sizeof(W_ST_MsgIPCSSVDAParamsResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stResp.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
        else{
            pstVDAParams->s32ViChn      = stResp.stCfg.s32ViChn;
            pstVDAParams->s32VdaChn     = stResp.stCfg.s32VdaChn;
            pstVDAParams->vDetectType   = stResp.stCfg.vDetectType;
            pstVDAParams->vDetectEnable = stResp.stCfg.vDetectEnable;
            pstVDAParams->vDetectSense  = stResp.stCfg.vDetectSense;
            pstVDAParams->vDtectAreaNum = stResp.stCfg.vDtectAreaNum;
        	int i;
        	for (i = 0; i < pstVDAParams->vDtectAreaNum; i++){
                pstVDAParams->astMDArea[i].s32Left   = stResp.stCfg.astMDArea[i].s32Left;
                pstVDAParams->astMDArea[i].s32Top    = stResp.stCfg.astMDArea[i].s32Top;
                pstVDAParams->astMDArea[i].s32Width  = stResp.stCfg.astMDArea[i].s32Width;
                pstVDAParams->astMDArea[i].s32Height = stResp.stCfg.astMDArea[i].s32Height;
        	}
        }
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

/**
* @brief	设置VDA参数
* @param	stVDAParams	需要设置VDA配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetVDAParams(W_ST_MSGIPCSSVDAParams stVDAParams)
{
	W_ST_MsgIPCSSVDAParamsReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}
    
    memset(&stReq, 0, sizeof(stReq));
    stReq.stCfg.s32ViChn      = stVDAParams.s32ViChn;
    stReq.stCfg.s32VdaChn     = stVDAParams.s32VdaChn;
    stReq.stCfg.vDetectType   = stVDAParams.vDetectType;
    stReq.stCfg.vDetectEnable = stVDAParams.vDetectEnable;
    stReq.stCfg.vDetectSense  = stVDAParams.vDetectSense;
    stReq.stCfg.vDtectAreaNum = stVDAParams.vDtectAreaNum;
    int i;
	for (i = 0; i < stVDAParams.vDtectAreaNum; i++) {
		stReq.stCfg.astMDArea[i].s32Left   = stVDAParams.astMDArea[i].s32Left;
		stReq.stCfg.astMDArea[i].s32Top    = stVDAParams.astMDArea[i].s32Top;
		stReq.stCfg.astMDArea[i].s32Width  = stVDAParams.astMDArea[i].s32Width;
		stReq.stCfg.astMDArea[i].s32Height = stVDAParams.astMDArea[i].s32Height;
	}
    
	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_VDA_PARAMS_REQ, sizeof(W_ST_MsgIPCSSVDAParamsReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_VDA_PARAMS_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, 6000, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}


/**
* @brief	触发RTMP推流
* @param	avurl	推流地址
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamTriggerRTMPPush(W_U8 *avurl)
{
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if (s32PeerSocket < 0)
	{
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_Trigger_RTMP_Push_REQ, strlen((char *)avurl), avurl);
	if (s32Ret != W_SUCC)
	{
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_Trigger_RTMP_Push_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8 *)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if (W_SUCC == s32Ret)
	{
		if (stAck.u8Result != W_MSG_RESP_ACK)
		{
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if (s32PeerSocket > 0)
	{
		close(s32PeerSocket);
	}
	return s32Ret;
}

W_S32 W_MsgIPCStreamTriggerRTMPPushAudioCall(W_U8 *avurl)
{
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if (s32PeerSocket < 0)
	{
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_Trigger_RTMP_Push_AudioCall_REQ, strlen((char *)avurl), avurl);
	if (s32Ret != W_SUCC)
	{
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_Trigger_RTMP_Push_AudioCall_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8 *)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if (W_SUCC == s32Ret)
	{
		if (stAck.u8Result != W_MSG_RESP_ACK)
		{
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if (s32PeerSocket > 0)
	{
		close(s32PeerSocket);
	}
	return s32Ret;
}

/**
* @brief	获取视频参数
* @param	pstVideoParams	当前视频配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetVideoParams(W_ST_MSGIPCSSVideoParams *pstVideoParams)
{
	W_ST_MsgIPCSSVideoParamsResp stResp;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	stResp.stCfg.u32Channel = pstVideoParams->u32Channel;
	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_VIDEO_PARAM_REQ, sizeof(W_ST_MsgIPCSSVideoParamsResp), (W_U8*)&stResp);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_VIDEO_PARAM_ACK, sizeof(W_ST_MsgIPCSSVideoParamsResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stResp.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			pstVideoParams->u32Channel = stResp.stCfg.u32Channel;
			pstVideoParams->u32Width = stResp.stCfg.u32Width;
			pstVideoParams->u32Height = stResp.stCfg.u32Height;
			pstVideoParams->u32BitrateCtl = stResp.stCfg.u32BitrateCtl;
			pstVideoParams->u32MaxBitrate = stResp.stCfg.u32MaxBitrate;
			pstVideoParams->u32MaxQP = stResp.stCfg.u32MaxQP;
			pstVideoParams->u32MinQP = stResp.stCfg.u32MinQP;
			pstVideoParams->u32FPS = stResp.stCfg.u32FPS;
			pstVideoParams->u32Profile = stResp.stCfg.u32Profile;
			pstVideoParams->u32GOP = stResp.stCfg.u32GOP;
			pstVideoParams->s32ResolutionNum = stResp.stCfg.s32ResolutionNum;
			int i;
			for (i = 0; i < pstVideoParams->s32ResolutionNum; i++) {
				/* width */
				pstVideoParams->a2u8Resolution[i][0] = stResp.stCfg.a2u8Resolution[i][0];
				/* height */
				pstVideoParams->a2u8Resolution[i][1] = stResp.stCfg.a2u8Resolution[i][1];
			}
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

W_S32 W_MsgIPCStreamUpdateUserPassword(const char *username, const char *password)
{
    W_S32 s32Ret = W_FAIL;
    W_ST_MsgIPCSSUpdateUsrPwdReq stReq;
    W_ST_MsgIPCSSCommonACK stAck;
    W_S32 s32Stop = 0;
    W_S32 s32PeerSocket = -1;

    if(!username || !password)
    {
        return W_FAIL;
    }

    memset(&stReq, 0, sizeof(W_ST_MsgIPCSSUpdateUsrPwdReq));
    strncpy(stReq.s8UserName, username, sizeof(stReq.s8UserName)-1);
    strncpy(stReq.s8Password, password, sizeof(stReq.s8Password)-1);

    s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
    if(s32PeerSocket < 0){
        return W_FAIL;
    }

    s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_UPDATE_USER_PASSWORD_REQ, sizeof(W_ST_MsgIPCSSUpdateUsrPwdReq), (W_U8*)&stReq);
    if(s32Ret != W_SUCC){
        goto EXIT;
    }

    s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_UPDATE_USER_PASSWORD_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
    if(W_SUCC == s32Ret){
        if(stAck.u8Result != W_MSG_RESP_ACK){
            s32Ret = W_FAIL;
        }
    }

EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

W_S32 W_MsgIPCStreamGetUserPassword(char *user, size_t userSize, char *passwd, size_t passwdSize)
{
    W_ST_MsgIPCSSGetUsrPwdResp stResp;
    W_S32 s32Ret = W_SUCC;
    W_S32 s32Stop = 0;
    W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
    if(s32PeerSocket < 0){
        return W_FAIL;
    }

    s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_USER_PASSWORD_REQ, 0, NULL);
    if(s32Ret != W_SUCC){
        goto EXIT;
    }
    s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_USER_PASSWORD_ACK, sizeof(W_ST_MsgIPCSSGetUsrPwdResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
    if(W_SUCC == s32Ret){
        if(stResp.u8Result != W_MSG_RESP_ACK){
             s32Ret = W_FAIL;
        }
        else{
            memset(user, 0, userSize);
            memset(passwd, 0, passwdSize);
            strncpy(user, stResp.s8UserName, userSize-1);
            strncpy(passwd, stResp.s8Password, passwdSize-1);
        }
    }
EXIT:
    if(s32PeerSocket > 0){
        close(s32PeerSocket);
    }
    return s32Ret;
}

W_S32 W_MsgIPCStreamGetVideoParamsV2(W_ST_MSGIPCSSVideoParams *pstVideoParams)
{
	W_ST_MsgIPCSSVideoParamsV2Resp stResp;
	W_S32 s32Ret = W_SUCC, i=0;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	stResp.stCfg.u32Channel = pstVideoParams->u32Channel;
	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_VIDEO_PARAM_V2_REQ, sizeof(W_ST_MsgIPCSSVideoParamsV2Resp), (W_U8*)&stResp);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_VIDEO_PARAM_V2_ACK, sizeof(W_ST_MsgIPCSSVideoParamsV2Resp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stResp.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			strncpy(pstVideoParams->s8Format, stResp.stCfg.s8Format, sizeof(pstVideoParams->s8Format)-1);
			pstVideoParams->u32Channel = stResp.stCfg.u32Channel;
			pstVideoParams->u32Width = stResp.stCfg.u32Width;
			pstVideoParams->u32Height = stResp.stCfg.u32Height;
			pstVideoParams->u32BitrateCtl = stResp.stCfg.u32BitrateCtl;
			pstVideoParams->u32MaxBitrate = stResp.stCfg.u32MaxBitrate;
			pstVideoParams->u32MaxQP = stResp.stCfg.u32MaxQP;
			pstVideoParams->u32MinQP = stResp.stCfg.u32MinQP;
			pstVideoParams->u32FPS = stResp.stCfg.u32FPS;
			pstVideoParams->u32Profile = stResp.stCfg.u32Profile;
			pstVideoParams->u32GOP = stResp.stCfg.u32GOP;
			pstVideoParams->s32ResolutionNum = stResp.stCfg.s32ResolutionNum;
			for (i = 0; i < pstVideoParams->s32ResolutionNum; i++) {
				/* width */
				pstVideoParams->a2u8Resolution[i][0] = stResp.stCfg.a2u8Resolution[i][0];
				/* height */
				pstVideoParams->a2u8Resolution[i][1] = stResp.stCfg.a2u8Resolution[i][1];
			}
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}


/**
* @brief	设置视频参数
* @param	stVideoParams	需要设置视频配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetVideoParams(W_ST_MSGIPCSSVideoParams stVideoParams)
{
	W_ST_MsgIPCSSVideoParamsReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.stCfg.u32Channel = stVideoParams.u32Channel;
	stReq.stCfg.u32Width = stVideoParams.u32Width;
	stReq.stCfg.u32Height = stVideoParams.u32Height;
	stReq.stCfg.u32BitrateCtl = stVideoParams.u32BitrateCtl;
	stReq.stCfg.u32MaxBitrate = stVideoParams.u32MaxBitrate;
	stReq.stCfg.u32MaxQP = stVideoParams.u32MaxQP;
	stReq.stCfg.u32MinQP = stVideoParams.u32MinQP;
	stReq.stCfg.u32FPS = stVideoParams.u32FPS;
	stReq.stCfg.u32Profile = stVideoParams.u32Profile;
	stReq.stCfg.u32GOP = stVideoParams.u32GOP;


	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_VIDEO_PARAM_REQ, sizeof(W_ST_MsgIPCSSVideoParamsReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_VIDEO_PARAM_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT_MID, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

W_S32 W_MsgIPCStreamSetVideoParamsV2(W_ST_MSGIPCSSVideoParams stVideoParams)
{
	W_ST_MsgIPCSSVideoParamsV2Req stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.stCfg.u32Channel = stVideoParams.u32Channel;
	stReq.stCfg.u32Width = stVideoParams.u32Width;
	stReq.stCfg.u32Height = stVideoParams.u32Height;
	stReq.stCfg.u32BitrateCtl = stVideoParams.u32BitrateCtl;
	stReq.stCfg.u32MaxBitrate = stVideoParams.u32MaxBitrate;
	stReq.stCfg.u32MaxQP = stVideoParams.u32MaxQP;
	stReq.stCfg.u32MinQP = stVideoParams.u32MinQP;
	stReq.stCfg.u32FPS = stVideoParams.u32FPS;
	stReq.stCfg.u32Profile = stVideoParams.u32Profile;
	stReq.stCfg.u32GOP = stVideoParams.u32GOP;
	strncpy(stReq.stCfg.s8Format, stVideoParams.s8Format, sizeof(stReq.stCfg.s8Format)-1);

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_VIDEO_PARAM_V2_REQ, sizeof(W_ST_MsgIPCSSVideoParamsV2Req), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_VIDEO_PARAM_V2_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT_LONG, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}


/**
* @brief	获取音频参数
* @param	pstAudioParams	当前音频配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetAudioParams(W_ST_MSGIPCSSAudioParams *pstAudioParams)
{
	W_ST_MsgIPCSSAudioParamsResp stResp;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_AUDIO_PARAM_REQ, 0, NULL);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_AUDIO_PARAM_ACK, sizeof(W_ST_MsgIPCSSAudioParamsResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stResp.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			pstAudioParams->s32EncType = stResp.stCfg.s32EncType;
			pstAudioParams->s32SampleRate = stResp.stCfg.s32SampleRate;
			pstAudioParams->s32InputVolume = stResp.stCfg.s32InputVolume;
			pstAudioParams->s32OutputVolume = stResp.stCfg.s32OutputVolume;
			pstAudioParams->bInputMuteOn = stResp.stCfg.bInputMuteOn;
			pstAudioParams->bOutPutMuteOn = stResp.stCfg.bOutPutMuteOn;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

/**
* @brief	设置音频参数
* @param	stAudioParams	需要设置音频配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetAudioParams(W_ST_MSGIPCSSAudioParams stAudioParams)
{
	W_ST_MsgIPCSSAudioParamsReq stReq;
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.stCfg.s32EncType = stAudioParams.s32EncType;
	stReq.stCfg.s32SampleRate = stAudioParams.s32SampleRate;
	stReq.stCfg.s32InputVolume = stAudioParams.s32InputVolume;
	stReq.stCfg.s32OutputVolume = stAudioParams.s32OutputVolume;
	stReq.stCfg.bInputMuteOn = stAudioParams.bInputMuteOn;
	stReq.stCfg.bOutPutMuteOn = stAudioParams.bOutPutMuteOn;

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_AUDIO_PARAM_REQ, sizeof(W_ST_MsgIPCSSAudioParamsReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_AUDIO_PARAM_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}

W_S32 W_MsgIPCStreamRequestIDR(W_U8 u8Chn)
{
    return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_REQUEST_IDR_REQ, W_MSG_IPC_SS_REQUEST_IDR_ACK, u8Chn);
}

/**
* @brief	播放音频
* @param	ps8AudioFile	音频文件
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamAudioSpeaker(const W_S8 *ps8AudioFile)
{
	W_ST_MsgIPCSSCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if (s32PeerSocket < 0)
	{
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_AUDIO_SPEAKER_REQ, strlen((char *)ps8AudioFile), (W_U8 *) ps8AudioFile);
	if (s32Ret != W_SUCC)
	{
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_AUDIO_SPEAKER_ACK, sizeof(W_ST_MsgIPCSSCommonACK), (W_U8 *)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if (W_SUCC == s32Ret)
	{
		if (stAck.u8Result != W_MSG_RESP_ACK)
		{
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if (s32PeerSocket > 0)
	{
		close(s32PeerSocket);
	}
	return s32Ret;
}

/**
* @brief	获取FV值
* @param	ps32Fv			fv值
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetISPFv(W_S32 *ps32Fv)
{
	W_ST_MsgIPCSSCommonCfgReq stReq;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_ISPFV_REQ, sizeof(W_ST_MsgIPCSSCommonCfgReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}

	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_ISPFV_ACK, sizeof(W_S32), (W_U8*)ps32Fv, W_MSG_WAIT_TIMEOUT, &s32Stop);

EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}


/**
* @brief	设置电机指令
* @param	stVideoParams	需要设置视频配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetMotorCmd(W_S32 IspDev,W_U32 eIspMotorCmd,W_U32* val)
{
	W_ST_MsgSetIspMotorCmdParamReq stReq;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;

	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.stMotorParam.s32IspDev = IspDev;
	stReq.stMotorParam.u32MotorCmd = eIspMotorCmd;
	stReq.stMotorParam.u32Val = *val;


	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_ISPMOTORCMD_REQ, sizeof(W_ST_MsgSetIspMotorCmdParamReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_ISPMOTORCMD_ACK, sizeof(W_U32), (W_U8*)val, W_MSG_WAIT_TIMEOUT, &s32Stop);
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}


static W_S32 _W_MsgIPCStreamCommonHandler(W_S8 *pstServerName,
			W_VOID *pvReqData, W_U32 u32ReqDataLen,
			W_VOID *pvRespData, W_U32 u32RespDataLen,
			W_U32 u32Req, W_U32 u32Ack, W_S32 s32TimeoutMs)
{
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;

	if (!pstServerName || !pvReqData || !pvRespData) {
		return W_FAIL;
	}

	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(pstServerName);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, u32Req, u32ReqDataLen, (W_U8*) pvReqData);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}

	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, u32Ack, u32RespDataLen, (W_U8*)pvRespData, s32TimeoutMs, &s32Stop);

EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}

	return s32Ret;
}

static W_S32 _W_MsgIPCStreamFaceHandler(W_S8 *pstServerName, W_VOID *pvReqData, W_U32 u32ReqDataLen, W_U32 u32Req, W_U32 u32Ack, W_S32 s32TimeoutMs)
{
	return _W_MsgIPCStreamCommonHandler(pstServerName,
			pvReqData, u32ReqDataLen,
			pvReqData, u32ReqDataLen,
			u32Req, u32Ack, s32TimeoutMs);
}

static W_S32 W_MsgIPCStreamCommonHandler(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp,
		W_U32 u32Req, W_U32 u32Ack, W_S32 s32TimeoutMs)
{
	return _W_MsgIPCStreamCommonHandler(W_IPCSS_MSG_SERVER_NAME,
			pstReq, pstReq->u32TotalLen,
			pstResp, pstResp->u32TotalLen,
			u32Req, u32Ack, s32TimeoutMs);
}

static W_S32 W_MsgIPCStreamFaceHandler(W_VOID *pvReqData, W_U32 u32ReqDataLen, W_U32 u32Req, W_U32 u32Ack, W_S32 s32TimeoutMs)
{
	return _W_MsgIPCStreamFaceHandler(W_IPCSS_MSG_SERVER_NAME, pvReqData, u32ReqDataLen, u32Req, u32Ack, s32TimeoutMs);
}

static W_S32 W_MsgIPCStreamAppWtdHandler(W_VOID *pvReqData, W_U32 u32ReqDataLen, W_U32 u32Req, W_U32 u32Ack, W_S32 s32TimeoutMs)
{
	return _W_MsgIPCStreamFaceHandler(W_APPWTD_MSG_SERVER_NAME, pvReqData, u32ReqDataLen, u32Req, u32Ack, s32TimeoutMs);
}

W_S32 W_MsgIPCStreamCreateFaceGroup(W_ST_MsgFaceGroupReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_CREATE_GROUP_REQ, W_MSG_IPC_SS_CREATE_GROUP_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamUpdateFaceGroup(W_ST_MsgFaceGroupReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_UPDATE_GROUP_REQ, W_MSG_IPC_SS_UPDATE_GROUP_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamDeleteFaceGroup(W_ST_MsgFaceGroupReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_DELETE_GROUP_REQ, W_MSG_IPC_SS_DELETE_GROUP_ACK, 10*1000);
}

W_S32 W_MsgIPCStreamQueryGroupList(W_ST_MsgFaceGroupReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_QUERY_GROUP_REQ, W_MSG_IPC_SS_QUERY_GROUP_ACK, 10*1000);
}

W_S32 W_MsgIPCStreamAddFaceToGroup(W_ST_MsgFaceInfoReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_ADD_FACE_TO_GROUP_REQ,
						W_MSG_IPC_SS_ADD_FACE_TO_GROUP_ACK, 10 * 1000);
}

W_S32 W_MsgIPCStreamDelFaceFromGroup(W_ST_MsgFaceInfoReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_DEL_FACE_FROM_GROUP_REQ,
						W_MSG_IPC_SS_DEL_FACE_FROM_GROUP_ACK, 10 * 1000);
}

W_S32 W_MsgIPCStreamUpdateFaceToGroup(W_ST_MsgFaceInfoReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_UPDATE_FACE_TO_GROUP_REQ,
						W_MSG_IPC_SS_UPDATE_FACE_TO_GROUP_ACK, 10 * 1000);
}


W_S32 W_MsgIPCStreamQueryFaceList(W_ST_MsgFaceInfoReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_QUERY_FACELIST_REQ,
						W_MSG_IPC_SS_QUERY_FACELIST_ACK, 10 * 1000);
}

W_S32 W_MsgIPCStreamSearchFeature(W_ST_MsgFaceSearchReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_SERACH_FEATURE_REQ,
						W_MSG_IPC_SS_SERACH_FEATURE_ACK, 3 * 1000);
}


W_S32 W_MsgIPCStreamGetFaceParam(W_ST_MsgFaceParamReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_GET_FACEPARAM_REQ,
						W_MSG_IPC_SS_GET_FACEPARAM_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamSetFaceParam(W_ST_MsgFaceParamReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_SET_FACEPARAM_REQ,
						W_MSG_IPC_SS_SET_FACEPARAM_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamGetShareLib(W_ST_MsgShareLibReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_GET_SHARE_LIB_REQ,
						W_MSG_IPC_SS_GET_SHARE_LIB_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamSetShareLib(W_ST_MsgShareLibReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_SET_SHARE_LIB_REQ,
						W_MSG_IPC_SS_SET_SHARE_LIB_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamGetMODetect(W_ST_MsgMODetectParamReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_GET_MODETECT_REQ,
						W_MSG_IPC_SS_GET_MODETECT_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamSetMODetect(W_ST_MsgMODetectParamReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_SET_MODETECT_REQ,
						W_MSG_IPC_SS_SET_MODETECT_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamGetClerkCorrectRule(W_ST_MsgClerkCorrectParamReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_GET_CLERKCORRECTRULE_REQ,
						W_MSG_IPC_SS_GET_CLERKCORRECTRULE_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamSetClerkCorrectRule(W_ST_MsgClerkCorrectParamReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_SET_CLERKCORRECTRULE_REQ,
						W_MSG_IPC_SS_SET_CLERKCORRECTRULE_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamResetCorrectClerk(W_ST_MsgResetCorrectClerkReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_GET_RESETCORRECTCLERK_REQ,
						W_MSG_IPC_SS_GET_RESETCORRECTCLERK_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamGetPflow(W_ST_MsgPflowParamReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_GET_PFLOW_REQ,
						W_MSG_IPC_SS_GET_PFLOW_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamSetPflow(W_ST_MsgPflowParamReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_SET_PFLOW_REQ,
						W_MSG_IPC_SS_SET_PFLOW_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamSetHotSpot(W_ST_MsgHotSpotParamReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_SET_HOTSPOT_REQ,
						W_MSG_IPC_SS_SET_HOTSPOT_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamGetAlgoList(W_ST_MsgAlgoListReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_GET_ALGO_LIST_REQ,
						W_MSG_IPC_SS_GET_ALGO_LIST_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamSetAlgoList(W_ST_MsgAlgoListReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_SET_ALGO_LIST_REQ,
						W_MSG_IPC_SS_SET_ALGO_LIST_ACK, 20 * 1000);
}

W_S32 W_MsgIPCStreamGetAlgoRule(W_ST_MsgAlgoRuleReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_GET_ALGO_RULE_REQ,
						W_MSG_IPC_SS_GET_ALGO_RULE_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamSetAlgoRule(W_ST_MsgAlgoRuleReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_SET_ALGO_RULE_REQ,
						W_MSG_IPC_SS_SET_ALGO_RULE_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamGetPflowPass(W_ST_MsgPflowPassReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_GET_PFLOW_PASS_REQ,
						W_MSG_IPC_SS_GET_PFLOW_PASS_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamSetPflowPass(W_ST_MsgPflowPassReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_SET_PFLOW_PASS_REQ,
						W_MSG_IPC_SS_SET_PFLOW_PASS_ACK, 3 * 1000);
}


W_S32 W_MsgIPCStreamGetAlgoCapa(W_ST_MsgAlgoCapabiliteReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_GET_ALGO_CAPA_REQ,
						W_MSG_IPC_SS_GET_ALGO_CAPA_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamGetAlgoActivate(W_ST_MsgAlgoActivateReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_GET_ALGO_ACTIVATE_REQ,
						W_MSG_IPC_SS_GET_ALGO_ACTIVATE_ACK, 3 * 1000);
}


W_S32 W_MsgIPCStreamSetAlgoActivate(W_ST_MsgAlgoActivateReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_SET_ALGO_ACTIVATE_REQ,
						W_MSG_IPC_SS_SET_ALGO_ACTIVATE_ACK, 30 * 1000);
}

W_S32 W_MsgIPCStreamGetAlgoConfig(W_ST_MsgAlgoConfigReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_GET_ALGO_CONFIG_REQ,
						W_MSG_IPC_SS_GET_ALGO_CONFIG_ACK, 3 * 1000);
}


W_S32 W_MsgIPCStreamSetAlgoConfig(W_ST_MsgAlgoConfigReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_SET_ALGO_CONFIG_REQ,
						W_MSG_IPC_SS_SET_ALGO_CONFIG_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamDelAlgoConfig(W_ST_MsgDelAlgoCnfReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_DEL_ALGO_CONFIG_REQ,
						W_MSG_IPC_SS_DEL_ALGO_CONFIG_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamGetWebSvrPort(W_ST_MsgWebSvrPortReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_GET_WEB_SVR_PORT_REQ,
						W_MSG_IPC_SS_GET_WEB_SVR_PORT_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamGetIPCMoveConfig(W_ST_MsgIPCMoveCnfReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_GET_IPCMOVE_CONFIG_REQ,
						W_MSG_IPC_SS_GET_IPCMOVE_CONFIG_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamSetIPCMoveConfig(W_ST_MsgIPCMoveCnfReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_SET_IPCMOVE_CONFIG_REQ,
						W_MSG_IPC_SS_SET_IPCMOVE_CONFIG_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamSetAlgoStdPic(W_ST_MsgAlgoStdPicReq *pstReq)
{
	return W_MsgIPCStreamFaceHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_SS_SET_ALGO_STDPIC_REQ,
						W_MSG_IPC_SS_SET_ALGO_STDPIC_ACK, 3 * 1000);
}

W_S32 W_MsgIPCStreamSetPflowHotspots(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_SET_PFLOW_HOTSPOTS_REQ,
						W_MSG_IPC_SS_SET_PFLOW_HOTSPOTS_ACK, 5*1000);
}

W_S32 W_MsgIPCStreamGetPflowHotspots(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_GET_PFLOW_HOTSPOTS_REQ,
						W_MSG_IPC_SS_GET_PFLOW_HOTSPOTS_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamDelPflowHotspots(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_DEL_PFLOW_HOTSPOTS_REQ,
						W_MSG_IPC_SS_DEL_PFLOW_HOTSPOTS_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamGetAreaOSDStatus(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_GET_AREAOSD_STATUS_REQ,
						W_MSG_IPC_SS_GET_AREAOSD_STATUS_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamSetAreaOSDStatus(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_SET_AREAOSD_STATUS_REQ,
						W_MSG_IPC_SS_SET_AREAOSD_STATUS_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamGetPflowCheck(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_GET_PFLOW_CHECK_REQ,
						W_MSG_IPC_SS_GET_PFLOW_CHECK_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamSetPflowCheck(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_SET_PFLOW_CHECK_REQ,
						W_MSG_IPC_SS_SET_PFLOW_CHECK_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamGetAlarmCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_GET_ALARM_CFG_REQ,
						W_MSG_IPC_SS_GET_ALARM_CFG_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamSetAlarmCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_SET_ALARM_CFG_REQ,
						W_MSG_IPC_SS_SET_ALARM_CFG_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamGetDayNightCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_GET_DAYNIGHT_CFG_REQ,
						W_MSG_IPC_SS_GET_DAYNIGHT_CFG_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamSetDayNightCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_SET_DAYNIGHT_CFG_REQ,
						W_MSG_IPC_SS_SET_DAYNIGHT_CFG_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamGetPflowMultiCamCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_GET_PFLOW_MULTICAM_CFG_REQ,
						W_MSG_IPC_SS_GET_PFLOW_MULTICAM_CFG_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamSetPflowMultiCamCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_SET_PFLOW_MULTICAM_CFG_REQ,
						W_MSG_IPC_SS_SET_PFLOW_MULTICAM_CFG_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamGetReidCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_GET_PFLOW_REID_CFG_REQ,
						W_MSG_IPC_SS_GET_PFLOW_REID_CFG_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamSetReidCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_SET_PFLOW_REID_CFG_REQ,
						W_MSG_IPC_SS_SET_PFLOW_REID_CFG_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamGetAlgoType(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_GET_ALGO_TYPE_REQ,
						W_MSG_IPC_SS_GET_ALGO_TYPE_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamSetAlgoType(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_SET_ALGO_TYPE_REQ,
						W_MSG_IPC_SS_SET_ALGO_TYPE_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamGetMultiLabelConfig(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_GET_MULTILABEL_CFG_REQ,
						W_MSG_IPC_SS_GET_MULTILABEL_CFG_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamSetMultiLabelConfig(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_SET_MULTILABEL_CFG_REQ,
						W_MSG_IPC_SS_SET_MULTILABEL_CFG_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamGetClothesDetect(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_GET_CLOTHES_DETECT_REQ,
						W_MSG_IPC_SS_GET_CLOTHES_DETECT_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamSetClothesDetect(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_SET_CLOTHES_DETECT_REQ,
						W_MSG_IPC_SS_SET_CLOTHES_DETECT_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamGetMultidevPassline(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_GET_MUTLIDEV_PASSLINE_REQ,
						W_MSG_IPC_SS_GET_MUTLIDEV_PASSLINE_ACK, 3*1000);
}

W_S32 W_MsgIPCStreamSetMultidevPassline(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp)
{
	return W_MsgIPCStreamCommonHandler(pstReq, pstResp, W_MSG_IPC_SS_SET_MUTLIDEV_PASSLINE_REQ,
						W_MSG_IPC_SS_SET_MUTLIDEV_PASSLINE_ACK, 3*1000);
}

/**
* @brief	获取当前人体告警状态
* @param	pu8Enable		状态, 0:关闭, 1:开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetHumanAlarm(W_U8 *pu8Enable)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_HUMAN_ALARM_REQ, W_MSG_IPC_SS_GET_HUMAN_ALARM_ACK, pu8Enable);
}

/**
* @brief	设置店外客流状态
* @param	u8Enable		状态, 0:关闭, 1:开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetOutsidePF(W_U8 u8Enable)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_OUTSIDE_PF_REQ, W_MSG_IPC_SS_SET_OUTSIDE_PF_ACK, u8Enable);
}

/**
* @brief	获取当前店外客流状态
* @param	pu8Enable		状态, 0:关闭, 1:开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetOutsidePF(W_U8 *pu8Enable)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_OUTSIDE_PF_REQ, W_MSG_IPC_SS_GET_OUTSIDE_PF_ACK, pu8Enable);
}

/**
* @brief	设置人体告警状态
* @param	u8Enable		状态, 0:关闭, 1:开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetHumanAlarm(W_U8 u8Enable)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_HUMAN_ALARM_REQ, W_MSG_IPC_SS_SET_HUMAN_ALARM_ACK, u8Enable);
}


/**
* @brief	获取当前是否开启OSD DEBUG
* @param	pu8Enable		状态, 0:关闭, 1:开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetFaceOSDDebug(W_U8 *pu8Enable)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_OSD_DEBUG_REQ, W_MSG_IPC_SS_GET_OSD_DEBUG_ACK, pu8Enable);
}

/**
* @brief	设置是否开启OSD DEBUG
* @param	u8Enable		状态, 0:关闭, 1:开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetFaceOSDDebug(W_U8 u8Enable)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_OSD_DEBUG_REQ, W_MSG_IPC_SS_SET_OSD_DEBUG_ACK, u8Enable);
}

/*
******************************
*  w_ipc_appwtd msg interface
******************************
*/
static W_S32 W_MsgIPCAWDSetCommCfg(W_U32 u32Req, W_U32 u32ACK, W_U8 u8Cfg)
{
	W_ST_MsgIPCAWDCommonCfgReq stReq;
	W_ST_MsgIPCAWDCommonACK stAck;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_APPWTD_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	memset(&stReq, 0, sizeof(stReq));
	stReq.u8CfgReq = u8Cfg;

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, u32Req, sizeof(W_ST_MsgIPCAWDCommonCfgReq), (W_U8*)&stReq);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, u32ACK, sizeof(W_ST_MsgIPCAWDCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stAck.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}
#if 0
/* -Werror flag, 保留 */
static W_S32 W_MsgIPCAWDGetCommCfg(W_U32 u32Req, W_U32 u32ACK, W_U8 *pu8Cfg)
{
	W_ST_MsgIPCAWDCommonCfgACK stACK;
	W_S32 s32Ret = W_SUCC;
	W_S32 s32Stop = 0;
	W_S32 s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_APPWTD_MSG_SERVER_NAME);
	if(s32PeerSocket < 0){
		return W_FAIL;
	}

	s32Ret = W_MsgLocalSocketSend(s32PeerSocket, u32Req, 0, NULL);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, u32ACK, sizeof(W_ST_MsgIPCAWDCommonCfgACK), (W_U8*)&stACK, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stACK.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		}
		else{
			*pu8Cfg = stACK.u8CfgResp;
		}
	}
EXIT:
	if(s32PeerSocket > 0){
		close(s32PeerSocket);
	}
	return s32Ret;
}
#endif

/*
******************************************************************************************
******************************  w_ipc_appwtd msg interface  ******************************
******************************************************************************************
*/
/**
* @brief	重启
* @param	N/A
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCAWDReboot()
{
	return W_MsgIPCAWDSetCommCfg(W_MSG_IPC_AWD_REBOOT_REQ, W_MSG_IPC_AWD_REBOOT_ACK, 0);
}

W_S32 W_MsgIPCStreamDoSystemCmd(W_ST_MsgSystemCmdReq *pstReq)
{
	return W_MsgIPCStreamAppWtdHandler((W_VOID *) pstReq, pstReq->u32TotalLen, W_MSG_IPC_AWD_SYSTEM_CMD_REQ,
						W_MSG_IPC_AWD_SYSTEM_CMD_ACK, 3 * 1000);
}

/*
******************************************************************************************
***************************  w_ipc_networking msg interface ******************************
******************************************************************************************
*/
/**
* @brief	WiFi连接
* @param	N/A
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCNWMWiFiConnect(W_S8 *ps8SSID, W_S8 *ps8PSK)
{
	W_S32 s32Ret = W_SUCC;
    W_S32 s32PeerSocket = 0;
    W_S32 s32Stop = 0;
    W_ST_MsgNWMWiFiConnCfgReq stReq;
    W_ST_MsgIPCNWMCommonACK stAck;

    memset(&stReq, 0, sizeof(stReq));
    s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCNetworking_MSG_SERVER_NAME);
    if(s32PeerSocket < 0)
    {
        return W_FAIL;
    }

    memset(stReq.stCfg.as8SSID, 0, sizeof(stReq.stCfg.as8SSID));
    strncpy(stReq.stCfg.as8SSID, ps8SSID, strlen(ps8SSID));
    stReq.stCfg.as8SSID[strlen(ps8SSID)] = '\0';

    memset(stReq.stCfg.as8PSK, 0, sizeof(stReq.stCfg.as8PSK));
    strncpy(stReq.stCfg.as8PSK, ps8PSK, strlen(ps8PSK));
    stReq.stCfg.as8PSK[strlen(ps8PSK)] = '\0';


    s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_NWM_WIFI_CONNECT_REQ,
        sizeof(W_ST_MsgNWMWiFiConnCfgReq), (W_U8 *)&stReq);
    if (s32Ret != W_SUCC)
    {
        goto EXIT;
    }

    s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_NWM_WIFI_CONNECT_ACK,
        sizeof(W_ST_MsgIPCNWMCommonACK), (W_U8*)&stAck, 8000, &s32Stop);
    if (W_SUCC == s32Ret)
    {
        if (stAck.u8Result != W_MSG_RESP_ACK)
        {
            s32Ret = W_FAIL;
        }
    }

EXIT:
    if(s32PeerSocket > 0)
    {
        close(s32PeerSocket);
    }

    return s32Ret;
}

/**
* @brief	WiFi连接状态查询
* @param	ps32Mode 网络模式
* @param	ps32State Wifi连接状态
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCNWMWiFiStatus(W_S32 *ps32Mode, W_S32 *ps32State)
{
	W_S32 s32Ret = W_SUCC;
    W_S32 s32PeerSocket = 0;
    W_S32 s32Stop = 0;
    W_ST_MsgNWMWiFiStatusResp stResp;
    W_ST_MsgIPCNWMCommonCfgReq stReq;

    s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCNetworking_MSG_SERVER_NAME);
    if(s32PeerSocket < 0)
    {
        return W_FAIL;
    }

    memset(&stReq, 0, sizeof(stReq));
	stReq.u8CfgReq = 0;

    s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_NWM_WIFI_STATUS_REQ,
        sizeof(W_ST_MsgIPCNWMCommonCfgReq), (W_U8 *)&stReq);
    if (s32Ret != W_SUCC)
    {
        goto EXIT;
    }

    s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_NWM_WIFI_STATUS_ACK,
        sizeof(W_ST_MsgNWMWiFiStatusResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
    if (W_SUCC == s32Ret)
    {
        if (stResp.u8Result != W_MSG_RESP_ACK)
        {
            s32Ret = W_FAIL;
        } else {
        	*ps32State = stResp.s32State;
        	*ps32Mode = stResp.s32Mode;
        }
    }

EXIT:
    if(s32PeerSocket > 0)
    {
        close(s32PeerSocket);
    }

    return s32Ret;
}

/**
* @brief	是否需要连接WiFi
* @param 	是否需要
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCNWMWiFiIsNeed(W_S32 *ps32Need)
{
	W_S32 s32Ret = W_SUCC;
    W_S32 s32PeerSocket = 0;
    W_S32 s32Stop = 0;
    W_ST_MsgNWMIfNeedWifiResp stResp;
    W_ST_MsgIPCNWMCommonCfgReq stReq;

    s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCNetworking_MSG_SERVER_NAME);
    if(s32PeerSocket < 0)
    {
        return W_FAIL;
    }

    memset(&stReq, 0, sizeof(stReq));
	stReq.u8CfgReq = 0;

    s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_NWM_IS_NEED_WIFI_REQ,
        sizeof(W_ST_MsgIPCNWMCommonCfgReq), (W_U8 *)&stReq);
    if (s32Ret != W_SUCC)
    {
        goto EXIT;
    }

    s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_NWM_IS_NEED_WIFI_ACK,
        sizeof(W_ST_MsgNWMIfNeedWifiResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
    if (W_SUCC == s32Ret)
    {
        if (stResp.u8Result != W_MSG_RESP_ACK)
        {
            s32Ret = W_FAIL;
        } else {
        	*ps32Need = stResp.s32IsNeed;
        }
    }

EXIT:
    if(s32PeerSocket > 0)
    {
        close(s32PeerSocket);
    }

    return s32Ret;
}


#ifdef SUNRISE_X1_SUPPORT
W_S32 W_MsgIPCStreamSetX1ModeType(W_U8 modeType)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_X1_MODE_TYPE_REQ, W_MSG_IPC_SS_SET_X1_MODE_TYPE_ACK, modeType);
}

W_S32 W_MsgIPCStreamGetX1ModeType(W_U8 *pModeType)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_X1_MODE_TYPE_REQ, W_MSG_IPC_SS_GET_X1_MODE_TYPE_ACK, pModeType);
}

W_S32 W_MsgIPCStreamSetStoreType(W_U8 storeType)
{
	return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_STORE_TYPE_REQ, W_MSG_IPC_SS_SET_STORE_TYPE_ACK, storeType);
}

W_S32 W_MsgIPCStreamGetStoreType(W_U8 *pStoreType)
{
	return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_STORE_TYPE_REQ, W_MSG_IPC_SS_GET_STORE_TYPE_ACK, pStoreType);
}

W_S32 W_MsgIPCStreamSetLocalCompare(W_U8 compSwitch)
{
    return W_MsgIPCStreamSetCommCfg(W_MSG_IPC_SS_SET_LOCAL_COMPARE_REQ, W_MSG_IPC_SS_SET_LOCAL_COMPARE_ACK, compSwitch);
}

W_S32 W_MsgIPCStreamGetLocalCompare(W_U8 *pCompSwitch)
{
    return W_MsgIPCStreamGetCommCfg(W_MSG_IPC_SS_GET_LOCAL_COMPARE_REQ, W_MSG_IPC_SS_GET_LOCAL_COMPARE_ACK, pCompSwitch);
}

W_S32 W_MsgIPCStreamSetFaceSnapParam(W_ST_FaceSnapParam *pFaceSnapParam)
{
    W_S32 s32Ret = W_SUCC;
    W_S32 s32PeerSocket = 0;
    W_S32 s32Stop = 0;
    W_ST_MsgSetFaceSnapParamReq stReq;
    W_ST_MsgIPCSSCommonACK stAck;

    memset(&stReq, 0, sizeof(stReq));
    s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
    if(s32PeerSocket < 0)
    {
        return W_FAIL;
    }

    stReq.stSnapParam.snapSize = pFaceSnapParam->snapSize;
    stReq.stSnapParam.frontal = pFaceSnapParam->frontal;
    stReq.stSnapParam.begainPostFrame = pFaceSnapParam->begainPostFrame;
    stReq.stSnapParam.firstNumAvail= pFaceSnapParam->firstNumAvail;
    stReq.stSnapParam.resnap = pFaceSnapParam->resnap;
    stReq.stSnapParam.snapScale = pFaceSnapParam->snapScale;
    stReq.stSnapParam.boundW = pFaceSnapParam->boundW;
    stReq.stSnapParam.boundH = pFaceSnapParam->boundH;
    stReq.stSnapParam.snapPoseStep = pFaceSnapParam->snapPoseStep;
    stReq.stSnapParam.trackEliminate = pFaceSnapParam->trackEliminate;
    stReq.stSnapParam.numFrameVanish = pFaceSnapParam->numFrameVanish;
    stReq.stSnapParam.optinumTime = pFaceSnapParam->optinumTime;

    s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_FACE_SNAP_PARAM_REQ,
        sizeof(W_ST_MsgSetFaceSnapParamReq), (W_U8 *)&stReq);
    if (s32Ret != W_SUCC)
    {
        goto EXIT;
    }

    s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_FACE_SNAP_PARAM_ACK,
        sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
    if (W_SUCC == s32Ret)
    {
        if (stAck.u8Result != W_MSG_RESP_ACK)
        {
            s32Ret = W_FAIL;
        }
    }

EXIT:
    if(s32PeerSocket > 0)
    {
        close(s32PeerSocket);
    }

    return s32Ret;
}

W_S32 W_MsgIPCStreamGetFaceSnapParam(W_ST_FaceSnapParam *pFaceSnapParam)
{
    W_S32 s32Ret = W_SUCC;
    W_S32 s32PeerSocket = 0;
    W_S32 s32Stop = 0;
    W_ST_MsgGetFaceSnapParamResp stResp;

    s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
    if(s32PeerSocket < 0)
    {
        return W_FAIL;
    }

    s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_FACE_SNAP_PARAM_REQ, 0, NULL);
    if (s32Ret != W_SUCC)
    {
        goto EXIT;
    }

    s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_FACE_SNAP_PARAM_ACK,
        sizeof(W_ST_MsgGetFaceSnapParamResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
    if (W_SUCC == s32Ret)
    {
        if (stResp.u8Result != W_MSG_RESP_ACK)
        {
            s32Ret = W_FAIL;
        }
        else
        {
            pFaceSnapParam->snapSize = stResp.stSnapParam.snapSize;
            pFaceSnapParam->frontal = stResp.stSnapParam.frontal;
            pFaceSnapParam->begainPostFrame = stResp.stSnapParam.begainPostFrame;
            pFaceSnapParam->firstNumAvail = stResp.stSnapParam.firstNumAvail;
            pFaceSnapParam->resnap = stResp.stSnapParam.resnap;
            pFaceSnapParam->snapScale = stResp.stSnapParam.snapScale;
            pFaceSnapParam->boundW = stResp.stSnapParam.boundW;
            pFaceSnapParam->boundH = stResp.stSnapParam.boundH;
            pFaceSnapParam->snapPoseStep = stResp.stSnapParam.snapPoseStep;
            pFaceSnapParam->trackEliminate = stResp.stSnapParam.trackEliminate;
            pFaceSnapParam->numFrameVanish = stResp.stSnapParam.numFrameVanish;
            pFaceSnapParam->optinumTime = stResp.stSnapParam.optinumTime;
        }
    }

EXIT:
    if(s32PeerSocket > 0)
    {
        close(s32PeerSocket);
    }

    return s32Ret;
}


W_S32 W_MsgIPCStreamExtratFeature(W_S8 *pFaceUrl, W_S8 *pFeaName, W_S32 feaType)
{
    W_S32 s32Ret = W_SUCC;
    W_S32 s32PeerSocket = 0;
    W_S32 s32Stop = 0;
    W_ST_MsgFeatureOpration stReq;
    W_ST_MsgIPCSSCommonACK stAck;

    memset(&stReq, 0, sizeof(stReq));
    s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
    if(s32PeerSocket < 0)
    {
        return W_FAIL;
    }

    memcpy(stReq.faceUrl, pFaceUrl, strlen(pFaceUrl));
    memcpy(stReq.feaName, pFeaName, strlen(pFeaName));
    stReq.feaType = feaType;

    s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_EXTRACT_FEATURE_REQ,
        sizeof(W_ST_MsgFeatureOpration), (W_U8 *)&stReq);
    if (s32Ret != W_SUCC)
    {
        goto EXIT;
    }

    s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_EXTRACT_FEATURE_ACK,
        sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT * 30, &s32Stop);
    if (W_SUCC == s32Ret)
    {
        if (stAck.u8Result != W_MSG_RESP_ACK)
        {
            s32Ret = W_FAIL;
        }
    }

EXIT:
    if(s32PeerSocket > 0)
    {
        close(s32PeerSocket);
    }

    return s32Ret;
}

W_S32 W_MsgIPCStreamFeatureDelete(W_S8 *pFeaName, W_S32 feaType)
{
    W_S32 s32Ret = W_SUCC;
    W_S32 s32PeerSocket = 0;
    W_S32 s32Stop = 0;
    W_ST_MsgFeatureOpration stReq;
    W_ST_MsgIPCSSCommonACK stAck;

    memset(&stReq, 0, sizeof(stReq));
    s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
    if(s32PeerSocket < 0)
    {
        return W_FAIL;
    }

    memcpy(stReq.feaName, pFeaName, strlen(pFeaName));
    stReq.feaType = feaType;

    s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_FEATURE_DELETE_REQ,
        sizeof(W_ST_MsgFeatureOpration), (W_U8 *)&stReq);
    if (s32Ret != W_SUCC)
    {
        goto EXIT;
    }

    s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_FEATURE_DELETE_ACK,
        sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT * 5, &s32Stop);
    if (W_SUCC == s32Ret)
    {
        if (stAck.u8Result != W_MSG_RESP_ACK)
        {
            s32Ret = W_FAIL;
        }
    }

EXIT:
    if(s32PeerSocket > 0)
    {
        close(s32PeerSocket);
    }

    return s32Ret;
}

W_S32 W_MsgIPCStreamFeatureUpdate(W_S8 *pFaceUrl, W_S8 *pFeaName, W_S32 feaType)
{
    W_S32 s32Ret = W_SUCC;
    W_S32 s32PeerSocket = 0;
    W_S32 s32Stop = 0;
    W_ST_MsgFeatureOpration stReq;
    W_ST_MsgIPCSSCommonACK stAck;

    memset(&stReq, 0, sizeof(stReq));
    s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
    if(s32PeerSocket < 0)
    {
        return W_FAIL;
    }

    memcpy(stReq.faceUrl, pFaceUrl, strlen(pFaceUrl));
    memcpy(stReq.feaName, pFeaName, strlen(pFeaName));
    stReq.feaType = feaType;

    s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_FEATURE_UPDATE_REQ,
        sizeof(W_ST_MsgFeatureOpration), (W_U8 *)&stReq);
    if (s32Ret != W_SUCC)
    {
        goto EXIT;
    }

    s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_FEATURE_UPDATE_ACK,
        sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT * 30, &s32Stop);
    if (W_SUCC == s32Ret)
    {
        if (stAck.u8Result != W_MSG_RESP_ACK)
        {
            s32Ret = W_FAIL;
        }
    }

EXIT:
    if(s32PeerSocket > 0)
    {
        close(s32PeerSocket);
    }

    return s32Ret;
}

W_S32 W_MsgIPCStreamFeatureList(W_ST_MsgFeatureOpration *pFeaListReq, W_U8 *pOutFea, W_S32 outLen)
{
    W_S32 s32Ret = W_SUCC;
    W_S32 s32PeerSocket = 0;
    W_S32 s32Stop = 0;

    s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
    if(s32PeerSocket < 0)
    {
        return W_FAIL;
    }

    s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_FEATURE_LIST_REQ,
        sizeof(W_ST_MsgFeatureOpration), (W_U8 *)pFeaListReq);
    if (s32Ret != W_SUCC)
    {
        goto EXIT;
    }

    s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_FEATURE_LIST_ACK,
        outLen, pOutFea, W_MSG_WAIT_TIMEOUT * 30, &s32Stop);
    if (W_SUCC == s32Ret)
    {
        if (NULL == strstr((W_S8 *)pOutFea, "200000"))
        {
            s32Ret = W_FAIL;
        }
    }

EXIT:
    if(s32PeerSocket > 0)
    {
        close(s32PeerSocket);
    }

    return s32Ret;
}

W_S32 W_MsgIPCStreamGetX1Ver(W_S8 *ps8Ver, W_S32 s32Len)
{
    W_S32 s32Ret = W_SUCC;
    W_S32 s32PeerSocket = 0;
    W_S32 s32Stop = 0;
    W_ST_MsgGetX1VerResp stResp = {0};

    s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
    if(s32PeerSocket < 0)
    {
        return W_FAIL;
    }


    s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_X1_FD_VER_REQ, sizeof(W_ST_MsgGetX1VerResp), (W_U8*)&stResp);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_X1_FD_VER_ACK, sizeof(W_ST_MsgGetX1VerResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
	if(W_SUCC == s32Ret){
		if(stResp.u8Result != W_MSG_RESP_ACK){
			s32Ret = W_FAIL;
		} else {
			memset(ps8Ver, 0, s32Len);
			snprintf(ps8Ver, s32Len - 1, "%s", stResp.as8Ver);
		}
	}

EXIT:
    if(s32PeerSocket > 0)
    {
        close(s32PeerSocket);
    }

    return s32Ret;
}

W_S32 W_MsgIPCStreamX1SetFaceSnapParam(W_ST_X1FaceSnapParam *pstCfg)
{
    W_S32 s32Ret = W_SUCC;
    W_S32 s32PeerSocket = 0;
    W_S32 s32Stop = 0;
    W_ST_MsgSetX1FaceSnapParamReq stReq;
    W_ST_MsgIPCSSCommonACK stAck;

    memset(&stReq, 0, sizeof(stReq));
    s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
    if(s32PeerSocket < 0)
    {
        return W_FAIL;
    }

    stReq.stCfg.s32SnapMode = pstCfg->s32SnapMode;
    stReq.stCfg.s32SnapFPS = pstCfg->s32SnapFPS;
    stReq.stCfg.s32DetectSize = pstCfg->s32DetectSize;
    stReq.stCfg.s32Frontal= pstCfg->s32Frontal;
    stReq.stCfg.s32Sensitivity = pstCfg->s32Sensitivity;
    stReq.stCfg.s32LocalCampSwitch = pstCfg->s32LocalCampSwitch;
    stReq.stCfg.s32EncodeProfile = pstCfg->s32EncodeProfile;
    stReq.stCfg.s32ReseverFrames = pstCfg->s32ReseverFrames;
    stReq.stCfg.s32FirstSnap = pstCfg->s32FirstSnap;
    stReq.stCfg.s32Scale = pstCfg->s32Scale;
    stReq.stCfg.s32AreaNum = pstCfg->s32AreaNum;

	int i;
	for (i = 0; i < pstCfg->s32AreaNum; i++) {
		stReq.stCfg.stAreas[i].s32PosX = pstCfg->stAreas[i].s32PosX;
		stReq.stCfg.stAreas[i].s32PosY = pstCfg->stAreas[i].s32PosY;
		stReq.stCfg.stAreas[i].s32Width = pstCfg->stAreas[i].s32Width;
		stReq.stCfg.stAreas[i].s32Height = pstCfg->stAreas[i].s32Height;
	}

    s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_SET_X1_FACE_SNAP_PARAM_REQ,
        sizeof(W_ST_MsgSetX1FaceSnapParamReq), (W_U8 *)&stReq);
    if (s32Ret != W_SUCC)
    {
        goto EXIT;
    }

    s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_SET_X1_FACE_SNAP_PARAM_ACK,
        sizeof(W_ST_MsgIPCSSCommonACK), (W_U8*)&stAck, W_MSG_WAIT_TIMEOUT, &s32Stop);
    if (W_SUCC == s32Ret)
    {
        if (stAck.u8Result != W_MSG_RESP_ACK)
        {
            s32Ret = W_FAIL;
        }
    }

EXIT:
    if(s32PeerSocket > 0)
    {
        close(s32PeerSocket);
    }

    return s32Ret;
}

W_S32 W_MsgIPCStreamX1GetFaceSnapParam(W_ST_X1FaceSnapParam *pstCfg)
{
    W_S32 s32Ret = W_SUCC;
    W_S32 s32PeerSocket = 0;
    W_S32 s32Stop = 0;
    W_ST_MsgGetX1FaceSnapParamResp stResp;

    s32PeerSocket = W_NetCreatLocalTCPSocket2Conn(W_IPCSS_MSG_SERVER_NAME);
    if(s32PeerSocket < 0)
    {
        return W_FAIL;
    }

    s32Ret = W_MsgLocalSocketSend(s32PeerSocket, W_MSG_IPC_SS_GET_X1_FACE_SNAP_PARAM_REQ, 0, NULL);
    if (s32Ret != W_SUCC)
    {
        goto EXIT;
    }

    s32Ret = W_MsgLocalMsgRecv(s32PeerSocket, W_MSG_IPC_SS_GET_X1_FACE_SNAP_PARAM_ACK,
        sizeof(W_ST_MsgGetX1FaceSnapParamResp), (W_U8*)&stResp, W_MSG_WAIT_TIMEOUT, &s32Stop);
    if (W_SUCC == s32Ret)
    {
        if (stResp.u8Result != W_MSG_RESP_ACK)
        {
            s32Ret = W_FAIL;
        }
        else
        {
            pstCfg->s32SnapMode 	= stResp.stCfg.s32SnapMode;
            pstCfg->s32SnapFPS 		= stResp.stCfg.s32SnapFPS;
            pstCfg->s32DetectSize 	= stResp.stCfg.s32DetectSize;
            pstCfg->s32Frontal 		= stResp.stCfg.s32Frontal;
            pstCfg->s32Sensitivity 	= stResp.stCfg.s32Sensitivity;
            pstCfg->s32LocalCampSwitch 	= stResp.stCfg.s32LocalCampSwitch;
            pstCfg->s32EncodeProfile = stResp.stCfg.s32EncodeProfile;
            pstCfg->s32ReseverFrames = stResp.stCfg.s32ReseverFrames;
            pstCfg->s32FirstSnap	 = stResp.stCfg.s32FirstSnap;
            pstCfg->s32Scale 		 = stResp.stCfg.s32Scale;
            pstCfg->s32AreaNum 		 = stResp.stCfg.s32AreaNum;

            int i;
			for (i = 0; i < pstCfg->s32AreaNum; i++) {
				pstCfg->stAreas[i].s32PosX = stResp.stCfg.stAreas[i].s32PosX;
				pstCfg->stAreas[i].s32PosY = stResp.stCfg.stAreas[i].s32PosY;
				pstCfg->stAreas[i].s32Width = stResp.stCfg.stAreas[i].s32Width;
				pstCfg->stAreas[i].s32Height = stResp.stCfg.stAreas[i].s32Height;
			}
        }
    }

EXIT:
    if(s32PeerSocket > 0)
    {
        close(s32PeerSocket);
    }

    return s32Ret;
}
#endif
