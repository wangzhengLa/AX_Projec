/**
* @file			w_frame.h
* @brief		万店掌码流帧定义头文件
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
				V1.0|HuangGang|2018/04/26|初始发布
*/
#ifndef _W_FRAME_H_
#define _W_FRAME_H_
#include "w_type.h"

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

#define W_FRAME_DATA_SIZE			0x100000			//1MB
typedef struct W_Frame_ST{
	W_S32 s32EncType;			///<编码类型
	W_U32 u32SN;				///<帧编码序列号
	
	W_U32 u32Timestamp;			///<时间戳

	W_U16 u16Width;				///<视频宽度
	W_U16 u16Height;			///<视频高度
	W_U16 u16Bitrate;			///<视频码率
	W_U16 u16FPS;				///<视频帧率
	W_BOOL bIFrame;				///<I帧标志
	
	W_U32 u32SampleRate;		///<音频采样率
	W_U16 u16SampleSize;		///<音频采样深度
	W_U16 u16Channel;			///<音频采样通道

	W_U32 u32H264SPSLen;		///<H264 SPS长度
	W_U32 u32H264PPSLen;		///<H264 PPS长度
	
	W_U32 u32DataLen;			///<帧数据长度
	W_U8 *pu8Data;				///<帧数据
} __attribute__((packed)) W_ST_Frame;


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _W_FRAME_H_ */


