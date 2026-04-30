/**
* @file			w_media.h
* @brief		万店掌媒体类型定义文件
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
				V1.0|HuangGang|2018/06/12|初始发布
*/

#ifndef _W_MEDIA_H_
#define _W_MEDIA_H_

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

#include "w_type.h"

#define W_H264_MAX_SPS_LEN				128
#define W_H264_MAX_PPS_LEN				64

typedef struct W_H264AVCDecoderInfo_ST{
		W_U8 u8SPS[W_H264_MAX_SPS_LEN];
		W_U32 u32SPSLen;
		W_U8 u8PPS[W_H264_MAX_PPS_LEN];
		W_U32 u32PPSLen;
}W_ST_H264AVCDecoderInfo;
	

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* _W_TYPE_H_ */


