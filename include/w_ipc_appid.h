/**
* @file			w_ipc_appid.h
* @brief		万店掌IPC设备APPID定义文件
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
#ifndef _W_IPC_APPID_H_
#define _W_IPC_APPID_H_
#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */


/**
* @brief	APP ID
*/
typedef enum W_IPC_APPID_EN{
	W_IPC_APPID_NULL 			= 0x00,
	W_IPC_APPID_STREAM_SERVER  	= 0x01, 	///<stream server
	W_IPC_APPID_APPWTD  		= 0x02, 	///<app watch dog
	W_IPC_APPID_NETWORKING		= 0x03, 	///<networking
	W_IPC_APPID_PTZ		    	= 0x04,     // <ptz >
	W_IPC_APPID_MAX				= 0xFF, 	///<最大
}W_EN_IPC_APPID;



#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */
	
#endif /* _W_IPC_APPID_H_ */

