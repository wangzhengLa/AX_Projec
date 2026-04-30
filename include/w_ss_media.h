#ifndef __W_SS_MEDIA_H__
#define __W_SS_MEDIA_H__

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

#include "w_ss.h"
#include "AXRtspWrapper.h"

typedef struct W_SS_RtspInfo_t
{
    W_S32 Chn;
    W_S32 streamIndex;
    size_t audioCid;
    pthread_t audioTid;
    AX_BOOL bAudioThreadExit;
    AX_BOOL bAudioStarted;
    
    W_S32 audioBeatCntNow;
    W_S32 audioBeatCntPre;
    W_S32 videoBeatCntNow;
    W_S32 videoBeatCntPre;

    W_S32 videoChn;
    size_t videoCid;
    pthread_t videoTid;
    AX_BOOL bVideoThreadExit;
    AX_BOOL bVideoStarted;
}W_SS_RtspInfo_t;

#define W_SS_RTSP_INDEX_MAX         (32)
#define W_SS_RTSP_INDEX_VIDEO_MAIN  (0)
#define W_SS_RTSP_INDEX_VIDEO_SUB   (1)
#define W_SS_RTSP_INDEX_AUDIO_MAIN  (2)
#define W_SS_RTSP_INDEX_AUDIO_SUB   (3)
typedef struct W_SS_RtspSrvInfo_st
{
    char            acUserName[32];
    char            acPassword[64];
    AX_RTSP_HANDLE  pRtspHandle;
    W_SS_RtspInfo_t rtspInfo[W_SS_RTSP_INDEX_MAX];
    AX_U32 RunFrmNum;
}W_SS_RtspSrvInfo_t;
extern W_SS_RtspSrvInfo_t   g_rtspHandler;

W_BOOL W_SS_Media_Start(W_ST_VidEncCfg *pStMainCfg, W_ST_VidEncCfg *pStSubCfg, W_ST_AudEncCfg *pStACfg);
W_BOOL W_SS_Media_Stop();
W_BOOL W_SS_Media_IsAlive();
W_BOOL W_SS_Media_GetUserPasswd(char *user, size_t userSize, char *passwd, size_t passwdSize);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif/* __W_SS_MEDIA_H__ */

