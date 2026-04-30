/**
* @file			w_msg_type.h
* @brief		万店掌消息类型定义头文件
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

#ifndef _W_MSG_TYPE_H_
#define _W_MSG_TYPE_H_

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */


#include "w_type.h"
#include "w_thread.h"
#include "w_productid.h"


/**
* @brief	消息类型
*/
typedef enum W_MSG_TYPE_EN{
	W_MSG_TYPE_SYS  = 0x01,		///<系统消息,退出，重启，恢复出厂	
	W_MSG_TYPE_APP  = 0x02,		///<业务消息
	W_MSG_TYPE_MAX  = 0x07,		///最大
}W_EN_MSG_TYPE;

/**
* @brief		消息类型定义
* @detail
* 				0|产品ID|APPID|消息类型|消息ID
				--|--|--|--|--|
				0|7bits|8bits|3bits|13bits
*/
#define W_MSG_NULL				0
#define W_DEF_MSG(productid, appid, type, msgid) \
		((W_U32)( ((productid&0x7F)<<24) | ((appid&0xFF) << 16 ) | ((type&0x07)<<13) | (msgid&0x1FFF) ))


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* _W_MSG_TYPE_H_ */

