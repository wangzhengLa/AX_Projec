/**
* @file			w_ss_audio.h
* @brief		流媒体服务音频接口
* @details 	    详细描述
* @author		Huangzuhong
* @date			2020/09/28
* @version		V1.0
* @par			Copyright (c):
				2014-2020 Suzhou Wandianzhang Network Technology Co., Ltd.
				All rights reserved
* @par 			History:        
*   			版本|作者|日期|描述
				--|--|--|--|
				V1.0|Huangzuhong|2020/09/28|初始发布
*/


#ifndef __W_SS_AUDIO_H__
#define __W_SS_AUDIO_H__

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

#include "w_ss.h"

//#include "ss_rtsp_datatype.h"

#define W_SS_AENC_DEV_ID        (0)
#define W_SS_AENC_CHN_GRP_ID    (0)
#define W_SS_ENABLE_AUDIO       (1)

#define W_SS_AUDIO_ANR_SAMPLE_SIZE  (128)

W_S32 W_SS_Audio_Start(W_S32 encType, W_S32 sampleRate, W_S32 encVolume);
W_S32 W_SS_Audio_Stop(void);
W_BOOL W_SS_Audio_IsAlive();

size_t W_SS_Audio_Subscribe(W_S32 s32Chn);
W_VOID W_SS_Audio_Unsubscribe(size_t cid, W_S32 s32Chn);


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif/* __W_SS_AUDIO_H__ */
