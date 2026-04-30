/**
* @file			w_flv.h
* @brief		flv库头文件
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


#ifndef _W_FLV_H_
#define _W_FLV_H_

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */


#include "w_frame.h"
#include "w_media.h"


typedef enum W_IPC_FLV_AUDIO_CODEC_EN{
	W_IPC_FLV_AUDIO_CODEC_ADPCM	=1,
	W_IPC_FLV_AUDIO_CODEC_AAC	=10,
}W_EN_IPC_FLV_AUDIO_CODEC;


typedef struct W_IPCFlvInfo_ST{
	W_BOOL 			bHasVideo;
	W_BOOL 			bHasAudio;
	W_DOUBLE		dDuration;
	W_DOUBLE		dWidth;
	W_DOUBLE		dHeight;
	W_DOUBLE		dFramerate;
	W_DOUBLE		dVideodatarate;
	W_U8		 	u8SPS[W_H264_MAX_SPS_LEN];
	W_U8 			u8PPS[W_H264_MAX_PPS_LEN];
	W_U32			u32SPSLen;
	W_U32 			u32PPSLen;
	W_U32			u32AudioSamplerate;
	W_U32			u32AudioSamplesize;
	W_EN_IPC_FLV_AUDIO_CODEC 	enAudiocodec;
}W_ST_IPCFlvInfo;




int W_IPCFlvBuildHeader(W_ST_IPCFlvInfo *pstInfo, W_U8 *pu8Header);
int W_IPCFlvBuildFrame(W_ST_Frame *pstFrame, W_U32 u32StartFrameTimestamp, W_BOOL bNoNALUlength, W_BOOL bIsAudio, 
						W_EN_IPC_FLV_AUDIO_CODEC enAudioCodec, W_U32 u32AudioSoundRate, W_U8* pu8Out);


W_S32 W_ParseH264AVCDecodeInfoFromFrame(W_U8 *pu8FrameData, W_U32 u32FrameDataLen, 
															W_ST_H264AVCDecoderInfo* pstAVCDecodeInfo);

W_S32 W_IPCFlvBuildFrameHeader(W_U8 *pu8FrameData, W_U32 u32FrameDataLen, W_BOOL bIFrame, 
																W_U8 *pu8Header, W_U32 *pu8HeaderLen);


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* _W_IPC_SS_FLV_ */

