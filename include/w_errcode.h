/**
* @file			w_errcode.h
* @brief		万店掌错位类型定义文件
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
#ifndef _W_ERRCODE_H_
#define _W_ERRCODE_H_
#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

#include "w_type.h"
#include "w_productid.h"
#include "w_modid.h"



/**
* @brief		错误类型定义
* @detail
* 				1|产品ID|MODID|错误等级|错误号
				--|--|--|--|--|
				1|7bits|8bits|3bits|13bits
*/

#define W_DEF_ERROR(productid, modid, level, errno) \
		((W_S32)((0x80000000L)| ((productid&0x7F)<<24) | ((modid&0xFF) << 16 ) | ((level&0x07)<<13) | (errno&0x1FFF) ))


/**
* @brief	错误等级
*/
typedef enum W_ERR_LEVEL_EN{
	W_ERR_LEVEL_INFO		= 0x01,		///<信息
	W_ERR_LEVEL_WARNING  	= 0x02,		///<警告
	W_ERR_LEVEL_ERROR  		= 0x03,		///<错误
	W_ERR_LEVEL_CRIT  		= 0x04,		///<严重
	W_ERR_LEVEL_FATAL  		= 0x05,		///<致命
	W_ERR_LEVEL_MAX  		= 0x07,		///<最大
}W_EN_ERR_LEVEL;


/**
* @brief	通用错误类型定义
*/
#define W_ERR_COMM_ILLEGAL_PARAM			W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 1)		///<非法参数
#define W_ERR_COMM_INIT						W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 2)		///<初始化失败
#define W_ERR_COMM_BUSY						W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 3)		///<资源忙
#define W_ERR_COMM_EXIST					W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 4)		///<资源已经存在
#define W_ERR_COMM_UNEXIST					W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 5)		///<资源不存在
#define W_ERR_COMM_NULL_PTR					W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 6)		///<空指针
#define W_ERR_COMM_NOT_SUPPORT				W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 7)		///<操作不支持
#define W_ERR_COMM_NOT_PERM					W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 8)		///<操作没有权限
#define W_ERR_COMM_NO_MEM					W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 9)		///<没有内存空间可分配
#define W_ERR_COMM_NO_BUF					W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 10)	///<没有BUF空间可分配
#define W_ERR_COMM_BUF_EMPTY				W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 11)	///<BUF空
#define W_ERR_COMM_BUF_FULL					W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 12)	///<BUF满
#define W_ERR_COMM_PEER_CLOSE				W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 13)	///<对端关闭
#define W_ERR_COMM_TIMEOUT					W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 14)	///<超时
#define W_ERR_COMM_RECV						W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 15)	///<接收错误
#define W_ERR_COMM_SEND						W_DEF_ERROR(W_PRT_ID_COMM, W_MOD_ID_COMM, W_ERR_LEVEL_ERROR, 16)	///<发送错误



#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */
	
#endif /* _W_ERRCODE_H_ */

