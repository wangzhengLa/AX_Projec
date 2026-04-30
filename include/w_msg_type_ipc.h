/**
* @file			w_msg_type_ipc.h
* @brief		万店掌IPC消息类型定义头文件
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

#ifndef _W_MSG_TYPE_IPC_H_
#define _W_MSG_TYPE_IPC_H_

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */


#include "w_msg_type.h"
#include "w_ipc_appid.h"


typedef enum W_MSG_RESP_EN{
	W_MSG_RESP_ACK = 0,
	W_MSG_RESP_NAK  = 1,
} W_EN_MSG_RESP;

#define W_IPCSS_ISP_SERVER_NAME                     "/tmp/ispctrl.sock"
#define W_IPCSS_MSG_SERVER_NAME						"/tmp/stream_server.sock"
#define W_APPWTD_MSG_SERVER_NAME					"/tmp/appwtd.sock"
#define W_IPCNetworking_MSG_SERVER_NAME				"/tmp/networking.sock"
#define W_PTZ_MSG_SERVER_NAME						"/tmp/ptz.sock"
#define W_MSGIPC_MAX_STR_LEN						1024


typedef struct W_MsgIPCSSCommonACK_ST{
	W_U8 u8Result;
} __attribute__((packed)) W_ST_MsgIPCSSCommonACK;


typedef struct W_MsgIPCSSCommonCfgReq_ST{
	W_U8 u8CfgReq;
} __attribute__((packed)) W_ST_MsgIPCSSCommonCfgReq;

typedef struct W_MsgIPCSSCommonCfgACK_ST{
	W_U8 u8Result;
	W_U8 u8CfgResp;
} __attribute__((packed)) W_ST_MsgIPCSSCommonCfgACK;

typedef struct W_MsgIPCSSCommonIntCfgReq_ST{
	W_S32 s32CfgReq;
} __attribute__((packed)) W_ST_MsgIPCSSCommonIntCfgReq;

typedef struct W_MsgIPCSSCommonIntCfgACK_ST{
	W_U8 u8Result;
	W_S32 s32CfgResp;
} __attribute__((packed)) W_ST_MsgIPCSSCommonIntCfgACK;

#define W_MSG_IPC_SS_SET_VIDEO_PARAM_REQ       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 1)
#define W_MSG_IPC_SS_SET_VIDEO_PARAM_ACK       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 2)

#define W_MSG_IPC_SS_GET_VIDEO_PARAM_REQ       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 3)
#define W_MSG_IPC_SS_GET_VIDEO_PARAM_ACK      		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 4)

#define W_MSG_IPC_SS_SET_AUDIO_PARAM_REQ       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 5)
#define W_MSG_IPC_SS_SET_AUDIO_PARAM_ACK       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 6)

#define W_MSG_IPC_SS_GET_AUDIO_PARAM_REQ       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 7)
#define W_MSG_IPC_SS_GET_AUDIO_PARAM_ACK       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 8)


typedef struct W_MsgIPCSSSetIMGAttrReq_ST{
	W_U8 u8CenterFlip;
} __attribute__((packed))W_ST_MsgIPCSSSetIMGAttrReq;

typedef struct W_MsgIPCSSGetIMGAttrResp_ST{
	W_U8 u8Result;
	W_U8 u8CenterFlip;
} __attribute__((packed))W_ST_MsgIPCSSSetIMGAttrResp;

typedef struct W_MsgIPCSSSharpness_ST{
	W_U8 u8bManualSharpness;
	W_U8 u8Sharpness;
} __attribute__((packed))W_ST_MsgIPCSSSharpness;

typedef struct W_MsgIPCSSSharpnessReq_ST{
	W_ST_MsgIPCSSSharpness stCfg;
} __attribute__((packed))W_ST_MsgIPCSSSharpnessReq;

typedef struct W_MsgIPCSSSharpnessResp_ST{
	W_U8 u8Result;
	W_ST_MsgIPCSSSharpness stCfg;
} __attribute__((packed))W_ST_MsgIPCSSSharpnessResp;

/*ISP新增接口所需的参数*/
/*快门*/
typedef struct W_MsgIPCSSShutterParam_ST{
	W_U8  u8ShutterMode;
	W_U32 u32ShutterMax;
	W_U32 u32ShutterMin;
	W_U32 u32ShutterVal;
} __attribute__((packed))W_ST_MsgIPCSSShutterParam;

typedef struct W_MsgIPCSSShutterParmReq_ST{
	W_ST_MsgIPCSSShutterParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSSShutterParamReq;

typedef struct W_MsgIPCSSShutterParamResp_ST{
	W_U8 u8Result;
	W_ST_MsgIPCSSShutterParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSSShutterParamResp;

/*增益*/
typedef struct W_MsgIPCSSGainParam_ST{
	W_U8  u8GainMode;
	W_U32 u32GainMax;
	W_U32 u32GainVal;
} __attribute__((packed))W_ST_MsgIPCSSGainParam;

typedef struct W_MsgIPCSSGainParmReq_ST{
	W_ST_MsgIPCSSGainParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSSGainParamReq;

typedef struct W_MsgIPCSSGainParamResp_ST{
	W_U8 u8Result;
	W_ST_MsgIPCSSGainParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSSGainParamResp;

/*去雾*/
typedef struct W_MsgIPCSSDefogParam_ST{
	W_U8  u8DefogMode;
	W_U32 u32DefogValue;
} __attribute__((packed))W_ST_MsgIPCSSDefogParam;

typedef struct W_MsgIPCSSDefogParmReq_ST{
	W_ST_MsgIPCSSDefogParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSSDefogParamReq;

typedef struct W_MsgIPCSSDefogParamResp_ST{
	W_U8 u8Result;
	W_ST_MsgIPCSSDefogParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSSDefogParamResp;

/*手动白平衡*/
typedef struct W_MsgIPCSSWBLvlParam_ST{
	W_U8  u8ManualMode;
	W_U32 u32RGain;
	W_U32 u32BGain;
} __attribute__((packed))W_ST_MsgIPCSSWBLvlParam;

typedef struct W_MsgIPCSSWBLvlParmReq_ST{
	W_ST_MsgIPCSSWBLvlParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSSWBLvlParamReq;

typedef struct W_MsgIPCSSWBLvlParamResp_ST{
	W_U8 u8Result;
	W_ST_MsgIPCSSWBLvlParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSSWBLvlParamResp;


/*DRC*/
typedef struct W_MsgIPCSSDRCParam_ST{
	W_U8  u8DRCMode;
	W_U32 u32DRCVal;
} __attribute__((packed))W_ST_MsgIPCSSDRCParam;

typedef struct W_MsgIPCSSDRCParmReq_ST{
	W_ST_MsgIPCSSDRCParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSSDRCParamReq;

typedef struct W_MsgIPCSSDRCParamResp_ST{
	W_U8 u8Result;
	W_ST_MsgIPCSSDRCParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSSDRCParamResp;


/*ISP信息*/
typedef struct W_MsgIPCSSIspInfoParam_ST{
	W_U32 u32Shutter;
	W_U32 u32Gain;
} __attribute__((packed))W_ST_MsgIPCSSIspInfoParam;

typedef struct W_MsgIPCSSIspInfoParmReq_ST{
	W_ST_MsgIPCSSIspInfoParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSSIspInfoParamReq;

typedef struct W_MsgIPCSSIspInfoParamResp_ST{
	W_U8 u8Result;
	W_ST_MsgIPCSSIspInfoParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSSIspInfoParamResp;


typedef enum W_MsgDynAdjMode_EN
{
    W_DY_MSG_BLC_AUTO = 0,              //背光补偿(自动)
    W_DY_MSG_BLC_MANUAL,            //背光补偿(手动)
    W_DY_MSG_HLC,                       //强光抑制
    W_DY_MSG_CLOSE                      //关闭
}W_MsgDynAdjMode;

typedef struct W_MsgBLCRect_ST {
    W_U32 u32ImageWidth;    //采集图像的宽度
    W_U32 u32ImageHeight;   //采集图像的高度
    W_U32 u32BLCRectX;      //背光补偿(手动)区域左上角X坐标
    W_U32 u32BLCRectY;      //背光补偿(手动)区域左上角Y坐标
    W_U32 u32BLCRectH;      //背光补偿(手动)区域高度
    W_U32 u32BLCRectW;      //背光补偿(手动)区域宽度
} W_ST_MsgBLCRect;

/*blc*/
typedef struct W_MsgIPCSSBLCParam_ST{
	W_MsgDynAdjMode  eBlcMode;
	W_S32            s32AutoBlcStr;  //自动背光补偿强度
	W_ST_MsgBLCRect  stBlcRect;      //手动背光补偿区域
    W_S32            s32BlcStr;      //手动背光补偿强度
    W_S32            s32HlcStr;      //强光抑制强度
} __attribute__((packed))W_ST_MsgIPCSSBLCParam;

typedef struct W_MsgIPCSSBLCParmReq_ST{
	W_ST_MsgIPCSSBLCParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSSBLCParamReq;

typedef struct W_MsgIPCSSBLCParamResp_ST{
	W_U8 u8Result;
	W_ST_MsgIPCSSBLCParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSSBLCParamResp;
/*3DNR参数*/
typedef struct W_MsgIPCSS3DNRParam_ST{
	W_U8  u8_3DNRMode;
	W_U32 u32_3DNRVal;
} __attribute__((packed))W_ST_MsgIPCSS3DNRParam;

typedef struct W_MsgIPCSS3DNRParmReq_ST{
	W_ST_MsgIPCSS3DNRParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSS3DNRParamReq;

typedef struct W_MsgIPCSS3DNRParamResp_ST{
	W_U8 u8Result;
	W_ST_MsgIPCSS3DNRParam stCfg;
} __attribute__((packed))W_ST_MsgIPCSS3DNRParamResp;



#define W_MSGIPC_MAX_OSD_NUM (5)
typedef struct W_MsgIPCSSOSDParam_ST {
	W_BOOL bEnable;
	W_S32  s32PosX;
	W_S32  s32PosY;
	W_S32  s32Width;
	W_S32  s32Height;
	W_S32  s32FontSize;
	W_U8   au8Type[16];
	W_U8   au8Content[128];
} __attribute__((packed))W_ST_MsgIPCSSOSDParam;

typedef struct W_MsgIPCSSOSDParams_ST {
	W_S32 s32OSDNum;
	W_ST_MsgIPCSSOSDParam astOSDParam[W_MSGIPC_MAX_OSD_NUM];
} W_ST_MsgIPCSSOSDParams;

typedef struct W_MsgIPCSSOSDParamsReq_ST{
	W_ST_MsgIPCSSOSDParams stCfg;
} __attribute__((packed))W_ST_MsgIPCSSOSDParamsReq;

typedef struct W_MsgIPCSSOSDParamsResp_ST{
	W_U8 u8Result;
	W_ST_MsgIPCSSOSDParams stCfg;
} __attribute__((packed))W_ST_MsgIPCSSOSDParamsResp;

/* VDA config struct */
typedef struct W_MsgIPCSSVDAAREA
{
    W_S32 s32Left;             
    W_S32 s32Top;               
    W_S32 s32Width;
    W_S32 s32Height;
} __attribute__((packed))W_ST_MsgIPCSSVDAAREA;

typedef struct W_MsgIPCSSVDAParams
{
    W_S32 s32ViChn;
    W_S32 s32VdaChn;
    W_S32 vDetectType;
    W_S32 vDetectEnable;
    W_S32 vDetectSense;
    W_S32 vDtectAreaNum;
    W_ST_MsgIPCSSVDAAREA astMDArea[4];
}__attribute__((packed))W_ST_MsgIPCSSVDAParams;

typedef struct W_MsgIPCSSVDAConfReq{
	W_ST_MsgIPCSSVDAParams stCfg;
} __attribute__((packed))W_ST_MsgIPCSSVDAParamsReq;

typedef struct W_MsgIPCSSVDAConfResp{
	W_U8 u8Result;
	W_ST_MsgIPCSSVDAParams stCfg;
} __attribute__((packed))W_ST_MsgIPCSSVDAParamsResp;


#define W_MSG_IPC_SS_SET_IMG_CONTRAST_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 9)
#define W_MSG_IPC_SS_SET_IMG_CONTRAST_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 10)

#define W_MSG_IPC_SS_GET_IMG_CONTRAST_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 11)
#define W_MSG_IPC_SS_GET_IMG_CONTRAST_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 12)

#define W_MSG_IPC_SS_SET_IMG_BRIGHTNESS_REQ     	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 13)
#define W_MSG_IPC_SS_SET_IMG_BRIGHTNESS_ACK     	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 14)

#define W_MSG_IPC_SS_GET_IMG_BRIGHTNESS_REQ     	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 15)
#define W_MSG_IPC_SS_GET_IMG_BRIGHTNESS_ACK     	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 16)

#define W_MSG_IPC_SS_SET_IMG_SHARPNESS_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 17)
#define W_MSG_IPC_SS_SET_IMG_SHARPNESS_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 18)

#define W_MSG_IPC_SS_GET_IMG_SHARPNESS_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 19)
#define W_MSG_IPC_SS_GET_IMG_SHARPNESS_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 20)

#define W_MSG_IPC_SS_SET_IMG_SATURATION_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 21)
#define W_MSG_IPC_SS_SET_IMG_SATURATION_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 22)

#define W_MSG_IPC_SS_GET_IMG_SATURATION_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 23)
#define W_MSG_IPC_SS_GET_IMG_SATURATION_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 24)

#define W_MSG_IPC_SS_SET_IMG_HUE_REQ       			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 25)
#define W_MSG_IPC_SS_SET_IMG_HUE_ACK       			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 26)

#define W_MSG_IPC_SS_GET_IMG_HUE_REQ       			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 27)
#define W_MSG_IPC_SS_GET_IMG_HUE_ACK       			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 28)

/*新增ISP参数*/
#define W_MSG_IPC_SS_SET_IMG_SHUTTER_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 200)
#define W_MSG_IPC_SS_SET_IMG_SHUTTER_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 201)

#define W_MSG_IPC_SS_SET_IMG_GAIN_REQ               W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 202)
#define W_MSG_IPC_SS_SET_IMG_GAIN_ACK               W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 203)

#define W_MSG_IPC_SS_SET_IMG_2DNR_REQ               W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 204)
#define W_MSG_IPC_SS_SET_IMG_2DNR_ACK               W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 205)

#define W_MSG_IPC_SS_SET_IMG_DEFOG_REQ              W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 206)
#define W_MSG_IPC_SS_SET_IMG_DEFOG_ACK              W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 207)

#define W_MSG_IPC_SS_SET_IMG_WBMODE_REQ             W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 208)
#define W_MSG_IPC_SS_SET_IMG_WBMODE_ACK             W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 209)

#define W_MSG_IPC_SS_SET_IMG_WBLVL_REQ              W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 210)
#define W_MSG_IPC_SS_SET_IMG_WBLVL_ACK              W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 211)

#define W_MSG_IPC_SS_SET_IMG_GAMMA_REQ              W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 212)
#define W_MSG_IPC_SS_SET_IMG_GAMMA_ACK              W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 213)

#define W_MSG_IPC_SS_GET_IMG_SHUTTER_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 214)
#define W_MSG_IPC_SS_GET_IMG_SHUTTER_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 215)

#define W_MSG_IPC_SS_GET_IMG_GAIN_REQ               W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 216)
#define W_MSG_IPC_SS_GET_IMG_GAIN_ACK               W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 217)

#define W_MSG_IPC_SS_GET_IMG_2DNR_REQ               W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 218)
#define W_MSG_IPC_SS_GET_IMG_2DNR_ACK               W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 219)

#define W_MSG_IPC_SS_GET_IMG_DEFOG_REQ              W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 220)
#define W_MSG_IPC_SS_GET_IMG_DEFOG_ACK              W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 221)

#define W_MSG_IPC_SS_GET_IMG_WBMODE_REQ             W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 222)
#define W_MSG_IPC_SS_GET_IMG_WBMODE_ACK             W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 223)

#define W_MSG_IPC_SS_GET_IMG_WBLVL_REQ              W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 224)
#define W_MSG_IPC_SS_GET_IMG_WBLVL_ACK              W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 225)

#define W_MSG_IPC_SS_GET_IMG_GAMMA_REQ              W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 226)
#define W_MSG_IPC_SS_GET_IMG_GAMMA_ACK              W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 227)

#define W_MSG_IPC_SS_GET_IMG_ISPINFO_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 228)
#define W_MSG_IPC_SS_GET_IMG_ISPINFO_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 229)

#define W_MSG_IPC_SS_SET_IMG_3DNRMODE_REQ			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 230)
#define W_MSG_IPC_SS_SET_IMG_3DNRMODE_ACK			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 231)

#define W_MSG_IPC_SS_GET_IMG_3DNRMODE_REQ			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 232)
#define W_MSG_IPC_SS_GET_IMG_3DNRMODE_ACK			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 233)

#define W_MSG_IPC_SS_SET_IMG_FOCUS_MODE_REQ			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 234)
#define W_MSG_IPC_SS_SET_IMG_FOCUS_MODE_ACK			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 235)

#define W_MSG_IPC_SS_GET_IMG_FOCUS_MODE_REQ			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 236)
#define W_MSG_IPC_SS_GET_IMG_FOCUS_MODE_ACK			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 237)

#define W_MSG_IPC_SS_SET_IMG_DRC_REQ                W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 238)
#define W_MSG_IPC_SS_SET_IMG_DRC_ACK                W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 239)

#define W_MSG_IPC_SS_GET_IMG_DRC_REQ                W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 240)
#define W_MSG_IPC_SS_GET_IMG_DRC_ACK                W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 241)

#define W_MSG_IPC_SS_SET_IMG_BLC_REQ                W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 242)
#define W_MSG_IPC_SS_SET_IMG_BLC_ACK                W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 243)

#define W_MSG_IPC_SS_GET_IMG_BLC_REQ                W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 244)
#define W_MSG_IPC_SS_GET_IMG_BLC_ACK                W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 245)

#define W_MSG_IPC_SS_SET_HUMAN_ALARM_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 246)
#define W_MSG_IPC_SS_SET_HUMAN_ALARM_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 247)
#define W_MSG_IPC_SS_GET_HUMAN_ALARM_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 248)
#define W_MSG_IPC_SS_GET_HUMAN_ALARM_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 249)

#define W_MSG_IPC_SS_SET_OSD_DEBUG_REQ            	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 250)
#define W_MSG_IPC_SS_SET_OSD_DEBUG_ACK            	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 251)
#define W_MSG_IPC_SS_GET_OSD_DEBUG_REQ            	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 252)
#define W_MSG_IPC_SS_GET_OSD_DEBUG_ACK            	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 253)

#define W_MSG_IPC_SS_SET_OUTSIDE_PF_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 254)
#define W_MSG_IPC_SS_SET_OUTSIDE_PF_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 255)
#define W_MSG_IPC_SS_GET_OUTSIDE_PF_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 256)
#define W_MSG_IPC_SS_GET_OUTSIDE_PF_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 257)

#define W_MSG_IPC_SS_SET_VIDEO_FORMAT_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 258)
#define W_MSG_IPC_SS_SET_VIDEO_FORMAT_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 259)
#define W_MSG_IPC_SS_GET_VIDEO_FORMAT_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 260)
#define W_MSG_IPC_SS_GET_VIDEO_FORMAT_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 261)

#define W_MSG_IPC_SS_REQUEST_IDR_REQ                 W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 262)
#define W_MSG_IPC_SS_REQUEST_IDR_ACK                 W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 263)

#define W_MSG_IPC_SS_SET_SCENE_REQ                  W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 264)
#define W_MSG_IPC_SS_SET_SCENE_ACK                  W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 265)
#define W_MSG_IPC_SS_GET_SCENE_REQ                  W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 266)
#define W_MSG_IPC_SS_GET_SCENE_ACK                  W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 267)

#define W_MSG_IPC_SS_SET_EV_COMP_REQ                W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 268)
#define W_MSG_IPC_SS_SET_EV_COMP_ACK                W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 269)
#define W_MSG_IPC_SS_GET_EV_COMP_REQ                W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 270)
#define W_MSG_IPC_SS_GET_EV_COMP_ACK                W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 271)

#define W_MSGIPC_MAX_FDAREA_NUM (5)
typedef struct W_MsgDFAreaRect_ST {
	W_S32 s32PosX;
	W_S32 s32PosY;
	W_S32 s32Width;
	W_S32 s32Height;
} W_ST_MsgDFAreaRect;

typedef struct W_MsgDAreaQuad_ST {
	W_S32 s32LTX;
	W_S32 s32LTY;
	W_S32 s32RTX;
	W_S32 s32RTY;
	W_S32 s32LBX;
	W_S32 s32LBY;
	W_S32 s32RBX;
	W_S32 s32RBY;
} W_ST_MsgDAreaQuad;

typedef struct W_MsgIPCSSFDCfg_ST{
	W_U8  u8Sensitivity;							///<灵敏度：1-5，越高越灵敏,默认3
	W_U16 u16DetectSize;							///<检测尺寸80-540
	W_U8  u8SnapMode;								///<抓拍模式,0:连续抓拍，1:最佳人脸
	W_U16 u16SnapFPS;								///<抓拍间隔,30-180
	W_U8  u8SnapType;								///<抓拍类型,0:人脸，1：头肩，2：全身，3：头肩+全身
	W_U16 u16DetectAreaX;							///<检测区域横坐标(左上角), 0-1919
	W_U16 u16DetectAreaY;							///<检测区域纵坐标(左上角), 0-1079
	W_U16 u16DetectAreaWidth;						///<检测区域宽度: 80-1920
	W_U16 u16DetectAreaHeight;						///<检测区域高度: 80-1080
	W_U8  u8YawOffset;								///<左右[0-90]
	W_U16 u16TrackIDReservedFrames;					///<目标ID跟踪保留帧
	W_FLOAT fFilterScore;							///<人脸过滤评分
	W_U8 u8FirstSnap;								///<首帧即抓
	W_U8 u8EncProfile;								///<图像编码质
	W_FLOAT fScale;									///<人脸图像外扩系数
	W_S32 s32AreaNum;								///检测区域数量
	W_ST_MsgDFAreaRect stAreas[W_MSGIPC_MAX_FDAREA_NUM];	///检测区域(x,y,w,h)
/*新增参数*/
	W_U16 u16DetectSizeMax;                         ///<检测尺寸上限
} __attribute__((packed))W_ST_MsgIPCSSFDCfg;

typedef struct W_MsgIPCSSSetFDCfgReq_ST{
	W_ST_MsgIPCSSFDCfg stCfg;
} __attribute__((packed))W_ST_MsgIPCSSSetFDCfgReq;

typedef struct W_MsgIPCSSGetFDCfgResp_ST{
	W_U8 u8Result;
	W_ST_MsgIPCSSFDCfg stCfg;
} __attribute__((packed))W_ST_MsgIPCSSGetFDCfgResp;

#define W_MSG_IPC_SS_SET_FD_CFG_REQ       			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 29)
#define W_MSG_IPC_SS_SET_FD_CFG_ACK       			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 30)

#define W_MSG_IPC_SS_GET_FD_CFG_REQ       			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 31)
#define W_MSG_IPC_SS_GET_FD_CFG_ACK       			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 32)




typedef struct W_MsgIPCSSSnapshotReq_ST{
	W_CHAR	cFilePath[W_MSGIPC_MAX_STR_LEN + 1];	///<抓拍文件存储路径
} __attribute__((packed))W_ST_MsgIPCSSSnapshotReq;

#define W_MSG_IPC_SS_ACT_STREAM_SNAPSHOT_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 33)
#define W_MSG_IPC_SS_ACT_STREAM_SNAPSHOT_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 34)


typedef struct W_MsgIPCSSGetFDVerResp_ST{
	W_U8 u8Result;
	W_S32 s32Ver;
	W_S8  as8Version[128];
} __attribute__((packed))W_ST_MsgIPCSSGetFDVerResp;

#define W_MSG_IPC_SS_GET_FD_VER_REQ       			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 35)
#define W_MSG_IPC_SS_GET_FD_VER_ACK       			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 36)


typedef struct W_MsgIPCSSSetCenterFlipReq_ST{
	W_U8 u8CenterFlip;
} __attribute__((packed))W_ST_MsgIPCSSSetCenterFlipReq;

typedef struct W_MsgIPCSSGetCenterFlipResp_ST{
	W_U8 u8Result;
	W_U8 u8CenterFlip;
} __attribute__((packed))W_ST_MsgIPCSSGetCenterFlipResp;

#define W_MSG_IPC_SS_SET_CENTERFLIP_REQ       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 37)
#define W_MSG_IPC_SS_SET_CENTERFLIP_ACK       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 38)

#define W_MSG_IPC_SS_GET_CENTERFLIP_REQ       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 39)
#define W_MSG_IPC_SS_GET_CENTERFLIP_ACK       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 40)

typedef struct W_MsgIPCSSSnapshotFaceReq_ST{
	W_CHAR	cDirPath[W_MSGIPC_MAX_STR_LEN + 1];	///<抓拍文件存储路径
} __attribute__((packed))W_ST_MsgIPCSSSnapshotFaceReq;

#define W_MSG_IPC_SS_ACT_STREAM_SNAPSHOT_FACE_REQ	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 41)
#define W_MSG_IPC_SS_ACT_STREAM_SNAPSHOT_FACE_ACK   W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 42)

#define W_MSG_IPC_SS_SET_IMG_WDRMODE_REQ       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 43)
#define W_MSG_IPC_SS_SET_IMG_WDRMODE_ACK       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 44)

#define W_MSG_IPC_SS_GET_IMG_WDRMODE_REQ       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 45)
#define W_MSG_IPC_SS_GET_IMG_WDRMODE_ACK       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 46)

#define W_MSG_IPC_SS_SET_IMG_LUMINCPS_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 47)
#define W_MSG_IPC_SS_SET_IMG_LUMINCPS_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 48)

#define W_MSG_IPC_SS_GET_IMG_LUMINCPS_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 49)
#define W_MSG_IPC_SS_GET_IMG_LUMINCPS_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 50)


#define W_MSG_IPC_SS_SET_RESERVE_FACE_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 51)
#define W_MSG_IPC_SS_SET_RESERVE_FACE_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 52)
#define W_MSG_IPC_SS_GET_RESERVE_FACE_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 53)
#define W_MSG_IPC_SS_GET_RESERVE_FACE_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 54)

#define W_MSG_IPC_SS_SET_DRWA_FACE_RANGE_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 55)
#define W_MSG_IPC_SS_SET_DRWA_FACE_RANGE_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 56)
#define W_MSG_IPC_SS_GET_DRWA_FACE_RANGE_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 57)
#define W_MSG_IPC_SS_GET_DRWA_FACE_RANGE_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 58)

#define W_MSG_IPC_SS_SET_OSD_PARAMS_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 59)
#define W_MSG_IPC_SS_SET_OSD_PARAMS_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 60)
#define W_MSG_IPC_SS_GET_OSD_PARAMS_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 61)
#define W_MSG_IPC_SS_GET_OSD_PARAMS_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 62)

#define W_MSG_IPC_SS_Trigger_RTMP_Push_REQ W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 63)
#define W_MSG_IPC_SS_Trigger_RTMP_Push_ACK W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 64)

#define W_MSG_IPC_SS_AUDIO_SPEAKER_REQ 				W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 65)
#define W_MSG_IPC_SS_AUDIO_SPEAKER_ACK 				W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 66)

#define W_MSG_IPC_SS_GET_ISPFV_REQ 				W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 67)
#define W_MSG_IPC_SS_GET_ISPFV_ACK 				W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 68)

#define W_MSG_IPC_SS_SET_ISPMOTORCMD_REQ 			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 69)
#define W_MSG_IPC_SS_SET_ISPMOTORCMD_ACK 			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 70)

#define W_MSG_IPC_SS_Trigger_RTMP_Push_AudioCall_REQ W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 71)
#define W_MSG_IPC_SS_Trigger_RTMP_Push_AudioCall_ACK W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 72)

#define W_MSG_IPC_SS_SET_VDA_PARAMS_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 73)
#define W_MSG_IPC_SS_SET_VDA_PARAMS_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 74)
#define W_MSG_IPC_SS_GET_VDA_PARAMS_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 75)
#define W_MSG_IPC_SS_GET_VDA_PARAMS_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 76)

#define W_MSG_IPC_SS_SET_VIDEO_PARAM_V2_REQ         W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 77)
#define W_MSG_IPC_SS_SET_VIDEO_PARAM_V2_ACK         W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 78)
#define W_MSG_IPC_SS_GET_VIDEO_PARAM_V2_REQ         W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 79)
#define W_MSG_IPC_SS_GET_VIDEO_PARAM_V2_ACK         W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 80)

#define W_MSG_IPC_SS_UPDATE_USER_PASSWORD_REQ       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 81)
#define W_MSG_IPC_SS_UPDATE_USER_PASSWORD_ACK       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 82)

#define W_MSG_IPC_SS_GET_USER_PASSWORD_REQ          W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 83)
#define W_MSG_IPC_SS_GET_USER_PASSWORD_ACK          W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 84)

#define W_MSG_IPC_SS_GET_IMG_LDC_REQ          W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 85)
#define W_MSG_IPC_SS_GET_IMG_LDC_ACK          W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 86)

#define W_MSG_IPC_SS_SET_IMG_LDC_REQ          W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 87)
#define W_MSG_IPC_SS_SET_IMG_LDC_ACK          W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 88)


typedef struct W_MsgIPCSSUpdateUsrPwd_ST{
    W_S8    s8UserName[32];
    W_S8    s8Password[64];
} __attribute__((packed))W_ST_MsgIPCSSUpdateUsrPwdReq;

typedef struct W_MsgIPCSSGetUsrPwd_ST{
    W_U8    u8Result;
    W_S8    s8UserName[32];
    W_S8    s8Password[64];
} __attribute__((packed))W_ST_MsgIPCSSGetUsrPwdResp;

#define W_MSGIPC_MAX_RESOLUTION_NUM (5)
typedef struct W_MsgIPCSSVideoParams_ST{
	W_U32 u32Channel;			///<通道：0-主流，1-辅流
	W_U32 u32Width;				///<分辨率宽
	W_U32 u32Height;			///<分辨率高
	W_U32 u32BitrateCtl;		///<码率控制模式
	W_U32 u32MaxBitrate;		///<码率
	W_U32 u32MaxQP;				///<VBR编码质量上限
	W_U32 u32MinQP;				///<VBR编码质量下限
	W_U32 u32FPS;				///<帧率
	W_U32 u32Profile;			///<编码器编码质量：0-低, 1-中, 2-高
	W_U32 u32GOP;				///<I帧间隔
	W_S32 s32ResolutionNum;		///<支持的分辨率个数
	W_U32 a2u8Resolution[W_MSGIPC_MAX_RESOLUTION_NUM][2]; ///<支持的分辨率, 最多5个, [x][0]: width, [x][1]: height
} __attribute__((packed))W_ST_MsgIPCSSVideoParams;

typedef struct W_MsgIPCSSVideoParamsReq_ST{
	W_ST_MsgIPCSSVideoParams stCfg;
} __attribute__((packed))W_ST_MsgIPCSSVideoParamsReq;

typedef struct W_MsgIPCSSVideoParamsResp_ST{
	W_U8 u8Result;
	W_ST_MsgIPCSSVideoParams stCfg;
} __attribute__((packed))W_ST_MsgIPCSSVideoParamsResp;

typedef struct W_MsgIPCSSVideoParamsV2_ST{
	W_S8  s8Format[8];			///<编码方式, h264, h265
	W_U32 u32Channel;			///<通道：0-主流，1-辅流
	W_U32 u32Width;				///<分辨率宽
	W_U32 u32Height;			///<分辨率高
	W_U32 u32BitrateCtl;		///<码率控制模式
	W_U32 u32MaxBitrate;		///<码率
	W_U32 u32MaxQP;				///<VBR编码质量上限
	W_U32 u32MinQP;				///<VBR编码质量下限
	W_U32 u32FPS;				///<帧率
	W_U32 u32Profile;			///<编码器编码质量：0-低, 1-中, 2-高
	W_U32 u32GOP;				///<I帧间隔
	W_S32 s32ResolutionNum;		///<支持的分辨率个数
	W_U32 a2u8Resolution[W_MSGIPC_MAX_RESOLUTION_NUM][2]; ///<支持的分辨率, 最多5个, [x][0]: width, [x][1]: height
} __attribute__((packed))W_ST_MsgIPCSSVideoParamsV2;

typedef struct W_MsgIPCSSVideoParamsReqV2_ST{
	W_ST_MsgIPCSSVideoParamsV2 stCfg;
} __attribute__((packed))W_ST_MsgIPCSSVideoParamsV2Req;

typedef struct W_MsgIPCSSVideoParamsRespV2_ST{
	W_U8 u8Result;
	W_ST_MsgIPCSSVideoParamsV2 stCfg;
} __attribute__((packed))W_ST_MsgIPCSSVideoParamsV2Resp;


typedef struct W_MsgIPCSSAudioParams_ST{
	W_S32 s32EncType;				///<音频编码类型
	W_S32 s32SampleRate;			///<音频采样率
	W_S32 s32InputVolume;			///<输入音量
	W_S32 s32OutputVolume;			///<输出音量
	W_BOOL bInputMuteOn;			///<输入静音开关
	W_BOOL bOutPutMuteOn;			///<输出静音开关
} __attribute__((packed))W_ST_MsgIPCSSAudioParams;

typedef struct W_MsgIPCSSAudioParamsReq_ST{
	W_ST_MsgIPCSSAudioParams stCfg;
} __attribute__((packed))W_ST_MsgIPCSSAudioParamsReq;

typedef struct W_MsgIPCSSAudioParamsResp_ST{
	W_U8 u8Result;
	W_ST_MsgIPCSSAudioParams stCfg;
} __attribute__((packed))W_ST_MsgIPCSSAudioParamsResp;

/***********************************************************
*变量名称:W_ST_MsgIPCSSIspMotorCmdParam
*变量描述:电机指令
*作     者:ISP_GROUP_ZHH
*时     间:2020-8-11
***********************************************************/
/**********************修改记录*****************************
*修改时间:2020-8-11 ISP_GROUP_ZHH
*修改内容:创建变量
***********************************************************/
typedef struct W_MsgIPCSSIspMotorCmdParam_ST
{
    W_S32 s32IspDev;                //ISP序号
    W_U32 u32MotorCmd;              //电机指令
    W_U32 u32Val;                   //电机参数
}__attribute__((packed))W_ST_MsgIPCSSIspMotorCmdParam;

/***********************************************************
*变量名称:W_ST_MsgIPCSSIspMotorCmdParam
*变量描述:电机指令
*作     者:ISP_GROUP_ZHH
*时     间:2020-8-21
***********************************************************/
/**********************修改记录*****************************
*修改时间:2020-8-21 ISP_GROUP_ZHH
*修改内容:创建变量
***********************************************************/
typedef struct W_ST_MsgSetIspMotorCmdParamReq_ST
{
    W_ST_MsgIPCSSIspMotorCmdParam stMotorParam;
} __attribute__((packed))W_ST_MsgSetIspMotorCmdParamReq;


typedef struct W_MsgIPCSSMotorACK_ST{
	W_U8 u8Result;
	W_U32 u32CfgResp;
} __attribute__((packed)) W_ST_MsgIPCSSMotorACK;


/***********************************************************
*  sunrise x1 support msg interface
***********************************************************/
/* X1 配置 */
typedef struct W_MsgFaceSnapParam_ST
{
    W_S32 snapSize;          /* 抓拍人脸最小尺寸 32~256 默认 60 */
    W_S32 frontal;           /* 正侧脸识别阀值 -2000~2000 默认 0 */
    W_S32 begainPostFrame;   /* 抓拍优选帧数 10~1000 默认 200 */
    W_S32 firstNumAvail;     /* 对同一Track ID抓拍人脸数 1~3 默认1 */
    W_S32 resnap;            /* 再次抓拍帧数1~1000 默认 75 */
    W_S32 snapScale;         /* 人脸外扩系统 1~40默认 16 */
    W_S32 boundW;            /* 人脸边界宽度阀值 0~10默认 0*/
    W_S32 boundH;            /* 人脸边界高度阀值 0~10默认 0 */
    W_S32 snapPoseStep;      /* 抠图pose值递增值 10-500 默认 200 */
    W_S32 trackEliminate;    /* 人脸跟踪识别灵敏度 0-255 默认 62 */
    W_S32 numFrameVanish;    /* TrackID 消息帧数 1-100 默认 30 */
    W_S32 optinumTime;       /* 优选时间 1-10 默认 3 */
} __attribute__((packed))W_ST_MsgFaceSnapParam;

typedef struct W_ST_MsgSetFaceSnapParamReq_ST{
	W_ST_MsgFaceSnapParam stSnapParam;
} __attribute__((packed))W_ST_MsgSetFaceSnapParamReq;

typedef struct W_MsgGetFaceSnapParamResp_ST{
	W_U8 u8Result;
	W_ST_MsgFaceSnapParam stSnapParam;
} __attribute__((packed))W_ST_MsgGetFaceSnapParamResp;

/* 万店掌配置 */
typedef struct W_MsgX1FaceSnapParam_ST
{
	W_S32 s32SnapMode;			/* 抓拍模式 0:连续抓拍模式，1:最佳人脸模式 */
	W_S32 s32SnapFPS;			/* 续抓拍模式下的帧率，50-200 */
	W_S32 s32DetectSize;		/* 抓拍人脸最小尺寸[60,256] */
	W_S32 s32Frontal;			/* 正侧脸识别阈值[-2000, 2000], 值越高对人脸质量要求越高 */
	W_S32 s32Sensitivity;	 	/* 检测灵敏度，1-5,5最高 */
	W_S32 s32LocalCampSwitch;	/* 是否开启本地比对 0-关闭, 1-开启 */
	W_S32 s32EncodeProfile;	 	/* 人脸图像编码质量 0-高，1-中，2-低 */
	W_S32 s32ReseverFrames;	 	/* ID保留帧[5, 100] */
	W_S32 s32FirstSnap;		 	/* 首帧即抓 0-关闭，1-开启 */
	W_S32 s32Scale;			 	/* 人脸图像外扩系数 [10, 40] -> [1.0, 3.0] */
	W_S32 s32AreaNum;										///检测区域数量
	W_ST_MsgDFAreaRect stAreas[W_MSGIPC_MAX_FDAREA_NUM];	///检测区域(x,y,w,h)
}__attribute__((packed))W_ST_MsgX1FaceSnapParam;

typedef struct W_ST_MsgSetX1FaceSnapParamReq_ST{
	W_ST_MsgX1FaceSnapParam stCfg;
} __attribute__((packed))W_ST_MsgSetX1FaceSnapParamReq;

typedef struct W_MsgGetX1FaceSnapParamResp_ST{
	W_U8 u8Result;
	W_ST_MsgX1FaceSnapParam stCfg;
} __attribute__((packed))W_ST_MsgGetX1FaceSnapParamResp;


typedef struct W_MsgFeatureOpration_ST
{
    W_S8 feaName[48];
    W_S8 faceUrl[256];
    W_S32 feaType;
    W_S32 feaIndex;
} __attribute__((packed))W_ST_MsgFeatureOpration;



typedef struct W_MsgGetX1VerResp_ST {
	W_U8 u8Result;
	W_S8 as8Ver[128];
} __attribute__((packed))W_ST_MsgGetX1VerResp;

#define W_MSG_IPC_SS_SET_X1_MODE_TYPE_REQ     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 100)
#define W_MSG_IPC_SS_SET_X1_MODE_TYPE_ACK     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 101)
#define W_MSG_IPC_SS_GET_X1_MODE_TYPE_REQ     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 102)
#define W_MSG_IPC_SS_GET_X1_MODE_TYPE_ACK     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 103)

#define W_MSG_IPC_SS_SET_STORE_TYPE_REQ     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 104)
#define W_MSG_IPC_SS_SET_STORE_TYPE_ACK     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 105)
#define W_MSG_IPC_SS_GET_STORE_TYPE_REQ     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 106)
#define W_MSG_IPC_SS_GET_STORE_TYPE_ACK     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 107)

#define W_MSG_IPC_SS_SET_LOCAL_COMPARE_REQ     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 108)
#define W_MSG_IPC_SS_SET_LOCAL_COMPARE_ACK     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 109)
#define W_MSG_IPC_SS_GET_LOCAL_COMPARE_REQ     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 110)
#define W_MSG_IPC_SS_GET_LOCAL_COMPARE_ACK     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 111)

#define W_MSG_IPC_SS_SET_FACE_SNAP_PARAM_REQ     	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 112)
#define W_MSG_IPC_SS_SET_FACE_SNAP_PARAM_ACK     	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 113)
#define W_MSG_IPC_SS_GET_FACE_SNAP_PARAM_REQ     	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 114)
#define W_MSG_IPC_SS_GET_FACE_SNAP_PARAM_ACK     	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 115)

#define W_MSG_IPC_SS_EXTRACT_FEATURE_REQ     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 116)
#define W_MSG_IPC_SS_EXTRACT_FEATURE_ACK     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 117)

#define W_MSG_IPC_SS_FEATURE_DELETE_REQ     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 118)
#define W_MSG_IPC_SS_FEATURE_DELETE_ACK     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 119)

#define W_MSG_IPC_SS_FEATURE_UPDATE_REQ     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 120)
#define W_MSG_IPC_SS_FEATURE_UPDATE_ACK     	    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 121)

#define W_MSG_IPC_SS_FEATURE_LIST_REQ     	        W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 122)
#define W_MSG_IPC_SS_FEATURE_LIST_ACK     	        W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 123)

#define W_MSG_IPC_SS_GET_X1_FD_VER_REQ     	        W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 124)
#define W_MSG_IPC_SS_GET_X1_FD_VER_ACK     	        W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 125)

#define W_MSG_IPC_SS_SET_X1_FACE_SNAP_PARAM_REQ		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 126)
#define W_MSG_IPC_SS_SET_X1_FACE_SNAP_PARAM_ACK		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 127)
#define W_MSG_IPC_SS_GET_X1_FACE_SNAP_PARAM_REQ		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 128)
#define W_MSG_IPC_SS_GET_X1_FACE_SNAP_PARAM_ACK		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 129)





/***********************************************************
*  brief: 	face recognition support msg interface
*  author: 	huangzuhong
*  date: 	2020-11-25
***********************************************************/
/* 错误码 */
typedef enum W_FaceGroupErrorCode_EN
{
	W_FACE_ERROR_COMM_SUCC = 200000,
	W_FACE_ERROR_COMM_PARAM_INVALID = 400100,
	W_FACE_ERROR_COMM_GROUP_NOT_FOUND,
	W_FACE_ERROR_COMM_INTERNAL_ERROR,
	W_FACE_ERROR_COMM_INTERNAL_PARAM_INVALID,
	W_FACE_ERROR_COMM_INTERNAL_NOT_ENOUGH_MEMORY,
	W_FACE_ERROR_COMM_INTERNAL_EXECUTE_ERROR,
	W_FACE_ERROR_COMM_INTERNAL_DB_ERROR,
	W_FACE_ERROR_GROUP_CREATE_FAIL = 400111,
	W_FACE_ERROR_GROUP_CREATE_FAIL_GROUP_EXIST,
	W_FACE_ERROR_GROUP_CREATE_FAIL_CREATE_DB,
	W_FACE_ERROR_GROUP_CREATE_FAIL_INSERT_DB,
	W_FACE_ERROR_GROUP_CREATE_FAIL_GROUP_FULL,
	W_FACE_ERROR_GROUP_DELETE_FAIL = 400121,
	W_FACE_ERROR_GROUP_DELETE_FAIL_DELETE_FACETABLE,
	W_FACE_ERROR_GROUP_DELETE_FAIL_DELETE_GROUPNODE,
	W_FACE_ERROR_GROUP_DELETE_FAIL_DELETE_ALGGROUP,
	W_FACE_ERROR_GROUP_QUERY_FAIL = 400131,
	W_FACE_ERROR_FACE_INSERT_FAIL = 400141,
	W_FACE_ERROR_FACE_INSERT_FAIL_PICTURE_FULL,
	W_FACE_ERROR_FACE_INSERT_FAIL_NO_PICTURE,
	W_FACE_ERROR_FACE_INSERT_FAIL_NO_VALID_PICTURE,
	W_FACE_ERROR_FACE_INSERT_FAIL_DOWNLOAD_OR_FORMAT_ERROR,
	W_FACE_ERROR_FACE_INSERT_FAIL_EXTRACT_FEATURE_FAIL,
	W_FACE_ERROR_FACE_INSERT_FAIL_CREATE_ALGGROUP_FAIL,
	W_FACE_ERROR_FACE_INSERT_FAIL_INSERT_ALGGROUP_FAIL,
	W_FACE_ERROR_FACE_INSERT_FAIL_GEN_FEATURE_TOKEN_FAIL,
	W_FACE_ERROR_FACE_INSERT_FAIL_CREATE_FACETABLE_FAIL,
	W_FACE_ERROR_FACE_INSERT_FAIL_INSERT_FACETABLE_FAIL,
	W_FACE_ERROR_FACE_DELETE_FAIL = 400161,
	W_FACE_ERROR_FACE_DELETE_FAIL_DELETE_FROM_DB_FAIL,
	W_FACE_ERROR_FACE_DELETE_FAIL_DELETE_FROM_ALG_FAIL,
	W_FACE_ERROR_FACE_QUERY_FAIL = 400171,
	W_FACE_ERROR_FACE_QUERY_FAIL_QUERY_FROM_DB_FAIL,
} W_EN_FaceGroupErrorCode;

#define W_MAX_FACEINFO_NUM 	(100)
#define W_MAX_PICTURE_NUM 	(5)
#define W_MAX_GROUP_NUM 	(10)
#define W_USER_PIC_SAVE_ROOT 	"/data/lighttpd/pic"

enum {
	W_PIC_SRC_TYPE_HTTP_URL = 0,
	W_PIC_SRC_TYPE_BASE64,
	W_PIC_SRC_TYPE_BUTT
};

typedef struct W_MsgData_ST
{
	W_U32 u32DataLen;
	W_S8  as8Data[0];
} __attribute__((packed))W_ST_MsgData;

typedef struct W_MsgCommonReq_ST
{
	W_U32 u32TotalLen;
	W_U32 u32Result;
	W_U32 u32DataLen;
	W_S8  as8Data[0];
} __attribute__((packed))W_ST_MsgCommonReq;
typedef W_ST_MsgCommonReq W_ST_MsgCommonResp;

typedef struct W_MsgPersonInfo_ST
{
    W_S8        as8Name[48];				///< 名字
    W_U32       u32Gender;					///< 性别
    W_U32       u32DateOfBirth;				///< 出生日期
    W_S8        as8PhoneNumber[16];			///< 手机号码
    W_S8        as8Email[64];				///< 电子邮箱
    W_S8        as8Remark[64];				///< 备注
} __attribute__((packed))W_ST_MsgPersonInfo;

typedef struct W_MsgPicture_ST
{
    W_S8  as8FaceUrl[256];							///< [in]: 人脸图片下载地址, 如果图片类型是base64, 则该字段是图片再本地存放的地址
    W_S8  as8MD5Sum[64];							///< [in]: 人脸图片MD5校验和
	W_S32 s32PicSrcType;							///< [in]: 人脸图片来源类型: 0-HTTP URL, 1-base64 source
	W_S8  as8Token[64];								///< [out]: 一个人脸特征对应唯一token
	W_S32 s32Errno;									///< [out]: 人脸图片处理错误码
    W_S8  as8Msg[128];								///< [out]: 人脸图片处理结果描述
}  __attribute__((packed))W_ST_MsgPicture;

typedef struct W_MsgFeature_ST
{
	W_S32 s32FeatSize;								///< [out]: 人脸特征大小
	W_S8  as8FeatData[2048];						///< [out]: 人脸特征值
}  __attribute__((packed))W_ST_MsgFeature;


typedef struct W_MsgFaceInfo_ST
{
	W_S32 s32SqlId;									///< 数据库主键
	W_S32 s32HasRemoteFaceId;						///< 是否有远程人脸ID, 没有的话由设备返回
    W_S8 as8RemoteFaceId[64];						///< 远程人脸ID
	W_S32 s32HasPersonInfo;							///< 是否有人员信息
    W_ST_MsgPersonInfo stPersonInfo;				///< 人员信息
	W_S32 s32PicCnt;								///< 人脸图片数量
    W_ST_MsgPicture stPicture[W_MAX_PICTURE_NUM];	///< 人脸图片, 最多W_MAX_PICTURE_NUM
	W_ST_MsgFeature *pstFeature;					///< [out]: 人脸特征
}  __attribute__((packed))W_ST_MsgFaceInfo;

typedef struct W_MsgFaceInfoList_ST
{
    W_U32 u32GroupId;								///< 人脸属组
    W_S8  as8GroupName[64];							///< [in]:  组名
    W_U32 u32StartIndex;							///< 开始位置
    W_U32 u32FaceCnt;								///< 人脸数量
    W_U32 u32TotalCnt;								///< 当前组人脸总量
    W_ST_MsgFaceInfo *pstFaceInfo;					///< 人脸信息列表
} __attribute__((packed))W_ST_MsgFaceInfoList;
typedef struct W_MsgFaceInfoReq_ST{
	W_U32  u32Result;								///< [out]: 接口执行结果
	W_U32  u32TotalLen;								///< [in]:  总数据长度
	W_ST_MsgFaceInfoList *pstFaceInfoList;			///< [in]:  人脸列表
} __attribute__((packed))W_ST_MsgFaceInfoReq;


typedef struct W_MsgFaceGroupInfo_ST
{
    W_U32 u32GroupId;								///< [in]:  组ID
    W_S8  as8GroupName[64];							///< [in]:  组名
    W_S8  as8Alias[64];								///< [in]:  别名
	W_S32 s32HasGroupName;							///< [in]:  是否有组名
	W_S32 s32HasAlias;								///< [in]:  是否有别名
	W_S32 s32Errno;									///< [out]: 人脸图片处理错误码
    W_S8  as8Msg[128];								///< [out]: 人脸图片处理结果描述
}  __attribute__((packed))W_ST_MsgFaceGroup;
typedef struct W_MsgFaceGroupList_ST
{
    W_S32 s32GroupCnt;								///< 组数量
    W_ST_MsgFaceGroup *pstGroup;					///< 组信息列表
} __attribute__((packed))W_ST_MsgFaceGroupList;
typedef struct W_MsgFaceGroupReq_ST {
	W_U32  u32Result;								///< [out]: 接口执行结果
	W_U32  u32TotalLen;								///< [in]:  总数据长度
	W_ST_MsgFaceGroupList *pstGroupList;			///< [in]:  人脸列表
} __attribute__((packed))W_ST_MsgFaceGroupReq;

typedef struct W_MsgFaceSearchReq_ST {
	W_U32  u32Result;								///< [out]: 接口执行结果
	W_U32  u32TotalLen;								///< [in]:  总数据长度
	W_ST_MsgFeature stFeature;						///< [in]:  特征
	W_ST_MsgData *pstData;						///< [out]: 返回结果
} __attribute__((packed))W_ST_MsgFaceSearchReq;

#define W_MSG_IPC_SS_ADD_FACE_TO_GROUP_REQ				W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 300)
#define W_MSG_IPC_SS_ADD_FACE_TO_GROUP_ACK				W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 301)
#define W_MSG_IPC_SS_DEL_FACE_FROM_GROUP_REQ			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 302)
#define W_MSG_IPC_SS_DEL_FACE_FROM_GROUP_ACK			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 303)
#define W_MSG_IPC_SS_UPDATE_FACE_TO_GROUP_REQ			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 304)
#define W_MSG_IPC_SS_UPDATE_FACE_TO_GROUP_ACK			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 305)
#define W_MSG_IPC_SS_QUERY_FACELIST_REQ					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 306)
#define W_MSG_IPC_SS_QUERY_FACELIST_ACK					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 307)
#define W_MSG_IPC_SS_SERACH_FEATURE_REQ					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 308)
#define W_MSG_IPC_SS_SERACH_FEATURE_ACK					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 309)



#define W_MSG_IPC_SS_CREATE_GROUP_REQ					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 310)
#define W_MSG_IPC_SS_CREATE_GROUP_ACK					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 311)
#define W_MSG_IPC_SS_UPDATE_GROUP_REQ					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 312)
#define W_MSG_IPC_SS_UPDATE_GROUP_ACK					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 313)
#define W_MSG_IPC_SS_DELETE_GROUP_REQ					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 314)
#define W_MSG_IPC_SS_DELETE_GROUP_ACK					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 315)
#define W_MSG_IPC_SS_QUERY_GROUP_REQ					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 316)
#define W_MSG_IPC_SS_QUERY_GROUP_ACK					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 317)




typedef struct W_MsgFaceParam_ST {
	W_U16 u16DetectSize;							///<检测尺寸[40, 540]
	W_U16 u16DetectSizeMax;                         ///<检测尺寸上限[u16DetectSize, 540]
	W_U8  u8SnapMode;								///<抓拍模式,0:连续抓拍，1:最佳人脸
	W_U16 u16SnapFPS;								///<抓拍间隔,30-180
	W_U8  u8SnapType;								///<抓拍类型,0:人脸，1：头肩，2：全身，3：头肩+全身
	W_S32 s32DetectYaw;								///<偏航角度, 取值范围：[0, 180]
	W_S32 s32DetectRoll;							///<翻滚角度, 取值范围：[0, 180]
	W_S32 s32DetectPitch;							///<俯仰角度, 取值范围：[0, 90]
	W_S32 s32DetectBlur;							///<模糊度取值范围：[0, 100], 0最清晰, 100最模糊
	W_U8  u8FirstSnap;								///<首帧即抓
	W_U8  u8EncProfile;								///<图像编码质量 0-高, 1-中, 2-低
	W_FLOAT fScale;									///<人脸图像外扩系数, 取值范围： [1.0, 2.0]
	W_FLOAT fCompareScore;							///<比对评分, 取值范围： [0, 100]
	W_S32 s32AreaNum;								///<检测区域数量
	W_ST_MsgDFAreaRect stAreas[W_MSGIPC_MAX_FDAREA_NUM];	///<检测区域(x,y,w,h)
} __attribute__((packed))W_ST_MsgFaceParam;

typedef struct W_MsgFaceParamReq_ST {
	W_U32  u32Result;								///< [out]: 接口执行结果
	W_U32  u32TotalLen;								///< [in]:  总数据长度
	W_ST_MsgFaceParam *pstFaceParam;				///< [in]:  人脸参数
} __attribute__((packed))W_ST_MsgFaceParamReq;


#define W_MAX_LAN_ADDR_NUM	(30)
/**
* @brief	局域网地址列表
*/
typedef struct W_LANAddr_ST {
    W_S8 as8IPv4[20];						///< IPv4地址
    W_S8 as8MAC[20];						///< MAC地址
    W_BOOL bOnline;							///< 是否在线
} W_ST_LANAddr;

typedef struct W_MsgShareLib_ST {
	W_S8  as8GroupId[64];							///< 组号
	W_U32 u32LANCnt;								///< 局域网地址列表数量
	W_ST_LANAddr stLANList[W_MAX_LAN_ADDR_NUM];		///< 局域网地址列表
} __attribute__((packed))W_ST_MsgShareLib;

typedef struct W_MsgShareLibReq_ST {
	W_U32  u32Result;								///< [out]: 接口执行结果
	W_U32  u32TotalLen;								///< [in]:  总数据长度
	W_ST_MsgShareLib stShareLib;					///< [in]:  共享库
} __attribute__((packed))W_ST_MsgShareLibReq;

#define W_MSG_IPC_SS_GET_FACEPARAM_REQ					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 320)
#define W_MSG_IPC_SS_GET_FACEPARAM_ACK					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 321)
#define W_MSG_IPC_SS_SET_FACEPARAM_REQ					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 322)
#define W_MSG_IPC_SS_SET_FACEPARAM_ACK					W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 323)

#define W_MSG_IPC_SS_SET_SHARE_LIB_REQ            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 324)
#define W_MSG_IPC_SS_SET_SHARE_LIB_ACK            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 325)
#define W_MSG_IPC_SS_GET_SHARE_LIB_REQ            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 326)
#define W_MSG_IPC_SS_GET_SHARE_LIB_ACK            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 327)




typedef struct W_MsgMODetectTime_ST {
    W_S8 as8StartTime[32];
    W_S8 as8EndTime[32];
}__attribute__((packed))W_ST_MsgMODetectTime;
/**
* @brief	移动物体检测参数
*/
typedef struct W_MsgMODetectParam_ST {
	W_BOOL bEnable;									///<开关
	W_S32 s32DetectType;                         	///<检测物体类型, 取值范围supportTypeList的下标范围
    W_S32 s32UploadFreq;
    W_FLOAT confThreshold;
    W_S8 as8UploadUrl[256];							///<检测物体结果上报url
	W_S32 s32SupportNum;                            ///<[只读] 检测物体类型支持数量
    W_S32 as32SupportTypeList[32];					///<[只读] 检测物体类型支持列表, [1,0,0...] 下标0：老鼠, 1：...; 值0：不支持, 1：支持
	W_S32 s32TimeNum;								///<检测任务执行时间段数量
	W_ST_MsgMODetectTime stDetectTimeList[5];		///<检测任务执行时间段列表, 最多支持5个
	W_S32 s32AreaNum;								///<检测区域数量
	W_ST_MsgDFAreaRect stAreas[W_MSGIPC_MAX_FDAREA_NUM];	///<检测区域(x,y,w,h), 最多支持5个
	W_S32 s32QuadAreaNum;
	W_ST_MsgDAreaQuad stQuadAreas[W_MSGIPC_MAX_FDAREA_NUM];
} __attribute__((packed))W_ST_MsgMODetectParam;

typedef struct W_MsgMODetectParamReq_ST {
	W_U32  u32Result;								///< [out]: 接口执行结果
	W_U32  u32TotalLen;								///< [in]:  总数据长度
	W_ST_MsgMODetectParam stMODetectParam;		///< [in]:  移动物体检测参数
} __attribute__((packed))W_ST_MsgMODetectParamReq;

#define W_MSG_IPC_SS_SET_MODETECT_REQ            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 328)
#define W_MSG_IPC_SS_SET_MODETECT_ACK            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 329)
#define W_MSG_IPC_SS_GET_MODETECT_REQ            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 330)
#define W_MSG_IPC_SS_GET_MODETECT_ACK            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 331)

/**
* @brief	店员修正规则
*/
typedef struct W_MsgClerkCorrectParam_ST {
	W_BOOL bEnable;									///<开关
	W_U32  u32ClerkRecoTimes;                       ///<去重时间内识别N次将<强制店员>
} __attribute__((packed))W_ST_MsgClerkCorrectParam;

typedef struct W_MsgClerkCorrectParamReq_ST {
	W_U32  u32Result;								///< [out]: 接口执行结果
	W_U32  u32TotalLen;								///< [in]:  总数据长度
	W_ST_MsgClerkCorrectParam stClerkCorrectParam;	///< [in]:  店员修正规则
} __attribute__((packed))W_ST_MsgClerkCorrectParamReq;

typedef struct W_MsgResetCorrectClerkReq_ST {
	W_U32  u32Result;								///< [out]: 接口执行结果
	W_U32  u32TotalLen;								///< [in]:  总数据长度
} __attribute__((packed))W_ST_MsgResetCorrectClerkReq;

#define W_MSG_IPC_SS_SET_CLERKCORRECTRULE_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 332)
#define W_MSG_IPC_SS_SET_CLERKCORRECTRULE_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 333)
#define W_MSG_IPC_SS_GET_CLERKCORRECTRULE_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 334)
#define W_MSG_IPC_SS_GET_CLERKCORRECTRULE_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 335)
#define W_MSG_IPC_SS_GET_RESETCORRECTCLERK_REQ           W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 336)
#define W_MSG_IPC_SS_GET_RESETCORRECTCLERK_ACK           W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 337)

typedef struct
{
    W_FLOAT f32X;
    W_FLOAT f32Y;
}__attribute__((packed))W_ST_TFPoint;

typedef struct
{
    W_S32 l32FPointNum;
    W_ST_TFPoint atFPoint[16];
}__attribute__((packed))W_ST_TFLine;

/**
* @brief	客流检测参数
*/
typedef struct W_MsgPflowParam_ST {
    W_BOOL bEnable;			     // <开关
    W_S32  s32DetectType;        // <检测类型 0:pflow 1:hot 2:pflow and hot
    W_S8   acPflowUpUrl[256];	 // <客流结果上报url
    W_S8   acHfileUpUrl[256];	 // <热点区域数据上报url
    W_S8   acZfileUpUrl[256];	 // <热点图像数据上报url
    W_S32  inDirection;          //进入方向，0：A至B为进入，B至A为离开；1：B至A为进入，A至B为离开；默认为0
    W_ST_TFLine stLineA;         //计数线A，端点坐标在[0.0, 1.0]范围内
    W_ST_TFLine stLineB;         //计数线A，端点坐标在[0.0, 1.0]范围内
    W_S32 detectHeight;          //相机架设高度，范围[2800, 5000]，默认为3000mm
    W_S32 detSensitivity;        //检测灵敏度，在[0, 4]范围内，0为高灵敏度，4为低灵敏度，默认为2
} __attribute__((packed))W_ST_MsgPflowParam;

typedef struct W_MsgPflowParamReq_ST {
	W_U32  u32Result;								// < [out]: 接口执行结果
	W_U32  u32TotalLen;								// < [in]:  总数据长度
	W_ST_MsgPflowParam stPflowParam;		        // < [in]:  pflow params
} __attribute__((packed))W_ST_MsgPflowParamReq;


typedef struct W_MsgHotSpotParamReq_ST {
	W_U32  u32Result;								// < [out]: 接口执行结果
	W_U32  u32TotalLen;								// < [in]:  总数据长度
	W_S32  setHotFlag;
} __attribute__((packed))W_ST_MsgHotSpotParamReq;

#define W_MSG_IPC_SS_SET_PFLOW_REQ                      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 338)
#define W_MSG_IPC_SS_SET_PFLOW_ACK                      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 339)
#define W_MSG_IPC_SS_GET_PFLOW_REQ                      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 340)
#define W_MSG_IPC_SS_GET_PFLOW_ACK                      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 341)
#define W_MSG_IPC_SS_SET_HOTSPOT_REQ                    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 342)
#define W_MSG_IPC_SS_SET_HOTSPOT_ACK                    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 343)

#define W_MSGIPC_MAX_ALGO_NUM (10)
typedef struct W_MsgSupportAlgo_ST {
	W_S32 s32AlgoType;
	W_S8  as8AlgoName[64];
	W_S8  as8BaseVersion[32];
} __attribute__((packed))W_ST_MsgSupportAlgo;

typedef struct W_MsgAlgoRule_ST {
	W_BOOL bEnable;					///<开关
	W_S32 s32DetectType;                         	///<检测物体类型, 取值范围supportTypeList的下标范围
	W_S32 s32UploadFreq;							///<上报频率
	W_S8 as8UploadUrl[256];							///<检测物体结果上报url
	W_S32 s32TimeNum;								///<检测任务执行时间段数量
	W_ST_MsgMODetectTime stDetectTimeList[5];		///<检测任务执行时间段列表, 最多支持5个
	W_S32 s32QuadAreaNum;							///<检测区域数量
	W_ST_MsgDAreaQuad stQuadAreas[W_MSGIPC_MAX_FDAREA_NUM]; ///<检测区域任意四边形 最多支持5个
} __attribute__((packed))W_ST_MsgAlgoRule;

typedef struct W_MsgAlgo_ST {
	W_S32 s32AlgoType;				///<算法类型
	W_S8  as8AlgoName[64];			///<算法名称
	W_S8  as8AlgoVersion[64];		///<算法版本
	W_S8  as8AlgoModel[256];		///<算法模型
	W_ST_MsgAlgoRule stRule;		///<算法规则
} __attribute__((packed))W_ST_MsgAlgo;
/**
* @brief	算法列表
*/
typedef struct W_MsgAlgoList_ST {
	W_S32 s32AlgoNum;								///<算法数量
	W_ST_MsgAlgo stAlgos[W_MSGIPC_MAX_ALGO_NUM];	///<算法数组
	W_S32 s32SupportAlgoNum;						///<支持算法数量
	W_ST_MsgSupportAlgo stSupportAlgos[W_MSGIPC_MAX_ALGO_NUM];	///<支持算法数组
} __attribute__((packed))W_ST_MsgAlgoList;

typedef struct W_MsgAlgoListReq_ST {
	W_U32  u32Result;								///< [out]: 接口执行结果
	W_U32  u32TotalLen;								///< [in]:  总数据长度
	W_ST_MsgAlgoList stAlgoList;					///< [in]:  算法列表
} __attribute__((packed))W_ST_MsgAlgoListReq;

#define W_MSG_IPC_SS_SET_ALGO_LIST_REQ            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 344)
#define W_MSG_IPC_SS_SET_ALGO_LIST_ACK            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 345)
#define W_MSG_IPC_SS_GET_ALGO_LIST_REQ            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 346)
#define W_MSG_IPC_SS_GET_ALGO_LIST_ACK            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 347)

typedef struct W_MsgAlgoRuleList_ST {
	W_S32 s32AlgoNum;									///<算法数量
	W_ST_MsgAlgo stAlgos[W_MSGIPC_MAX_ALGO_NUM];	///<算法数组
} __attribute__((packed))W_ST_MsgAlgoRuleList;

typedef struct W_MsgAlgoRuleReq_ST {
	W_U32  u32Result;								///< [out]: 接口执行结果
	W_U32  u32TotalLen;								///< [in]:  总数据长度
	W_ST_MsgAlgoRuleList stAlgoRuleList;			///< [in]:  算法规则列表
} __attribute__((packed))W_ST_MsgAlgoRuleReq;

#define W_MSG_IPC_SS_SET_ALGO_RULE_REQ            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 348)
#define W_MSG_IPC_SS_SET_ALGO_RULE_ACK            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 349)
#define W_MSG_IPC_SS_GET_ALGO_RULE_REQ            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 350)
#define W_MSG_IPC_SS_GET_ALGO_RULE_ACK            		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 351)


typedef struct W_MsgPass_ST {
    W_BOOL bEnable;
    W_S32  s32Direction;
    W_FLOAT f32PassTopX;
    W_FLOAT f32PassTopY;
    W_FLOAT f32PassBottX;
    W_FLOAT f32PassBottY;
} __attribute__((packed))W_ST_MsgPass;

typedef struct W_MsgPflowPass_ST {
	W_S32 s32PassNum;
	W_ST_MsgPass stPass[5];
} __attribute__((packed))W_ST_MsgPflowPass;

typedef struct W_MsgPflowPassReq_ST {
    W_U32  u32Result;
    W_U32  u32TotalLen;
    W_ST_MsgPflowPass stPflowPass;
} __attribute__((packed))W_ST_MsgPflowPassReq;

#define W_MSG_IPC_SS_SET_PFLOW_PASS_REQ                 W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 352)
#define W_MSG_IPC_SS_SET_PFLOW_PASS_ACK                 W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 353)
#define W_MSG_IPC_SS_GET_PFLOW_PASS_REQ                 W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 354)
#define W_MSG_IPC_SS_GET_PFLOW_PASS_ACK                 W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 355)


#define W_MAX_ALGO_CNF_NUM  (8)
typedef struct W_AlgoInfo_ST {
    W_S8 acAlgoName[32];
    W_S8 acAlgoVersion[64];
} __attribute__((packed))W_ST_AlgoInfo;

typedef struct W_AlgoCapabilite_ST {
    W_S32 algoNum;
    W_ST_AlgoInfo stAlgoInfo[64];
} __attribute__((packed))W_ST_AlgoCapabilite;

typedef struct W_MsgAlgoCapabilite_ST {
    W_U32  u32Result;
    W_U32  u32TotalLen;
    W_ST_AlgoCapabilite stAlgoCapa;
} __attribute__((packed))W_ST_MsgAlgoCapabiliteReq;

typedef struct W_AlgoDetTime_ST
{
    W_S8  acStartTime[32];
    W_S8  acEndTime[32];
} __attribute__((packed))W_ST_AlgoDetTime;

typedef struct W_AlgoActivInfo_ST
{
    W_S8  acAlgoName[32];
    W_S8  acModelVer[32];
    W_S32 numOfSupport;
    W_S64 usefulLife;
    W_S8  acModelUrl[256];
    W_S32 numDetTime;
    W_ST_AlgoDetTime stDetTime[8];
} __attribute__((packed))W_ST_AlgoActivInfo;

typedef struct W_AlgoActivate_ST
{
    W_S32 algoActivNum;
    W_ST_AlgoActivInfo stActivInfo[W_MAX_ALGO_CNF_NUM];
} __attribute__((packed))W_ST_AlgoActivate;

typedef struct W_MsgAlgoActiv_ST {
    W_U32  u32Result;
    W_U32  u32TotalLen;
    W_ST_AlgoActivate stAlgoActiv;
} __attribute__((packed))W_ST_MsgAlgoActivateReq;

typedef struct W_AlgoDetArea_ST
{
    W_S8 as8Name[128];
    W_S32 s32Index;
    W_S32 direction;
    W_S8 as8Extension[128];
    W_DOUBLE  pointAX;
    W_DOUBLE  pointAY;
    W_DOUBLE  pointBX;
    W_DOUBLE  pointBY;
    W_DOUBLE  pointCX;
    W_DOUBLE  pointCY;
    W_DOUBLE  pointDX;
    W_DOUBLE  pointDY;
} __attribute__((packed))W_ST_AlgoDetArea;

typedef struct W_AlgoDetLine_ST
{
    W_S32 direction;
    W_DOUBLE  lineAX;
    W_DOUBLE  lineAY;
    W_DOUBLE  lineBX;
    W_DOUBLE  lineBY;
} __attribute__((packed))W_ST_AlgoDetLine;

typedef struct W_AlgoMultiLabel_ST
{
	W_S8 acLabelName[32];
	W_S32 status;
} __attribute__((packed))W_ST_AlgoMultiLabel;

#define MULTILABELNUM 5
typedef struct W_AlgoCnfInfo_ST
{
    W_S8  acChnMac[32];
    W_S32 chnId;
    W_S32 enable;
    W_S32 snapEnable;
    W_S32 runDeviceId;
    W_S32 width;
    W_S32 height;
    W_S8 acAlgoName[64];
    W_S8 as8AlgoVersion[32];
    W_S32 s32QueueTime;
    W_FLOAT confThreshold;
    W_S64 firstTimeStamp;
    W_S32 numDetTime;
    W_ST_AlgoDetTime stDetTime[8];
    W_S32 numDetArea;
    W_ST_AlgoDetArea stAera[8];
    W_S32 numShieldArea;
    W_ST_AlgoDetArea stShieldAera[8];
    W_S32 numDetLine;
    W_ST_AlgoDetLine stLine[4];
    W_S8  acHotZoomCnfUrl[256];
    W_S32 inFailedNum;
    W_S32 outFailedNum;
    W_S32 passFailedNum;
    W_S32 uploadType;
    W_S32 uploadDataType;
    W_S32 uploadFreq;
    W_FLOAT upSensitivity;
    W_S8  acUploadUrl[256];
    W_S8  acSnapUpUrl[256];
    W_S8  acHotHfileUpUrl[256];
    W_S8  acHotZfileUpUrl[256];
	W_ST_AlgoMultiLabel stMultiLabel[MULTILABELNUM];
    W_S32 s32OssUpEnable;
    W_S8 as8OssStorageType[32];
    W_S8 as8OssUploadUrl[256];
} __attribute__((packed))W_ST_AlgoCnfInfo;

typedef struct W_AlgoConfig_ST
{
    W_S8  acAiStatusUpUrl[256];
    W_S32 algoCnfNum;
    W_ST_AlgoCnfInfo stCnfInfo[W_MAX_ALGO_CNF_NUM];
    W_S32 s32DrawEnable;
    W_S32 s32DrawAera;
    W_S32 s32OssUpEnable;
    W_S8 as8OssStorageType[32];
    W_S8 as8OssUploadUrl[256];
    W_S32 s32ThirdUpEnable;
    W_S8 as8ThirdUploadUrl[256];
    W_S8 as8PublicKey[1024];
    W_S8 as8DevMac[16];
    W_S32 s32SetHotSpotFlag;
    W_S8 as8HfilePath[256];
    W_S8 as8HfileBkPath[256];
    W_S8 as8ZfilePath[256];
    W_S8 as8ZfileBkPath[256];
} __attribute__((packed))W_ST_AlgoConfig;

typedef struct W_MsgAlgoConfig_ST {
    W_U32  u32Result;
    W_U32  u32TotalLen;
    W_ST_AlgoConfig stAlgoCnf;
} __attribute__((packed))W_ST_MsgAlgoConfigReq;

typedef struct W_DelAlgoCnfInfo_ST
{
    W_S32 chnId;
    W_S8  acAlgoName[32];
} __attribute__((packed))W_ST_DelAlgoCnfInfo;

typedef struct W_DelAlgoCnf_ST
{
    W_S32 DelCnfNum;
    W_ST_DelAlgoCnfInfo stDelCnf[W_MAX_ALGO_CNF_NUM];
} __attribute__((packed))W_ST_DelAlgoCnf;

typedef struct W_MsgDelAlgoCnf_ST {
    W_U32  u32Result;
    W_U32  u32TotalLen;
    W_ST_DelAlgoCnf stDelAlgoCnf;
} __attribute__((packed))W_ST_MsgDelAlgoCnfReq;

typedef struct W_DetectPeriod_ST
{
    W_S8 acStartPeriod[8];
    W_S8 acEndPeriod[8];
} __attribute__((packed))W_ST_DetectPeriod;

typedef struct W_DetectWeek_ST
{
    W_S32 week;                     /* 周天数,1-7表示周一到周日8表示每天 */
    W_S32 numOfPeriods;
    W_ST_DetectPeriod period[4];
} __attribute__((packed))W_ST_DetectWeek;

typedef struct W_DetectTimeCfg_ST
{
    W_S8 acStartDate[10];
    W_S8 acEndDate[10];
    W_S32 numOfWeek;
    W_ST_DetectWeek weeks[8];
} __attribute__((packed))W_ST_DetectTime_Cfg;

typedef struct W_IPCMoveCnf_ST{
	W_S32 s32DetectEnable;
	W_S32 uploadFreq;
	W_ST_DetectTime_Cfg stDetTime;
	W_FLOAT upSensitivity;
	W_S8  acUploadUrl[256];
    W_S8  acOssUploadUrl[256];
	W_S8  as8PicPath[256];
	W_S32 s32Width;
	W_S32 s32Height;
} __attribute__((packed))W_ST_IPCMoveCnf;

typedef struct W_MsgIPCMoveCnf_ST {
    W_U32  u32Result;
    W_U32  u32TotalLen;
    W_ST_IPCMoveCnf stIPCMoveCnf;
} __attribute__((packed))W_ST_MsgIPCMoveCnfReq;

typedef struct W_WebSvrPort_ST
{
    W_S8  webSvrIp[32];
    W_U32 webSvrPort;
    W_S8  webEventUrl[128];
} __attribute__((packed))W_ST_WebSvrPort;

typedef struct W_MsgWebSvrPort_ST {
    W_U32  u32Result;
    W_U32  u32TotalLen;
    W_ST_WebSvrPort stSvrPort;
} __attribute__((packed))W_ST_MsgWebSvrPortReq;

typedef struct W_AlgoStdPic_ST
{
    W_S8  as8AlgoName[64];
    W_S8  as8StdFileName[128];
} __attribute__((packed))W_ST_AlgoStdPic;

typedef struct W_MsgAlgoStdPic_ST {
    W_U32  u32Result;
    W_U32  u32TotalLen;
    W_ST_AlgoStdPic AlgoStdPic;
} __attribute__((packed))W_ST_MsgAlgoStdPicReq;

#define W_MSG_IPC_SS_GET_ALGO_CAPA_REQ                 W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 356)
#define W_MSG_IPC_SS_GET_ALGO_CAPA_ACK                 W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 357)
#define W_MSG_IPC_SS_SET_ALGO_ACTIVATE_REQ             W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 358)
#define W_MSG_IPC_SS_SET_ALGO_ACTIVATE_ACK             W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 359)
#define W_MSG_IPC_SS_GET_ALGO_ACTIVATE_REQ             W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 360)
#define W_MSG_IPC_SS_GET_ALGO_ACTIVATE_ACK             W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 361)
#define W_MSG_IPC_SS_SET_ALGO_CONFIG_REQ               W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 362)
#define W_MSG_IPC_SS_SET_ALGO_CONFIG_ACK               W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 363)
#define W_MSG_IPC_SS_GET_ALGO_CONFIG_REQ               W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 364)
#define W_MSG_IPC_SS_GET_ALGO_CONFIG_ACK               W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 365)
#define W_MSG_IPC_SS_DEL_ALGO_CONFIG_REQ               W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 366)
#define W_MSG_IPC_SS_DEL_ALGO_CONFIG_ACK               W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 367)
#define W_MSG_IPC_SS_GET_WEB_SVR_PORT_REQ              W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 368)
#define W_MSG_IPC_SS_GET_WEB_SVR_PORT_ACK              W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 369)

#define W_MSG_IPC_SS_SET_PFLOW_HOTSPOTS_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 370)
#define W_MSG_IPC_SS_SET_PFLOW_HOTSPOTS_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 371)
#define W_MSG_IPC_SS_GET_PFLOW_HOTSPOTS_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 372)
#define W_MSG_IPC_SS_GET_PFLOW_HOTSPOTS_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 373)
#define W_MSG_IPC_SS_DEL_PFLOW_HOTSPOTS_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 374)
#define W_MSG_IPC_SS_DEL_PFLOW_HOTSPOTS_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 375)

#define W_MSG_IPC_SS_GET_AREAOSD_STATUS_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 376)
#define W_MSG_IPC_SS_GET_AREAOSD_STATUS_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 377)
#define W_MSG_IPC_SS_SET_AREAOSD_STATUS_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 378)
#define W_MSG_IPC_SS_SET_AREAOSD_STATUS_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 379)

#define W_MSG_IPC_SS_GET_PFLOW_CHECK_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 380)
#define W_MSG_IPC_SS_GET_PFLOW_CHECK_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 381)
#define W_MSG_IPC_SS_SET_PFLOW_CHECK_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 382)
#define W_MSG_IPC_SS_SET_PFLOW_CHECK_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 383)

#define W_VMD_REG_NUM (5)
typedef struct __W_RECT_S
{
    W_U32 u32X;
    W_U32 u32Y;
    W_U32 u32Width;
    W_U32 u32Height;
} W_RECT_S;

typedef struct __W_TIME_SEG_S
{
    W_U8 u8Open;
    W_U32 u32BeginSec;
    W_U32 u32EndSec;
}W_TIME_SEG_S;

typedef struct __W_DEV_MD_CFG_S
{
    W_U8 u8Enable;
    W_U8 u8Level;
    W_U8 u8AlarmKeepTime;
    W_U32 u32RectNum;
    W_RECT_S struRect[W_VMD_REG_NUM];
    W_TIME_SEG_S struSeg;
	W_S8 as8ActiveCells[128];
}W_DEV_MD_CFG_S;
#define W_MSG_IPC_SS_GET_ALARM_CFG_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 384)
#define W_MSG_IPC_SS_GET_ALARM_CFG_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 385)
#define W_MSG_IPC_SS_SET_ALARM_CFG_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 386)
#define W_MSG_IPC_SS_SET_ALARM_CFG_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 387)

#define W_MSG_IPC_SS_GET_PFLOW_MULTICAM_CFG_REQ       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 388)
#define W_MSG_IPC_SS_GET_PFLOW_MULTICAM_CFG_ACK       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 389)
#define W_MSG_IPC_SS_SET_PFLOW_MULTICAM_CFG_REQ       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 390)
#define W_MSG_IPC_SS_SET_PFLOW_MULTICAM_CFG_ACK       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 391)

#define W_MSG_IPC_SS_GET_PFLOW_REID_CFG_REQ       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 392)
#define W_MSG_IPC_SS_GET_PFLOW_REID_CFG_ACK       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 393)
#define W_MSG_IPC_SS_SET_PFLOW_REID_CFG_REQ       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 394)
#define W_MSG_IPC_SS_SET_PFLOW_REID_CFG_ACK       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 395)

#define W_MSG_IPC_SS_GET_ALGO_TYPE_REQ       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 396)
#define W_MSG_IPC_SS_GET_ALGO_TYPE_ACK       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 397)
#define W_MSG_IPC_SS_SET_ALGO_TYPE_REQ       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 398)
#define W_MSG_IPC_SS_SET_ALGO_TYPE_ACK       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 399)

#define W_MSG_IPC_SS_GET_IPCMOVE_CONFIG_REQ      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 400)
#define W_MSG_IPC_SS_GET_IPCMOVE_CONFIG_ACK      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 401)
#define W_MSG_IPC_SS_SET_IPCMOVE_CONFIG_REQ      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 402)
#define W_MSG_IPC_SS_SET_IPCMOVE_CONFIG_ACK      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 403)

#define W_MSG_IPC_SS_GET_DAYNIGHT_CFG_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 404)
#define W_MSG_IPC_SS_GET_DAYNIGHT_CFG_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 405)
#define W_MSG_IPC_SS_SET_DAYNIGHT_CFG_REQ            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 406)
#define W_MSG_IPC_SS_SET_DAYNIGHT_CFG_ACK            W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 407)

#define W_MSG_IPC_SS_GET_PFLOWHOT_ENABLE_REQ      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 408)
#define W_MSG_IPC_SS_GET_PFLOWHOT_ENABLE_ACK      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 409)
#define W_MSG_IPC_SS_SET_PFLOWHOT_ENABLE_REQ      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 410)
#define W_MSG_IPC_SS_SET_PFLOWHOT_ENABLE_ACK      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 411)

#define W_MSG_IPC_SS_SET_ALGO_STDPIC_REQ      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 412)
#define W_MSG_IPC_SS_SET_ALGO_STDPIC_ACK      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 413)

#define W_MSG_IPC_SS_GET_MULTILABEL_CFG_REQ      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 414)
#define W_MSG_IPC_SS_GET_MULTILABEL_CFG_ACK      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 415)
#define W_MSG_IPC_SS_SET_MULTILABEL_CFG_REQ      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 416)
#define W_MSG_IPC_SS_SET_MULTILABEL_CFG_ACK      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 417)

#define W_MSG_IPC_SS_GET_CLOTHES_DETECT_REQ      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 418)
#define W_MSG_IPC_SS_GET_CLOTHES_DETECT_ACK      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 419)
#define W_MSG_IPC_SS_SET_CLOTHES_DETECT_REQ      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 420)
#define W_MSG_IPC_SS_SET_CLOTHES_DETECT_ACK      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 421)

#define W_MSG_IPC_SS_GET_MUTLIDEV_PASSLINE_REQ      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 422)
#define W_MSG_IPC_SS_GET_MUTLIDEV_PASSLINE_ACK      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 423)
#define W_MSG_IPC_SS_SET_MUTLIDEV_PASSLINE_REQ      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 424)
#define W_MSG_IPC_SS_SET_MUTLIDEV_PASSLINE_ACK      W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_STREAM_SERVER, W_MSG_TYPE_APP, 425)

/*
******************************
*  w_ipc_appwtd msg interface
******************************
*/
typedef W_ST_MsgIPCSSCommonACK W_ST_MsgIPCAWDCommonACK;
typedef W_ST_MsgIPCSSCommonCfgReq W_ST_MsgIPCAWDCommonCfgReq;
typedef W_ST_MsgIPCSSCommonCfgACK W_ST_MsgIPCAWDCommonCfgACK;

typedef struct W_MsgSystemCmd_ST {
	W_U32 	u32CmdNum;									///<命令数量
	W_S8 	as8Cmds[10][256];							///<命令集合
} __attribute__((packed))W_ST_MsgSystemCmd;

typedef struct W_MsgSystemCmdReq_ST {
	W_U32  u32Result;								///< [out]: 接口执行结果
	W_U32  u32TotalLen;								///< [in]:  总数据长度
	W_ST_MsgSystemCmd stSystemCmd;					///< [in]:  系统命令
} __attribute__((packed))W_ST_MsgSystemCmdReq;

#define W_MSG_IPC_AWD_REBOOT_REQ       			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_APPWTD, W_MSG_TYPE_APP, 1)
#define W_MSG_IPC_AWD_REBOOT_ACK       			W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_APPWTD, W_MSG_TYPE_APP, 2)
#define W_MSG_IPC_AWD_SYSTEM_CMD_REQ       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_APPWTD, W_MSG_TYPE_APP, 3)
#define W_MSG_IPC_AWD_SYSTEM_CMD_ACK       		W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_APPWTD, W_MSG_TYPE_APP, 4)




/*
******************************
*  w_ipc_ptz msg interface
******************************
*/

typedef W_ST_MsgIPCSSCommonACK W_ST_MsgIPCPTZCommonACK;
typedef W_ST_MsgIPCSSCommonCfgReq W_ST_MsgIPCPTZCommonCfgReq;
typedef W_ST_MsgIPCSSCommonCfgACK W_ST_MsgIPCPTZCommonCfgACK;

typedef struct W_MsgIPCPTZCfg_ST{
	W_S32 s32Direction;
	W_S32 s32Step;
} __attribute__((packed))W_ST_MsgIPCPTZCfg;

typedef struct W_MsgIPCPTZCfgReq_ST{
	W_ST_MsgIPCPTZCfg stCfg;
} __attribute__((packed))W_ST_MsgIPCPTZCfgReq;


#define W_MSG_IPC_PTZ_ZOOM_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_PTZ, W_MSG_TYPE_APP, 1)
#define W_MSG_IPC_PTZ_ZOOM_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_PTZ, W_MSG_TYPE_APP, 2)
#define W_MSG_IPC_PTZ_FOCUS_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_PTZ, W_MSG_TYPE_APP, 3)
#define W_MSG_IPC_PTZ_FOCUS_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_PTZ, W_MSG_TYPE_APP, 4)
#define W_MSG_IPC_PTZ_FZRESET_REQ       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_PTZ, W_MSG_TYPE_APP, 5)
#define W_MSG_IPC_PTZ_FZRESET_ACK       W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_PTZ, W_MSG_TYPE_APP, 6)
#define W_MSG_IPC_PTZ_AUTO_FOCUS_REQ    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_PTZ, W_MSG_TYPE_APP, 7)
#define W_MSG_IPC_PTZ_AUTO_FOCUS_ACK    W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_PTZ, W_MSG_TYPE_APP, 8)



/*
******************************
*  w_ipc_networking msg interface
******************************
*/
typedef W_ST_MsgIPCSSCommonACK W_ST_MsgIPCNWMCommonACK;
typedef W_ST_MsgIPCSSCommonCfgReq W_ST_MsgIPCNWMCommonCfgReq;
typedef W_ST_MsgIPCSSCommonCfgACK W_ST_MsgIPCNWMCommonCfgACK;

typedef struct W_MsgNWMWiFiConnCfg_ST{
	W_S8  as8SSID[64+1];							///<SSID
	W_S8  as8PSK[64+1];								///<PASSWORD
} __attribute__((packed))W_ST_MsgNWMWiFiConnCfg;

typedef struct W_MsgNWMWiFiConnCfgReq_ST{
	W_ST_MsgNWMWiFiConnCfg stCfg;
} __attribute__((packed))W_ST_MsgNWMWiFiConnCfgReq;

#define W_MSG_IPC_NWM_MODE_ETH 			(0)
#define W_MSG_IPC_NWM_MODE_WLAN_STA 	(1)
#define W_MSG_IPC_NWM_MODE_WLAN_AP 		(2)
#define W_MSG_IPC_NWM_STATE_WLAN_DISC 	(0)
#define W_MSG_IPC_NWM_STATE_WLAN_CONN 	(1)
typedef struct W_MsgNWMWiFiStatusResp_ST{
	W_U8 u8Result;
	W_S32 s32Mode;
	W_S32 s32State;
} __attribute__((packed))W_ST_MsgNWMWiFiStatusResp;

typedef struct W_MsgNWMIfNeedWifiResp_ST{
	W_U8 u8Result;
	W_S32 s32IsNeed;
} __attribute__((packed))W_ST_MsgNWMIfNeedWifiResp;

#define W_MSG_IPC_NWM_WIFI_CONNECT_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_NETWORKING, W_MSG_TYPE_APP, 1)
#define W_MSG_IPC_NWM_WIFI_CONNECT_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_NETWORKING, W_MSG_TYPE_APP, 2)

#define W_MSG_IPC_NWM_WIFI_STATUS_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_NETWORKING, W_MSG_TYPE_APP, 3)
#define W_MSG_IPC_NWM_WIFI_STATUS_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_NETWORKING, W_MSG_TYPE_APP, 4)

#define W_MSG_IPC_NWM_IS_NEED_WIFI_REQ       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_NETWORKING, W_MSG_TYPE_APP, 5)
#define W_MSG_IPC_NWM_IS_NEED_WIFI_ACK       	W_DEF_MSG(W_PRT_ID_IPC, W_IPC_APPID_NETWORKING, W_MSG_TYPE_APP, 6)


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* _W_MSG_TYPE_IPC_H_ */

