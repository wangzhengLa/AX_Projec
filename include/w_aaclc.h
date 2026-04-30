/**
* @file			w_aaclc.h
* @brief		万店掌AACLC头文件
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


#ifndef _W_AACLC_H_
#define _W_AACLC_H_
#include "w_type.h"

typedef enum e_aac_sample_freq_idx
{
	AAC_SAMPLING_FREQUENCY_INDEX_96000 = 0,
	AAC_SAMPLING_FREQUENCY_INDEX_88200,
	AAC_SAMPLING_FREQUENCY_INDEX_64000,
	AAC_SAMPLING_FREQUENCY_INDEX_48000,
	AAC_SAMPLING_FREQUENCY_INDEX_44100,
	AAC_SAMPLING_FREQUENCY_INDEX_32000,
	AAC_SAMPLING_FREQUENCY_INDEX_24000,
	AAC_SAMPLING_FREQUENCY_INDEX_22050,
	AAC_SAMPLING_FREQUENCY_INDEX_16000,
	AAC_SAMPLING_FREQUENCY_INDEX_12000,
	AAC_SAMPLING_FREQUENCY_INDEX_11025,
	AAC_SAMPLING_FREQUENCY_INDEX_8000,
	AAC_SAMPLING_FREQUENCY_INDEX_7350,
	AAC_SAMPLING_FREQUENCY_INDEX_RESERVED,
}AAC_SAMPLE_FREQ_IDX;

typedef enum e_aac_obj_type
{
	AAC_OBJECT_TYPE_ID_NULL = 0,
	AAC_OBJECT_TYPE_ID_AAC_MAIN,
	AAC_OBJECT_TYPE_ID_AAC_LC,
	AAC_OBJECT_TYPE_ID_AAC_SSR,
	AAC_OBJECT_TYPE_ID_AAC_LTP,
	AAC_OBJECT_TYPE_ID_RESERVED
}AAC_OBJ_TYPE;

typedef struct s_aac_audio_specific_config{
#ifdef LY_LITTLE_ENDIAN
	W_U16 extensionFlag:1;
	W_U16 dependsOnCoreCoder:1;
	W_U16 frameLengthFlag:1;
	W_U16 channels:4;
	W_U16 samplerate_index:4;
	W_U16 object_type:5;
#else
	W_U16 object_type:5;
	W_U16 samplerate_index:4;
	W_U16 channels:4;
	W_U16 frameLengthFlag:1;
	W_U16 dependsOnCoreCoder:1;
	W_U16 extensionFlag:1;
#endif
}__attribute__((packed)) AACAudioSpecificConfig;

typedef enum e_aac_profile{
	AAC_PROFILE_MAIN=0,
	AAC_PROFILE_LC=1,
	AAC_PROFILE_SSR=2,
	AAC_PROFILE_REV=3,
}AAC_PROFILE;

typedef enum e_aac_channel{
	AAC_CHN_DASC=0,
	AAC_CHN_1_FC,
	AAC_CHN_2_FL_FR,
	AAC_CHN_3_FC_FL_FR,
	AAC_CHN_4_FC_FL_FR_BC,
	AAC_CHN_5_FC_FL_FR_BL_BR,
	AAC_CHN_6_FC_FL_FR_BL_BR_LC,
	AAC_CHN_7_FC_FL_FR_SL_SR_BL_BR_LC,
	AAC_CHN_8_REV,
	AAC_CHN_9_REV,
	AAC_CHN_10_REV,
	AAC_CHN_11_REV,
	AAC_CHN_12_REV,
	AAC_CHN_13_REV,
	AAC_CHN_14_REV,
	AAC_CHN_15_REV,
}AAC_CHANNEL_INDEX;

#define ADTS_HEADER_SIZE					7
typedef struct s_adts_hdr{
	W_U8  data[ADTS_HEADER_SIZE];
}__attribute__((packed)) ADTS_HDR;


int build_acc_specific_config(AACAudioSpecificConfig *cfg, unsigned int object_type, unsigned int samplerate_index, unsigned int channels);
int build_aac_adts_hdr(ADTS_HDR *hdr, unsigned int frame_length, unsigned int profile, unsigned int rate_idx, unsigned int channels);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* _W_AACLC_H_ */

