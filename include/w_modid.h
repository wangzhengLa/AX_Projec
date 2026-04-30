/**
* @file			w_modid.h
* @brief		万店掌模块ID定义文件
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
#ifndef _W_MODID_H_
#define _W_MODID_H_
#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */


/**
* @brief	模块ID
*/
typedef enum W_MODID_EN{
	W_MOD_ID_NULL			= 0x00,
	W_MOD_ID_COMM			= 0x01,		///<通用
	W_MOD_ID_RQ				= 0x02, 	///<环形队列
	W_MOD_ID_HTTP			= 0x03, 	///<HTTP
	W_MOD_ID_MSG			= 0x03, 	///<HTTP
	W_MOD_ID_MAX			= 0xFF, 	///<最大
}W_EN_MODID;


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */
	
#endif /* _W_MODID_H_ */

