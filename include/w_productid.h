/**
* @file			w_productid.h
* @brief		万店掌产品ID头文件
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

#ifndef _W_PRODUCTID_H_
#define _W_PRODUCTID_H_

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

/**
* @brief	产品ID
*/
typedef enum W_PRT_ID_EN{
	W_PRT_ID_NULL = 0x00,
	W_PRT_ID_COMM = 0x01,		///<通用
	W_PRT_ID_IPC  = 0x02,		///<IPC产品
	W_PRT_ID_BUT  = 0x7F,		///最大
}W_EN_PRT_ID;

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* _W_PRODUCTID_H_ */

