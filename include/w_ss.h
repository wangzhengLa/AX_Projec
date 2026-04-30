#ifndef __W_SS_H__
#define __W_SS_H__

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

#include "w_type.h"
#include "w_conf.h"
#include "w_msg.h"
#include "w_ss_cfg.h"

// #include "mi_vpe_datatype.h"
// #include "mi_common_datatype.h"
// #include "mi_sys_datatype.h"
// #include "st_common.h"

#define SS_CFG_INI "/opt/ss.ini"
#define FACE_CFG_INI "/opt/face.ini"
#define ALARM_MD_CFG_JSON "/opt/alarm_md.json"
#define DAYNIGHT_CFG_JSON "/opt/daynight.json"

#define W_FR_STRLEN_SHORT       (64)        ///< 短字符串长度
#define W_FR_STRLEN_MIDDLE      (512)       ///< 中字符串长度
#define W_FR_STRLEN_LONG        (2048)      ///< 长字符串长度

#define MI_FAIL     1

#define W_VIDEO_CHN_ID_MAIN     (0)
#define W_VIDEO_CHN_ID_SUB      (1)
#define W_VIDEO_CHN_ID_MAX      (W_VIDEO_CHN_ID_SUB)

#define W_SS_MAX_FRAME_SIZE (0xC8000)   ///<800KB

typedef enum wAUDIO_SAMPLE_RATE_E
{
    W_IPCSS_AU_SAMPERATE_8000 = 0,      /* 8K samplerate*/
    W_IPCSS_AU_SAMPERATE_16000,         /* 16K samplerate*/
    W_IPCSS_AU_SAMPERATE_32000,         /* 32K samplerate */
    W_IPCSS_AU_SAMPERATE_48000,         /* 48K samplerate*/
    W_IPCSS_AU_SAMPERATE_BUTT,
} W_AUDIO_SAMPLE_RATE_E;

/**
* @brief    编码类型，从RTSP/RTP协议里面拷贝而来
*/
typedef enum W_EncodeType_EN{
    W_PT_PCMU          = 0,
    W_PT_1016          = 1,
    W_PT_G721          = 2,
    W_PT_GSM           = 3,
    W_PT_G723          = 4,
    W_PT_DVI4_8K       = 5,
    W_PT_DVI4_16K      = 6,
    W_PT_LPC           = 7,
    W_PT_PCMA          = 8,
    W_PT_G722          = 9,
    W_PT_S16BE_STEREO  = 10,
    W_PT_S16BE_MONO    = 11,
    W_PT_QCELP         = 12,
    W_PT_CN            = 13,
    W_PT_MPEGAUDIO     = 14,
    W_PT_G728          = 15,
    W_PT_DVI4_3        = 16,
    W_PT_DVI4_4        = 17,
    W_PT_G729          = 18,
    W_PT_G711A         = 19,
    W_PT_G711U         = 20,
    W_PT_G726          = 21,
    W_PT_G729A         = 22,
    W_PT_LPCM          = 23,
    W_PT_CelB          = 25,
    W_PT_JPEG          = 26,
    W_PT_CUSM          = 27,
    W_PT_NV            = 28,
    W_PT_PICW          = 29,
    W_PT_CPV           = 30,
    W_PT_H261          = 31,
    W_PT_MPEGVIDEO     = 32,
    W_PT_MPEG2TS       = 33,
    W_PT_H263          = 34,
    W_PT_SPEG          = 35,
    W_PT_MPEG2VIDEO    = 36,
    W_PT_AAC           = 37,
    W_PT_WMA9STD       = 38,
    W_PT_HEAAC         = 39,
    W_PT_PCM_VOICE     = 40,
    W_PT_PCM_AUDIO     = 41,
    W_PT_AACLC     = 42,
    W_PT_MP3           = 43,
    W_PT_ADPCMA        = 49,
    W_PT_AEC           = 50,
    W_PT_X_LD          = 95,
    W_PT_H264          = 96,
    W_PT_D_GSM_HR      = 200,
    W_PT_D_GSM_EFR     = 201,
    W_PT_D_L8          = 202,
    W_PT_D_RED         = 203,
    W_PT_D_VDVI        = 204,
    W_PT_D_BT656       = 220,
    W_PT_D_H263_1998   = 221,
    W_PT_D_MP1S        = 222,
    W_PT_D_MP2P        = 223,
    W_PT_D_BMPEG       = 224,
    W_PT_MP4VIDEO      = 230,
    W_PT_MP4AUDIO      = 237,
    W_PT_VC1           = 238,
    W_PT_JVC_ASF       = 255,
    W_PT_D_AVI         = 256,
    W_PT_DIVX3         = 257,
    W_PT_AVS           = 258,
    W_PT_REAL8         = 259,
    W_PT_REAL9         = 260,
    W_PT_VP6           = 261,
    W_PT_VP6F          = 262,
    W_PT_VP6A          = 263,
    W_PT_SORENSON      = 264,
    W_PT_H265          = 265,
    W_PT_VP8           = 266,
    W_PT_MVC           = 267,
    W_PT_PNG           = 268,

    /* add by qc 20251212 */
    W_PT_H265_PLUS     = 999,
    /* add by hisilicon */
    W_PT_AMR           = 1001,
    W_PT_MJPEG         = 1002,
    W_PT_AMRWB         = 1003,
    W_PT_PRORES        = 1006,
    W_PT_OPUS          = 1007,
} W_EN_EncodeType;

//新加的 当前配置的画面旋转角度
typedef enum
{
    ROTATE_0,      // 0度  不旋转
    ROTATE_90,     // 90度 顺时针
    ROTATE_180,    // 180度 倒立
    ROTATE_270,    // 270度 左转
} MI_SYS_Rotate_e;
//新加的 当前设置的图像降噪强度
typedef enum
{
    VPE_3DNR_OFF,      // 关闭降噪
    VPE_3DNR_LOW,      // 低等级
    VPE_3DNR_MID,      // 中等等级
    VPE_3DNR_HIGH,     // 高等级
} MI_VPE_3DNR_Level_e;

typedef struct
{
    int  s32UseOnvif;     //0:not use, else use
    int  s32UseVdf;         // 0: not use, else use
    int  s32UseAudio;        // 0: not use, else use
    int  s32LoadIQ;        // 0: not load, else load IQ file
    int  s32HDRtype;
    //ST_Sensor_Type_T enSensorType;
    MI_SYS_Rotate_e enRotation;
    MI_VPE_3DNR_Level_e en3dNrLevel;
} ST_Config_S;

typedef void* W_HandlerFLVServer;
typedef void* W_HandlerRTSPServer;
typedef void* W_HandlerISPTask;
typedef void* W_HandlerAudioTask;
typedef void* W_HandlerVideoTask;
typedef void* W_HandlerVideoFrameTask;
typedef void* W_HandlerFacePushTask;
typedef int   W_ST_IPCSSConf;

/**
* @brief	stream server全局结构体
*/
typedef struct W_FRHandler_ST {
	W_BOOL bTerm;																///<是否正常退出
	W_ST_FRCfg stFRConf;													    ///<配置文件
	W_ST_HWCapability stHWCap;													///<硬件能力集
	W_HandlerMsgLocalSocketServer stMsgServer;
	W_HandlerFLVServer phFLVServer;
	W_HandlerRTSPServer phRTSPServer;
    W_HandlerISPTask phISPTask;
    W_HandlerAudioTask phAudioTask;
    W_HandlerVideoTask phVideoTask;
    W_HandlerVideoFrameTask phVidFrameTask;
    W_HandlerFacePushTask phFPTask;
    W_ST_IPCSSConf stIPCSSConf;
} W_ST_FRHandler;

extern W_ST_HWCapability g_stHWCap;

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif/* __W_SS_H__ */
