/**
* @file			w_msg.c
* @brief		万店掌消息通讯库头文件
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


#ifndef _W_MSG_H_
#define _W_MSG_H_

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

#include "w_type.h"


typedef struct W_MsgHdr_ST{
	W_U32 u32Type;
	W_U32 u32Length;
}W_ST_MsgHdr;

typedef struct W_Msg_ST{
	W_ST_MsgHdr stHdr;
	W_U8* pu8Data;
}W_ST_Msg;


typedef void* W_HandlerMsgLocalSocketServer;

typedef W_S32 (*W_MsgLocalSocketServerMsgProcFunc)(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen, 
										W_U8* pu8MsgData, W_VOID *pvUserParam);

W_HandlerMsgLocalSocketServer W_MsgLocalSocketServerSetup(W_CHAR* pcServerName, W_U32 u32MaxConn, 
												W_MsgLocalSocketServerMsgProcFunc pfMsgProcFunc, W_VOID *pvUserParam);
W_S32 W_MsgLocalSocketServerTeardown(W_HandlerMsgLocalSocketServer phServer);

W_S32 W_MsgLocalSocketSend(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen, W_U8* pu8MsgData);

W_S32 W_MsgLocalMsgRecv(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen, W_U8* pu8MsgData, W_S32 s32Timeout, W_S32 *s32Stop);


#ifdef __cplusplus
#if __cplusplus
	}
#endif
#endif /* __cplusplus */
	
#endif /* _W_MSG_H_ */

