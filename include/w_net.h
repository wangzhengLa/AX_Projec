/**
* @file			w_net.h
* @brief		万店掌网络组件库头文件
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

#ifndef _W_NET_H_
#define _W_NET_H_


#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

#include "w_type.h"

W_S32 W_NetCreatTCPServerSocket(W_S32 s32ListenPort, W_S32 s32MaxConn);
W_S32 W_NetSetSocketNonblocking(W_S32 s32Socket);
W_S32 W_NetSetSocketKeepalive(W_S32 s32Socket, W_S32 s32Interval);
W_S32 W_NetSetTCPSocketNoDelay(W_S32 s32Socket);


W_S32 W_NetCreatLocalTCPServerSocket(W_CHAR* paLocalFile, W_S32 s32MaxConn);
W_S32 W_NetCreatLocalTCPSocket2Conn(W_CHAR* paLocalFile);

W_S32 W_NetGetLocalIP(W_CHAR* cInterfaceName, W_S32 s32IPIndex, W_CHAR* cIPAddr, W_S32 s32IPLen);

W_S32 W_NetFullySend(W_S32 s32Socket, W_VOID *pvBuf, W_S32 s32Nbytes, W_S32 s32Mtimeout);


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* _W_NET_H_ */


