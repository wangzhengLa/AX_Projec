#include "w_flv.h"
#include "w_flv_core.h"
#include "w_aaclc.h"
#include "w_sys.h"

#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <arpa/inet.h>





#define W_NALU_TYPE_MASK					0x1F		
typedef enum W_NALU_TYPE_EN{
	W_NALU_NO_IDR	= 1,
	W_NALU_IDR		= 5,
	W_NALU_SPS		= 7,
	W_NALU_PPS		= 8,
}W_EN_NALU_TYPE;
	
typedef enum W_FRAME_CONTENT_TYPE_EN{
	W_CONTENT_SPS		= 0,
	W_CONTENT_PPS		= 1,
	W_CONTENT_NO_IDR	= 2,
	W_CONTENT_IDR		= 3,
	W_CONTENT_NORMAL	= 4,
}W_EN_FRAME_CONTENT_TYPE;

#define START_CODE_LEN						4

W_U8 *W_SearchStartCode(W_U8* pu8Start, W_U8* pu8End, W_U32 *u32StartCodeLen)
{
	W_U8* pu8Temp = pu8Start;
	for (pu8Temp = pu8Start; pu8Temp + 3 < pu8End; pu8Temp++){
		if(0x00 == pu8Temp[0] &&  0x00 == pu8Temp[1] && 0x00 == pu8Temp[2] && 0x01 == pu8Temp[3]){
			*u32StartCodeLen = 4;
	 		return pu8Temp;
			
		}
		else if(0x00 == pu8Temp[0] &&  0x00 == pu8Temp[1] && 0x01 == pu8Temp[2]){
			*u32StartCodeLen = 3;
	 		return pu8Temp;
		}
	}
	if( 3 == (pu8End - pu8Temp)){
		if(0x00 == pu8Temp[0] &&  0x00 == pu8Temp[1] && 0x01 == pu8Temp[2]){
			*u32StartCodeLen = 3;
	 		return pu8Temp;
		}
	}
	return NULL;
}

W_S32 W_ParseH264AVCDecodeInfoFromFrame(W_U8 *pu8FrameData, W_U32 u32FrameDataLen, 
														W_ST_H264AVCDecoderInfo* pstAVCDecodeInfo)
{
	W_U32 u32StartCodeLen = 0;
	W_U8 *pu8End = pu8FrameData+u32FrameDataLen;
	W_U8 *pu8Start = pu8FrameData;
	W_U8 *pu8Next = W_SearchStartCode(pu8FrameData, pu8End, &u32StartCodeLen);
	if(NULL == pu8Next){
		goto ERR;
	}
	pu8Start = pu8Next + u32StartCodeLen;
	pu8Next = W_SearchStartCode(pu8Start, pu8End, &u32StartCodeLen);
	if(NULL == pu8Next){
		pu8Next = pu8End;
	}
	do{
		switch(pu8Start[0]&W_NALU_TYPE_MASK){
			case W_NALU_SPS:
				if((pu8Next - pu8Start)>sizeof(pstAVCDecodeInfo->u8SPS)){
					pstAVCDecodeInfo->u32SPSLen = sizeof(pstAVCDecodeInfo->u8SPS);
				}
				else{
					pstAVCDecodeInfo->u32SPSLen = pu8Next - pu8Start;
				}
				memcpy(pstAVCDecodeInfo->u8SPS, pu8Start, pstAVCDecodeInfo->u32SPSLen);
				break;
			case W_NALU_PPS:
				if((pu8Next - pu8Start)>sizeof(pstAVCDecodeInfo->u8PPS)){
					pstAVCDecodeInfo->u32PPSLen = sizeof(pstAVCDecodeInfo->u8PPS);
				}
				else{
					pstAVCDecodeInfo->u32PPSLen = pu8Next - pu8Start;
				}
				memcpy(pstAVCDecodeInfo->u8PPS, pu8Start, pstAVCDecodeInfo->u32PPSLen);
				break;
			default:
				break;
		}
		if(pu8Next == pu8End){
			break;
		}
		pu8Start = (pu8Next + u32StartCodeLen);
		if(pu8Start >= pu8End){
			break;
		}
		pu8Next = W_SearchStartCode(pu8Start, pu8End, &u32StartCodeLen);
		if(NULL == pu8Next){
			pu8Next = pu8End;
		}
	}while(1);
	if(pstAVCDecodeInfo->u32SPSLen > 0 && pstAVCDecodeInfo->u32PPSLen > 0){
		return W_SUCC;
	}
ERR:
	return W_FAIL;
}
W_S32 W_IPCFlvBuildFrameHeader(W_U8 *pu8FrameData, W_U32 u32FrameDataLen, W_BOOL bIFrame, 
															W_U8 *pu8Header, W_U32 *pu8HeaderLen)
{	
	W_U32 u32StartCodeLen = 0;
	W_U8 *pu8End = pu8FrameData+u32FrameDataLen;
	W_U8 *pu8Start = pu8FrameData;
	W_U32 u32FrameValidDataLen = 0;
	W_U32 u32SPSLen = 0;
	W_U32 u32PPSLen = 0;
	W_U32 u32ParseLen = 0;
	W_U32 u32CopyLen = 0;
	
	W_U8 *pu8Next = W_SearchStartCode(pu8FrameData, pu8End, &u32StartCodeLen);
	
	if(W_FALSE == bIFrame){
		if(NULL == pu8Next){
			return 0;
		}
		else{
			u32FrameValidDataLen = htonl(u32FrameDataLen - u32StartCodeLen);
			memcpy(pu8Header, &u32FrameValidDataLen, sizeof(W_U32));
			*pu8HeaderLen = sizeof(W_U32);
			u32ParseLen = (pu8Next-pu8FrameData)+u32StartCodeLen;
			return u32ParseLen;
		}
	}
	else{
		if(NULL == pu8Next){
			goto ERR;
		}
		u32ParseLen = (pu8Next-pu8FrameData)+u32StartCodeLen;
		*pu8HeaderLen = 0;
		pu8Start = pu8Next + u32StartCodeLen;
		pu8Next = W_SearchStartCode(pu8Start, pu8End, &u32StartCodeLen);
		if(NULL == pu8Next){
			pu8Next = pu8End;
		}
		do{
			switch(pu8Start[0]&W_NALU_TYPE_MASK){
				case W_NALU_SPS:
					if((pu8Next - pu8Start)>W_H264_MAX_SPS_LEN){
						u32SPSLen = W_H264_MAX_SPS_LEN;
					}
					else{
						u32SPSLen = (pu8Next - pu8Start);
					}
					u32ParseLen += (pu8Next - pu8Start);
					
					u32CopyLen = htonl(u32SPSLen);
					memcpy(pu8Header+(*pu8HeaderLen), &u32CopyLen, sizeof(u32CopyLen));
					*pu8HeaderLen += sizeof(u32CopyLen);

					u32CopyLen = htonl(pu8Next - pu8Start);
					memcpy(pu8Header+(*pu8HeaderLen), pu8Start, (pu8Next - pu8Start));
					*pu8HeaderLen += (pu8Next - pu8Start);
					break;
				case W_NALU_PPS:
					if((pu8Next - pu8Start)>W_H264_MAX_PPS_LEN){
						u32PPSLen = W_H264_MAX_PPS_LEN;
					}
					else{
						u32PPSLen = (pu8Next - pu8Start);
					}
					u32ParseLen += (pu8Next - pu8Start);
					
					u32CopyLen = htonl(u32PPSLen);
					memcpy(pu8Header+(*pu8HeaderLen), &u32CopyLen, sizeof(u32CopyLen));
					*pu8HeaderLen += sizeof(u32CopyLen);

					u32CopyLen = htonl(pu8Next - pu8Start);
					memcpy(pu8Header+(*pu8HeaderLen), pu8Start, (pu8Next - pu8Start));
					*pu8HeaderLen += (pu8Next - pu8Start);

					break;
				case W_NALU_IDR:
				case W_NALU_NO_IDR:
					u32CopyLen = htonl(pu8Next - pu8Start);
					memcpy(pu8Header+(*pu8HeaderLen), &u32CopyLen, sizeof(u32CopyLen));
					*pu8HeaderLen += sizeof(u32CopyLen);
					goto END;
				default:
					break;
			}
			if(pu8Next == pu8End){
				break;
			}
			pu8Start = (pu8Next + u32StartCodeLen);
			if(pu8Start >= pu8End){
				break;
			}
			u32ParseLen += u32StartCodeLen;
			pu8Next = W_SearchStartCode(pu8Start, pu8End, &u32StartCodeLen);
			if(NULL == pu8Next){
				pu8Next = pu8End;
			}
		}while(1);
	}
END:
	if(u32SPSLen > 0 && u32PPSLen > 0){
		return u32ParseLen;
	}
ERR:
	return W_FAIL;

}
																						

W_S32 W_IPCFlvBuildHeader(W_ST_IPCFlvInfo *pstInfo, W_U8 *pu8Header)
{

	FLV_HEADER stFlvHeader;
	FLV_METADATA stMetaData;
	FLV_VIDEO_TAG stVideoTag;
	W_U8 *pu8AvcCfg = NULL;
	
	W_U32 u32PreTagSize = 0;
	
	W_S32 s32Ret = 0;
	W_S32 s32Len = 0;
	W_S32 s32AVCCfgLen = 0;

	AACAudioSpecificConfig stAACHeader;
	FLV_AUDIO_TAG stAACHeaderTag;
	W_S32 s32AACConfigLen = 0;

	if(NULL == pstInfo || NULL == pu8Header){
		goto ERR;
	}

	//Header
	memset(&stFlvHeader, 0, sizeof(FLV_HEADER));
	s32Ret = flv_build_header(pstInfo->bHasVideo, pstInfo->bHasAudio, (W_U8*)&stFlvHeader);
	if(s32Ret < 0){
		goto ERR;
	}
	memcpy(pu8Header+s32Len, &stFlvHeader, sizeof(FLV_HEADER));
	s32Len += s32Ret;
	
	//Previous tas size 0
	u32PreTagSize = 0;
	flv_build_previous_tag_size(&u32PreTagSize);
	memcpy(pu8Header+s32Len, &u32PreTagSize, sizeof(u32PreTagSize));
	s32Len += sizeof(u32PreTagSize);
	
	//Meta tag
	memset(&stMetaData, 0, sizeof(FLV_METADATA));
	stMetaData.duration = pstInfo->dDuration;
	stMetaData.width = pstInfo->dWidth;
	stMetaData.height = pstInfo->dHeight;
	stMetaData.framerate = pstInfo->dFramerate;
	stMetaData.videodatarate = pstInfo->dVideodatarate;
	
	stMetaData.videocodecid = FLV_VIDEO_CODEC_ID_AVC;
	if(pstInfo->bHasAudio){
		stMetaData.audiocodecid = pstInfo->enAudiocodec;
		stMetaData.stereo = 0x00;
		stMetaData.audiosamplerate = pstInfo->u32AudioSamplerate;
		stMetaData.audiosamplesize = pstInfo->u32AudioSamplesize;
	}
	s32Ret = flv_build_meta_tag(stMetaData, pstInfo->bHasAudio, pu8Header+s32Len);
	if(s32Ret < 0){
		goto ERR;
	}
	s32Len += s32Ret;
	
	//Previous tas size 1
	u32PreTagSize = s32Ret;
	flv_build_previous_tag_size(&u32PreTagSize);
	memcpy(pu8Header+s32Len, &u32PreTagSize, sizeof(u32PreTagSize));
	s32Len += sizeof(u32PreTagSize);
	
	//First video tag:avc decoder cfg
	pu8AvcCfg = (W_U8*)W_Malloc(sizeof(AVCDecoderConfigurationRecord) + W_H264_MAX_SPS_LEN + W_H264_MAX_PPS_LEN);
	s32AVCCfgLen = flv_build_avc_decoder_cfg(pstInfo->u8SPS, pstInfo->u32SPSLen, pstInfo->u8PPS, pstInfo->u32PPSLen, pu8AvcCfg);
	if(s32AVCCfgLen < 0){
		goto ERR;

	}
	u32PreTagSize = s32AVCCfgLen;
	memset(&stVideoTag, 0, sizeof(FLV_VIDEO_TAG));
	s32Ret = flv_build_video_tag(FLV_VIDEO_AVC_PACKET_TYPE_SEQ_HEADER, (W_U32)s32AVCCfgLen, 0, 0, 0, (W_U8*)&stVideoTag);
	if(s32Ret < 0){
		goto ERR;
	}
	u32PreTagSize += s32Ret;
	memcpy(pu8Header+s32Len, &stVideoTag, s32Ret);
	s32Len += s32Ret;

	memcpy(pu8Header+s32Len, pu8AvcCfg, s32AVCCfgLen);
	s32Len += s32AVCCfgLen;
	free(pu8AvcCfg);
	
	//Previous tas size 2
	flv_build_previous_tag_size(&u32PreTagSize);
	memcpy(pu8Header+s32Len, &u32PreTagSize, sizeof(u32PreTagSize));
	s32Len += sizeof(u32PreTagSize);


	if(pstInfo->bHasAudio && W_IPC_FLV_AUDIO_CODEC_AAC == pstInfo->enAudiocodec){
		memset(&stAACHeader, 0, sizeof(stAACHeader));
		if(8000 == pstInfo->u32AudioSamplerate){
			s32AACConfigLen = build_acc_specific_config(&stAACHeader, AAC_OBJECT_TYPE_ID_AAC_LC, AAC_SAMPLING_FREQUENCY_INDEX_8000, 1);
		}
		else{
			s32AACConfigLen = build_acc_specific_config(&stAACHeader, AAC_OBJECT_TYPE_ID_AAC_LC, AAC_SAMPLING_FREQUENCY_INDEX_16000, 1);
		} 

		
		u32PreTagSize = s32AACConfigLen;
		// genereate Audio tag header
		memset(&stAACHeaderTag, 0, sizeof(stAACHeaderTag));
		s32Ret = flv_build_audio_tag(s32AACConfigLen, 0, 0, pstInfo->enAudiocodec, pstInfo->u32AudioSamplerate, (W_U8*)&stAACHeaderTag);
		
		u32PreTagSize +=s32Ret;
		memcpy(pu8Header+s32Len, &stAACHeaderTag, s32Ret);
		s32Len += s32Ret;
		
		memcpy(pu8Header+s32Len, &stAACHeader, s32AACConfigLen);
		s32Len += s32AACConfigLen;
		

		//Previous tas size
		flv_build_previous_tag_size(&u32PreTagSize);
		memcpy(pu8Header+s32Len, &u32PreTagSize, sizeof(u32PreTagSize));
		s32Len += sizeof(u32PreTagSize);
	}
	return s32Len;
ERR:
	return -1;
}
int W_IPCFlvBuildFrame(W_ST_Frame *pstFrame, W_U32 u32StartFrameTimestamp, W_BOOL bNoNALUlength, W_BOOL bIsAudio, 
						W_EN_IPC_FLV_AUDIO_CODEC enAudioCodec, W_U32 u32AudioSoundRate, W_U8* pu8Out)
{
	FLV_VIDEO_TAG stVideoTag;
	FLV_AUDIO_TAG stAudioTag;
	W_S32 s32Len = 0;
	W_S32 s32Ret = 0;
	W_U32 stPreTagSize = 0;
	
	if(NULL == pstFrame || NULL == pu8Out){
		goto ERR;
	}
	if(bIsAudio){
		memset(&stAudioTag, 0, sizeof(FLV_AUDIO_TAG));
		s32Ret = flv_build_audio_tag(pstFrame->u32DataLen,(pstFrame->u32Timestamp - u32StartFrameTimestamp), 1, 
									enAudioCodec, u32AudioSoundRate, (W_U8*)&stAudioTag);
		memcpy(pu8Out, &stAudioTag, s32Ret);
	}
	else{
		memset(&stVideoTag, 0, sizeof(FLV_VIDEO_TAG));
		s32Ret = flv_build_video_tag(FLV_VIDEO_AVC_PACKET_TYPE_NALU,pstFrame->u32DataLen,(pstFrame->u32Timestamp - u32StartFrameTimestamp),
											pstFrame->bIFrame, bNoNALUlength, (W_U8*)&stVideoTag);
		memcpy(pu8Out, &stVideoTag, s32Ret);

	}
	if(s32Ret < 0){
		goto ERR;
	}

	s32Len = s32Ret;
	stPreTagSize = s32Ret;


	memcpy(pu8Out+s32Len, pstFrame->pu8Data, pstFrame->u32DataLen);
	
	s32Len += pstFrame->u32DataLen;
	stPreTagSize += pstFrame->u32DataLen;
	
	flv_build_previous_tag_size(&stPreTagSize);
	memcpy(pu8Out+s32Len, &stPreTagSize, sizeof(stPreTagSize));
	s32Len += sizeof(stPreTagSize);
	
	return s32Len;

ERR:
	return -1;
}

