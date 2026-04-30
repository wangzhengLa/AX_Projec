/**
* @file			w_type.h
* @brief		万店掌类型定义文件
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

#ifndef _W_TYPE_H_
#define _W_TYPE_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

typedef unsigned char           W_U8;
typedef unsigned short          W_U16;
typedef unsigned int            W_U32;
typedef unsigned long long  	W_U64;

//typedef signed char             W_S8;
typedef char	                W_S8;
typedef short                   W_S16;
typedef int                     W_S32;
typedef long long           	W_S64;

//typedef void                    W_VOID;
#define W_VOID void
typedef char             		W_CHAR;
typedef float               	W_FLOAT;
typedef double                  W_DOUBLE;

typedef long					W_LONG;



/**
* @brief	布尔类型
*/
typedef enum W_BOOL_EN{
	W_FALSE = 0,
	W_TRUE  = 1,
} W_BOOL;

/**
* @brief	成功, 失败定义
*/
#define W_SUCC  				0
#define W_FAIL  				(-1)

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _W_TYPE_H_ */






