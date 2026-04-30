/**
* @file			w_fr_cfg.h
* @brief		人脸识别配置解析文件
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


#ifndef __W_SS_CFG_H__
#define __W_SS_CFG_H__

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

#include "w_type.h"
#include "w_msg_type_ipc.h"
// #include "mi_isp_datatype.h"
// #include "mi_isp_iq_datatype.h"

/* 
@brief ISP配置参数
*/

#define W_CFG_DEFAULT_ISP_INVALID_VALUE         (200)                               //正常范围[0~100], 且为无符号整数, 故取200作为一个默认标记值

/* 
@brief OSD配置参数
*/
#define W_MAX_RESOLUTION_NUM (3)
#define W_MAX_VENC_NUM 		(2)
#define W_MAX_SENSOR_NUM	(2)

/* 最多支持4个OSD */
#define W_MAX_OSD_NODE_NUM		(4)
#define W_MAX_OSD_NUM			W_MAX_OSD_NODE_NUM

#define	W_OSD_TIME    "time"
#define	W_OSD_IMAGE   "image"
#define	W_OSD_TEXT    "text"

#define W_MAX_LAN_ADDR_NUM	(30)

/**
* @brief	OSD配置
*/
typedef struct W_IPCSSOSDRGN_ST {
	W_BOOL isTream;
	W_S32  OSDIdx;
	W_BOOL enable;
	W_S32  positonX;
	W_S32  positonY;
	W_S32  width;
	W_S32  height;
	W_S32  fontSize;
	W_U8   cntType[16];
	W_U8   content[128];
	pthread_mutex_t stMutex;
}W_ST_IPCSSOSDRGN;

typedef struct W_IPCSSOSDConf_ST{
	W_S32 osdnum;
	W_ST_IPCSSOSDRGN osdRgn[W_MAX_OSD_NUM];
}W_ST_OSDCfg;

/**
* @brief	人脸检测参数(for FR5)
*/
typedef struct W_FaceDetect_ST {
	W_S32 	s32FaceMin;			///< 人脸最小尺寸[50, 500]
	W_FLOAT fRoll;				///< 翻滚角度[0, 180]
	W_FLOAT fYaw;				///< 偏航角度[0, 180]
	W_FLOAT fPitch;				///< 俯仰角度[0, 90]
	W_FLOAT fBlur;				///< 模糊度[0, 1.0]
} W_ST_FaceDetect;

/**
* @brief	人脸搜索参数(for FR5)
*/
typedef struct W_FaceSearch_ST {
	W_S8    as8SearchSrcDir[128];			///< 人脸库源目录
	W_S8    as8GroupDir[128];				///< 人脸库存放目录
	W_S8    as8DatabaseDir[128];			///< 人脸数据库存放目录
	W_S32   s32SearchMode;					///< 搜索模式
	W_S32   s32GroupFaceMin;				///< 入库人脸最小尺寸[50, 500]
	W_FLOAT fGroupRoll;						///< 入库人脸翻滚角度[0, 180]
	W_FLOAT fGroupYaw;						///< 入库人脸偏航角度[0, 180]
	W_FLOAT fGroupPitch;					///< 入库人脸俯仰角度[0, 90]
	W_FLOAT fGroupBlur;						///< 入库人脸模糊度[0, 1.0]
} W_ST_FaceSearch;

/**
* @brief	告警配置
*/
typedef struct W_AlarmCfg_ST {
	W_BOOL 	bEnable;					/* 是否开启 */
	W_BOOL 	bEnableOSD;					/* 是否开启OSD */
	W_DEV_MD_CFG_S stMdCfg;				/* 移动侦测 */
} W_ST_AlarmCfg;

/**
* @brief	人形配置
*/
typedef struct W_BodyCfg_ST {
	W_S8    as8BodyPath[256];				/* 实时人形数据存放路径 */
	W_S8    as8BodyBackupPath[256];			/* 备份人形数据存放路径 */
	W_S8	as8BaseUrl[128];				/* 获取上传接口的接口 */
	W_S8	as8BaseUrlKey[128];				/* 获取上传接口的key */
	W_S8	as8PostUri[128];				/* 上传接口uri */
	W_S8    as8PostDefaultUrl[256];		/* 默认上传地址 */
} W_ST_BodyCfg;


/**
* @brief	码率控制
*/
typedef enum W_RCType_EN{
    W_RC_CBR			= 0,
    W_RC_VBR          	= 1,
    W_RC_FIXQP          = 2,
} W_EN_RCType;

/**
* @brief	视频配置参数
*/
typedef struct W_VidEncCfg_ST {
	W_S32 s32EncType;				/* <视频编码类型 */
	W_S32 s32Width;					/* <视频宽度 */
	W_S32 s32Height;				/* <视频高度 */
	W_S32 s32FPS;					/* <帧率 */
	W_S32 s32Gop;					/* <I帧间隔 */
	W_S32 s32Bitrate;				/* <码率控制 */
	W_S32 s32BitrateControl;		/* <码流控制模式 */
	W_S32 s32H264Profile;			/* <H264 Profile */
	W_S32 s32H264MaxQP;				/* <H264最大QP值 */
	W_S32 s32H264MinQP;				/* <H264最小QP值 */
	W_S32 s32ResolutionNum;			/* <支持的分辨率个数 */
	W_S32 a2s32Resolution[W_MAX_RESOLUTION_NUM][2];	/* <支持的分辨率列表, 最多5个, [x][0]: width, [x][1]: height */
} W_ST_VidEncCfg;

/**
* @brief	音频配置参数
*/
typedef struct W_AudEncCfg_ST {
	W_S32 s32EncType;				///<音频编码类型
	W_S32 s32SampleRate;			///<音频采样率
	W_S32 s32InputVolume;			///<输入音量
	W_S32 s32OutputVolume;			///<输出音量
	W_BOOL bInputMuteOn;			///<输入静音开关
	W_BOOL bOutPutMuteOn;			///<输出静音开关
} W_ST_AudEncCfg;

/**
* @brief	sensor类型
*/
typedef enum W_SnsType_EN
{
    W_SNS_TYPE_IMX327_LVDS = 0,            	///<IMX327_LVDS
    W_SNS_TYPE_IMX327_MIPI_2L,            	///<IMX327_MIPI_2L
    W_SNS_TYPE_IMX327_MIPI_4L,           	///<IMX327_MIPI_4L
    W_SNS_TYPE_IMX347_MIPI_4L,              ///<IMX347_MIPI_4L
	W_SNS_TYPE_BUTT
} W_EN_SnsType;

/**
* @brief	图像参数(for FR5)
*/
typedef struct W_ISPCfg_ST {
	W_U8  u8VideoFormat;					///< 视频制式: 50-PAL(50HZ), 60-NTSC(60HZ)
	W_S32 s32SelectCfg;						///< 选择从配置文件读取sensor, lens类型
	W_S32 s32SnsCnt;						///< sensor数量
	W_S32 s32SnsType[W_MAX_SENSOR_NUM];		///< sensor型号, 0:IMX327_LVDS, 1:IMX327_MIPI_2L, 2:IMX327_MIPI_4L, 3:IMX347_MIPI_4L
	W_S32 s32LensType[W_MAX_SENSOR_NUM];	///< 镜头型号, 00-2.8MM, 01-4MM, 02-6MM, 03-8MM, 04-12MM, 05-16MM, 06-5005, 07-MF, 08-5011
	W_S32 s32WDRMode;						///< WDR开关: 0-关闭, 1-开启
	W_S32 s32WBMode;						///< 白平衡模式: 0->自动, 1->手动
	W_S32 s32WBRgain;						///< 红色偏移值
	W_S32 s32WBBgain;						///< 蓝色偏移值
	W_BOOL bFlip;							///< 翻转
	W_BOOL bMirror;							///< 镜像
	W_BOOL bLDC;							///< 畸变矫正
	W_S32 s32Scene;							///< 场景, 0:默认, 1:宽动态, 2:艳丽 //TODO,初始化时的处理
	W_S32 s32EvComp;						///< 曝光补偿

    W_S32  s32Brightness[80];  //范围0~100
    W_S32  s32Contrast[80];    //范围0~100
    W_S32  s32Saturation[80];  //范围0~127
    W_S32  s32Sharpness[80];   //范围0~1023
} W_ST_ISPCfg;

typedef struct W_DayNightCfg_ST {
	W_S32 s32SwitchMode;		///< 切换模式：0-自动，1-白天，2-黑夜，3-定时
	W_S32 s32LightMode;			///< 补光模式：0-关闭，1-红外，2-白光
	W_S32 s32Sensitivity;		///< 灵敏度, 0:低, 1:中, 2:高
	W_S8  as8BeginTime[16];		///< 开始时间
	W_S8  as8EndTime[16];		///< 结束时间
} W_ST_DayNightCfg;

typedef struct W_FRCfg_ST {
	W_ST_AlarmCfg stAlarmCfg;
	W_ST_BodyCfg stBodyCfg;
	W_ST_ISPCfg	stISPCfg;
	W_ST_DayNightCfg stDNCfg;
	W_S32 s32VidCnt;
	W_ST_VidEncCfg stVidEncCfg[W_MAX_VENC_NUM];
	W_ST_AudEncCfg stAudEncCfg;
	W_ST_OSDCfg stOSDCfg;
} W_ST_FRCfg;

/**
* @brief	解析客流配置
* @param	ps8CfgName 	    [in]  配置文件名称
* @param	pstBodyCfg 	    [out] 人形配置结构体
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgParseBody(const W_S8 *ps8CfgName, W_ST_BodyCfg *pstBodyCfg);

/**
* @brief	解析视频配置
* @param	ps8CfgName		[in]  配置文件名称
* @param	ppstVidCfgs		[out] 视频配置结构体
* @param	ps32CfgCount	[out] 视频配置数量
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgParseVideo(const W_S8 *ps8CfgName, W_ST_VidEncCfg **ppstVidCfgs, W_S32 *ps32CfgCount);

/**
* @brief	保存视频配置
* @param	ps8CfgName		[in] 配置文件名称
* @param	pstVidCfgs		[in] 视频配置结构体
* @param	s32CfgCount		[in] 视频配置数量
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgDumpVideo(const W_S8 *ps8CfgName, W_ST_VidEncCfg *pstVidCfgs, W_S32 s32CfgCount);

/**
* @brief	解析音频配置
* @param	ps8CfgName 	    [in]  配置文件名称
* @param	pstAudCfg 	    [out] 音频配置结构体
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgParseAudio(const W_S8 *ps8CfgName, W_ST_AudEncCfg *pstAudCfg);

/**
* @brief	保存音频配置
* @param	ps8CfgName		[in] 配置文件名称
* @param	pstAudCfg		[in] 音频配置结构体
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgDumpAudio(const W_S8 *ps8CfgName, W_ST_AudEncCfg *pstAudCfg);

/**
* @brief	解析ISP配置
* @param	ps8CfgName 	    [in]  配置文件名称
* @param	pstAudCfg 	    [out] ISP配置结构体
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgParseISP(const W_S8 *ps8CfgName, W_ST_ISPCfg *pstISPCfg);

/**
* @brief	保存ISP配置
* @param	ps8CfgName 	    [in]  配置文件名称
* @param	pstFaceCfg 	    [in]  ISP配置结构体
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgDumpISP(const W_S8 *ps8CfgName, W_ST_ISPCfg *pstISPCfg);

/**
* @brief	解析OSD配置
* @param	ps8CfgName 	    [in]  配置文件名称
* @param	pstOSDCfg 	    [out] OSD配置结构体
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgParseOSD(const W_S8 *ps8CfgName, W_ST_OSDCfg *pstOSDCfg);

/**
* @brief	保存OSD配置
* @param	ps8CfgName 	    [in]  配置文件名称
* @param	pstOSDCfg 	    [out] OSD配置结构体
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgDumpOSD(const W_S8 *ps8CfgName, W_ST_OSDCfg *pstOSDCfg);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif/* __W_SS_CFG_H__ */