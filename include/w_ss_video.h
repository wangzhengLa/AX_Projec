/**
* @file			w_ss_video.h
* @brief		流媒体服务视频接口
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


#ifndef __W_SS_VIDEO_H__
#define __W_SS_VIDEO_H__

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

#include "w_ss.h"
#include "w_frame.h"
#include "w_media.h"
#include "w_ss_main.h"
//#include "ss_rtsp_datatype.h"

#define W_VENC_DEVICE_ID        (0)
#define W_VENC_CHNID_MAIN       (0)
#define W_VENC_CHNID_SUB        (1)
#define W_VENC_CHNID_JPEG       (2)



typedef struct {
    AX_BOOL bEnable;
    AX_RTSP_HANDLE pRtspHandle;
    AX_U32 RunFrmNum;
} SAMPLE_EXTERN_PARAM_T;

extern W_ST_VidEncCfg g_stVideoCfg[2];

extern SAMPLE_EXTERN_PARAM_T gExternParam;
int W_Video_MDCfgToJson(const W_DEV_MD_CFG_S *pstMdCfg, char **pJson);
int W_Video_JsonToMDCfg(const char *pJson, W_DEV_MD_CFG_S *pstMdCfg);
int32_t W_Video_ReadJosnFile(const char *filename, char *strJson, int len);
int32_t W_Video_WriteJsonFile(const char *filename, const char *strJson);
int W_Video_DNCfgToJson(const W_ST_DayNightCfg *pstDNCfg, char **pJson);
int W_Video_JsonToDNCfg(const char *pJson, W_ST_DayNightCfg *pstDNCfg);

W_BOOL W_SS_SysInit();
W_BOOL W_SS_SysExit();

size_t W_SS_Video_Subscribe(W_S32 s32VideoChn);
W_VOID W_SS_Video_Unsubscribe(size_t cid, W_S32 s32VideoChn);
int W_SS_Video_GetVencRes(W_S32 s32Chn, W_S32 *pS32Width, W_S32 *pS32Height);
W_BOOL W_SS_Video_PublishFrame(W_S32 s32VideoChn,
                               const AX_U8 *pBuf,
                               AX_U32 u32Len,
                               AX_U64 u64Pts,
                               AX_BOOL bIFrame);
W_VOID W_SS_Video_FeedHeartbeat(W_S32 s32VideoChn);
W_BOOL W_SS_Video_RequestIDR(W_S32 s32ChnId);
W_BOOL W_SS_Video_IsAlive();
W_BOOL W_SS_Video_Start(W_ST_VidEncCfg *pStMainCfg, W_ST_VidEncCfg *pStSubCfg, W_ST_AlarmCfg* pStAlarmCfg, W_ST_ISPCfg *pStIspCfg);
W_BOOL W_SS_Video_Stop();
W_BOOL W_SS_Video_SetOrien(W_BOOL bMirror, W_BOOL bFlip);
W_S32  W_SS_Video_Snapshot(W_S8 *ps8FileName);
W_BOOL W_SS_Alarm_Refresh(W_ST_AlarmCfg* pStAlarmCfg);
W_S32  W_SS_Video_SetParams(W_ST_VidEncCfg *pStMainCfg, W_ST_VidEncCfg *pStSubCfg);

W_BOOL W_SS_OSD_Refresh(W_ST_OSDCfg *pStOsdCfg);
AX_S32 W_SS_OSD_Start(W_ST_OSDCfg *pStOsdCfg);
AX_S32 W_SS_OSD_Stop();
W_BOOL W_SS_OSD_IsAlive();
W_BOOL W_SS_OSD_IsJpegReady();

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif/* __W_SS_VIDEO_H__ */
