/**
* @file			w_msg_ipc.h
* @brief		万店掌IPC消息通讯库头文件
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

#ifndef _W_MSG_IPC_H_
#define _W_MSG_IPC_H_

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

#include "w_type.h"
#include "w_msg_type_ipc.h"

/**
* @brief	向stream server请求抓拍
* @param	抓拍文件存放的路径
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSnapshot(W_CHAR* pcSnapFile);

/**
* @brief	向stream server请求抓拍人脸
* @param	抓拍文件存放的目录
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSnapshotFace(W_CHAR* pcSnapPath);

/**
* @brief	人脸抓拍设置
*/
typedef struct W_MSGDFAreaRect_ST {
	W_S32 s32PosX;
	W_S32 s32PosY;
	W_S32 s32Width;
	W_S32 s32Height;
} W_ST_MSGDFAreaRect;

typedef struct W_MSGIPCSSFDCfg_ST{
	W_U8  u8Sensitivity;					///<灵敏度：1-5，越高越灵敏,默认3
	W_U16 u16DetectSize;					///<检测尺寸 下线
	W_U8  u8SnapMode;					    ///<抓拍模式,0:连续抓拍，1:最佳人脸
	W_U16 u16SnapFPS;						///<抓拍间隔,30-180
	W_U8  u8SnapType;						///<抓拍类型,0:人脸，1：头肩，2：全身，3：头肩+全身
	W_U16 u16DetectAreaX;					///<检测区域横坐标(左上角), 0-1919
	W_U16 u16DetectAreaY;					///<检测区域纵坐标(左上角), 0-1079
	W_U16 u16DetectAreaWidth;				///<检测区域宽度: 80-1920
	W_U16 u16DetectAreaHeight;              ///<检测区域高度: 80-1080
	W_U8  u8YawOffset;						///<左右[0-90]
	W_U16 u16TrackIDReservedFrames;			///<目标ID跟踪保留帧
	W_FLOAT fFilterScore;					///<人脸过滤评分
	W_U8  u8FirstSnap;						///<首帧即抓 <0: false, <1: true
	W_U8  u8EncProfile;						///<编码质量 <0: high, <1: medium, <2: low
	W_FLOAT fScale;							///<人脸图像外扩系数 [1.0-2.0]
	W_S32 s32AreaNum;						///检测区域数量
	W_ST_MSGDFAreaRect stAreas[W_MSGIPC_MAX_FDAREA_NUM];	///检测区域(x,y,w,h)
	W_U16 u16DetectSizeMax;					////<检测尺寸 上限
}W_ST_MSGIPCSSFDCfg;

/**
* @brief	获取人脸抓拍参数
* @param	pstCfg			返回的人脸抓拍参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetFaceDetectionConfig(W_ST_MSGIPCSSFDCfg *pstCfg);

/**
* @brief	设置人脸抓拍参数
* @param	stCfg			设置的人脸抓拍参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetFaceDetectionConfig(W_ST_MSGIPCSSFDCfg stCfg);

/**
* @brief	获取人脸抓拍算法版本号
* @param	s32Ver			返回的人脸抓拍算法版本号:规则xx.xx.xxxx,比如返回十六进制是01050800,那版本就是01.05.0800
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetFaceDetectionVer(W_S32 *s32Ver);

/**
* @brief	获取当前中心翻转状态
* @param	pu8CenterFlip	返回当前中心翻转状态，0：关闭，1：开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetCenterFlip(W_U8 *pu8CenterFlip);


/**
* @brief	设置当前中心翻转状态
* @param	u8CenterFlip	中心翻转状态，0：关闭，1：开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetCenterFlip(W_U8 u8CenterFlip);

/**
* @brief	获取当前对比度
* @param	pu8Contrast		返回当前对比度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetContrast(W_U8 *pu8Contrast);

/**
* @brief	设置对比度
* @param	pu8Contrast		需要设置的对比度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetContrast(W_U8 u8Contrast);

/**
* @brief	获取当前亮度
* @param	pu8Brightness	返回当前亮度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetBrightness(W_U8 *pu8Brightness);

/**
* @brief	设置亮度
* @param	u8Brightness	需要设置的亮度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetBrightness(W_U8 u8Brightness);

/**
* @brief	获取当前饱和度
* @param	pu8Saturation	当前设置的饱和度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetSaturation(W_U8 *pu8Saturation);

/**
* @brief	设置饱和度
* @param	u8Saturation	需要设置的饱和度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetSaturation(W_U8 u8Saturation);

typedef struct W_MSGIPCSSSharpness_ST{
	W_U8 u8bManualSharpness;
	W_U8 u8Sharpness;
} W_ST_MSGIPCSSSharpness;

/**
* @brief	获取当前锐度
* @param	pu8Sharpness	当前设置的锐度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetSharpness(W_ST_MSGIPCSSSharpness *pstCfg);
/**
* @brief	设置锐度
* @param	pu8Sharpness	需要设置的锐度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetSharpness(W_ST_MSGIPCSSSharpness stCfg);


/**
* @brief	获取当前色度
* @param	pu8Hue			当前色度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetHue(W_U8 *pu8Hue);
/**
* @brief	设置色度
* @param	u8Hue			需要设置的色度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetHue(W_U8 u8Hue);



/**
* @brief	获取当前色度
* @param	pu8Hue			当前色度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetHue(W_U8 *pu8Hue);
/**
* @brief	设置色度
* @param	u8Hue			需要设置的色度，0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetHue(W_U8 u8Hue);


/**
* @brief	快门结构体
* @param	u8ShutterMode	快门模式，0为自动 1为手动
* @param 	u32ShutterMax   快门最大值 取值范围为0-15
* @param 	u32ShutterMin   快门最小值 取值范围为0-15
*           此处注意快门值对应的下标越小，表示的快门值
*           越大，请参考EShutterLevel枚举变量
*/
typedef struct W_MSGIPCSSShutterParam_ST{
	W_U8  u8ShutterMode;
	W_U32 u32ShutterMax;
	W_U32 u32ShutterMin;
	W_U32 u32ShutterVal;
}W_ST_MSGIPCSSShutterParam;

/**
* @brief	获取当前快门信息
* @param	pstCfg	        快门参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetShutterParam(W_ST_MSGIPCSSShutterParam *pstCfg);
/**
* @brief	设置快门
* @param	pstCfg	        快门参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetShutterParam(W_ST_MSGIPCSSShutterParam stCfg);

/**
* @brief	增益结构体
* @param	u8GainMode		增益模式，0为自动 1为手动
* @param 	u32GainMax      增益最大值 取值范围 0-60
*/
typedef struct W_MSGIPCSSGainParam_ST{
	W_U8  u8GainMode;
	W_U32 u32GainMax;
	W_U32 u32GainVal;
} W_ST_MSGIPCSSGainParam;

/**
* @brief	获取当前增益信息
* @param	pstCfg	        增益参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetGainParam(W_ST_MSGIPCSSGainParam *pstCfg);
/**
* @brief	设置增益
* @param	pstCfg	        增益参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetGainParam(W_ST_MSGIPCSSGainParam stCfg);


/**
* @brief	去雾结构体
* @param	u8DefogMode		去雾模式，0为关闭 1为开启
* @param 	u32DefogValue   去雾强度, 取值范围 0-100
*/
typedef struct W_MSGIPCSSDefogParam_ST{
	W_U8  u8DefogMode;
	W_U32 u32DefogValue;
}W_ST_MSGIPCSSDefogParam;

/**
* @brief	获取当前增益信息
* @param	pstCfg	        增益参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetDefogParam(W_ST_MSGIPCSSDefogParam *pstCfg);
/**
* @brief	设置增益
* @param	pstCfg	        增益参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetDefogParam(W_ST_MSGIPCSSDefogParam stCfg);
/**
* @brief	获取当前视频制式
* @param	u8VideoFormat	        视频制式 取值范围 50/60
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetVideoFormat(W_U8 *u8VideoFormat);
/**
* @brief	设置当前视频制式
* @param	u8VideoFormat	        视频制式 取值范围 50/60
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetVideoFormat(W_U8 u8VideoFormat);
/**
* @brief	获取当前白平衡模式
* @param	u8WBMode	        白平衡模式 取值范围 0-4
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetWBMode(W_U8 *u8WBMode);
/**
* @brief	设置白平衡模式
* @param	u8WBMode	        白平衡模式 取值范围 0-4
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetWBMode(W_U8 u8WBMode);

/**
* @brief	设置3DNR模式
* @param	u8_3DNRMode	        3DNR模式 0为关闭 1为开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSet3DNRMode(W_U8 u8_3DNRMode);

/**
* @brief	获取3DNR模式
* @param	u8_3DNRMode	        3DNR模式 0为关闭 1为开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGet3DNRMode(W_U8 *u8_3DNRMode);


/**
* @brief	白平衡结构体
* @param	u8ManualMode	手动模式开关, 0->自动, 1->手动
* @param	u32RGain		红增益值，取值范围 0-1024 (ssc375: 0-255)
* @param 	u32BGain   		蓝增益值，取值范围 0-1024 (ssc375: 0-255)
*/
typedef struct W_MSGIPCSSWBLvlParam_ST{
	W_U8  u8ManualMode;
	W_U32 u32RGain;
	W_U32 u32BGain;
} W_ST_MSGIPCSSWBLvlParam;
/**
* @brief	获取当前增益信息
* @param	pstCfg	        增益参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetWBLevel(W_ST_MSGIPCSSWBLvlParam *pstCfg);
/**
* @brief	设置增益
* @param	pstCfg	        增益参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetWBLevel(W_ST_MSGIPCSSWBLvlParam stCfg);

/**
* @brief	获取当前2D去噪强度
* @param	u82DNR	        2D去噪强度 取值范围 0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGet2DNRParam(W_U8 *u82DNR);
/**
* @brief	设置2D去噪强度
* @param	u82DNR	        2D去噪强度 取值范围 0-100
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSet2DNRParam(W_U8 u82DNR);

/**
* @brief	获取当前Gamma曲线序号
* @param	u8Gamma	        gamma曲线的序号 取值范围 0-2
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetGammaParam(W_U8 *u8Gamma);
/**
* @brief	设置gamma曲线序号
* @param	u8Gamma	        gamma曲线的序号 取值范围 0-2
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetGammaParam(W_U8 u8Gamma);

/**
* @brief	手动白平衡结构体
* @param	u32RGain		红增益值，取值范围 0-1024
* @param 	u32BGain   		蓝增益值，取值范围 0-1024
*/
typedef struct W_MSGIPCSSDRCParam_ST{
	W_U8  u8DRCMode;
	W_U32 u32DRCVal;
} W_ST_MSGIPCSSDRCParam;

/**
* @brief	获取当前DRC参数
* @param	pstCfg	        drc参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetDRCParam(W_ST_MSGIPCSSDRCParam *pstCfg);
/**
* @brief	设置当前DRC参数
* @param	pstCfg	        drc参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetDRCParam(W_ST_MSGIPCSSDRCParam pstCfg);


/**
* @brief	手动背光补偿区域结构体
* @param	u32ImageWidth     采集图像的宽度
* @param 	u32ImageHeight    采集图像的高度
* @param    u32BLCRectX       背光补偿(手动)区域左上角X坐标
* @param    u32BLCRectY       背光补偿(手动)区域左上角Y坐标
* @param    u32BLCRectH       背光补偿(手动)区域高度
* @param    u32BLCRectW       背光补偿(手动)区域宽度
*/
typedef struct W_MSGBLCRect_ST
{
    W_U32 u32ImageWidth;    //采集图像的宽度
    W_U32 u32ImageHeight;   //采集图像的高度
    W_U32 u32BLCRectX;      //背光补偿(手动)区域左上角X坐标
    W_U32 u32BLCRectY;      //背光补偿(手动)区域左上角Y坐标
    W_U32 u32BLCRectH;      //背光补偿(手动)区域高度
    W_U32 u32BLCRectW;      //背光补偿(手动)区域宽度
}W_ST_MSGBLCRect;

/**
* @brief	背光补偿结构体
* @param	u8BLCMode		背光类模式
* @param 	u32AutoBLCVal   自动背光补偿强度
* @param    stRect          手动背光补偿区域
* @param    u32BLCVal       手动背光补偿强度
* @param    u32HLCVal       自动强光抑制强度
*/
typedef struct W_MSGIPCSSBLCParam_ST{
	W_U8  u8BLCMode;
	W_U32 u32AutoBLCVal;
	W_ST_MSGBLCRect stRect;
	W_U32 u32BLCVal;
	W_U32 u32HLCVal;
} W_ST_MSGIPCSSBLCParam;

/**
* @brief	获取当前BLC参数
* @param	pstCfg	        blc参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetBLCParam(W_ST_MSGIPCSSBLCParam *pstCfg);
/**
* @brief	设置当前BLC参数
* @param	pstCfg	        blc参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetBLCParam(W_ST_MSGIPCSSBLCParam pstCfg);


/**
* @brief	获取聚焦模式
* @param	u8FocusMode	        聚焦模式, 0-工厂调焦模式, 1-正常模式
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetFocusMode(W_U8 *u8FocusMode);

/**
* @brief	设置聚焦模式
* @param	u8FocusMode	        聚焦模式, 0-工厂调焦模式, 1-正常模式
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetFocusMode(W_U8 u8FocusMode);


/*ISP信息*/
typedef struct W_MSGIPCSSIspInfoParam_ST{
	W_U32 u32Shutter;
	W_U32 u32Gain;
}W_ST_MSGIPCSSIspInfoParam;








/**
* @brief	获取当前WDR模式
* @param	pu8WDRMode		返回当前WDR模式，0：关闭，1：开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetWDRMode(W_U8 *pu8WDRMode);

/**
* @brief	设置当前WDR模式
* @param	u8WDRMode		WDR模式，0：关闭，1：开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetWDRMode(W_U8 u8WDRMode);


W_S32 W_MsgIPCStreamGetLdcMode(W_U8 *pu8WDRMode);
W_S32 W_MsgIPCStreamSetLdcMode(W_U8 u8WDRMode);

/**
* @brief	获取当前亮度补偿值
* @param	pu8LuminCps		返回当前WDR模式，0：关闭，1：开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetLuminCps(W_U8 *pu8LuminCps);

/**
* @brief	设置亮度补偿值
* @param	u8LuminCps		
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetLuminCps(W_U8 u8LuminCps);


/**
* @brief	变倍
* @param	s32Direction	方向: 0-拉远, 1-拉近
* @param	s32Step			步数: 0-小步, 1-大步
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamPTZZoom(W_S32 s32Direction, W_S32 s32Step);


/**
* @brief	聚焦
* @param	s32Direction	方向: 0-聚远, 1-聚近
* @param	s32Step			步数: 0-小步, 1-大步
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamPTZFocus(W_S32 s32Direction, W_S32 s32Step);

/**
* @brief	变倍/聚焦 复位
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamPTZFZReset();



/**
* @brief	获取当前是否保留人脸图片
* @param	pu8ReserveFace	返回当前是否保留人脸图片, 0:否, 1:是
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetReserveFace(W_U8 *pu8ReserveFace);

/**
* @brief	设置是否保留人脸图片
* @param	u8ReserveFace	否保留人脸图片, 0:否, 1:是
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetReserveFace(W_U8 u8ReserveFace);

/**
* @brief	获取当前是否绘制人脸框
* @param	pu8DrawFaceRange	返回当前是否绘制人脸框, 0:否, 1:是
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetDrawFaceRange(W_U8 *pu8DrawFaceRange);

/**
* @brief	设置是否绘制人脸框
* @param	u8DrawFaceRange	绘制人脸框, 0:否, 1:是
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetDrawFaceRange(W_U8 u8DrawFaceRange);

/**
* @brief	聚焦
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamPTZAutoFocus();

W_S32 W_MsgIPCStreamGetPflowHotEnable(W_U8 *pu8PflowHotEnable);
W_S32 W_MsgIPCStreamSetPflowHotEnable(W_U8 u8PflowHotEnable);

typedef struct W_MSGIPCSSOSDParam_ST {
	W_BOOL bEnable;
	W_S32  s32PosX;
	W_S32  s32PosY;
	W_S32  s32Width;
	W_S32  s32Height;
	W_S32  s32FontSize;
	W_U8   au8Type[16];
	W_U8   au8Content[128];
} W_ST_MSGIPCSSOSDParam;

typedef struct W_MSGIPCSSOSDParams_ST {
	W_S32 s32OSDNum;
	W_ST_MSGIPCSSOSDParam astOSDParam[W_MSGIPC_MAX_OSD_NUM];
} W_ST_MSGIPCSSOSDParams;


typedef struct W_MSGIPCSSVDAAREA
{
    W_S32 s32Left;             
    W_S32 s32Top;               
    W_S32 s32Width;
    W_S32 s32Height;
}W_ST_MSGIPCSSVDAAREA;

typedef struct W_MSGIPCSSVDAParams
{
    W_S32 s32ViChn;
    W_S32 s32VdaChn;
    W_S32 vDetectType;
    W_S32 vDetectEnable;
    W_S32 vDetectSense;
    W_S32 vDtectAreaNum;
    W_ST_MSGIPCSSVDAAREA astMDArea[4];
}W_ST_MSGIPCSSVDAParams;


typedef struct W_MSGIPCSSVideoParams_ST{
	W_S8  s8Format[8];
	W_U32 u32Channel;
	W_U32 u32Width;
	W_U32 u32Height;
	W_U32 u32BitrateCtl;
	W_U32 u32MaxBitrate;
	W_U32 u32MaxQP;
	W_U32 u32MinQP;
	W_U32 u32FPS;
	W_U32 u32Profile;
	W_U32 u32GOP;
	W_S32 s32ResolutionNum;
	W_U32 a2u8Resolution[W_MSGIPC_MAX_RESOLUTION_NUM][2];
} W_ST_MSGIPCSSVideoParams;

typedef struct W_MSGIPCSSAudioParams_ST{
	W_S32 s32EncType;				///<音频编码类型
	W_S32 s32SampleRate;			///<音频采样率
	W_S32 s32InputVolume;			///<输入音量
	W_S32 s32OutputVolume;			///<输出音量
	W_BOOL bInputMuteOn;			///<输入静音开关
	W_BOOL bOutPutMuteOn;			///<输出静音开关
} W_ST_MSGIPCSSAudioParams;

/**
* @brief	获取OSD参数
* @param	pstOSDParam		当前OSD配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetOSDParams(W_ST_MSGIPCSSOSDParams *pstOSDParams);
/**
* @brief	设置OSD参数
* @param	stOSDParam	需要设置OSD配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetOSDParams(W_ST_MSGIPCSSOSDParams stOSDParams);


/**
* @brief	获取VDA参数
* @param	pstVDAParam		当前VDA配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetVDAParams(W_ST_MSGIPCSSVDAParams *pstVDAParams);

/**
* @brief	设置VDA参数
* @param	stVDAParam	需要设置VDA配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetVDAParams(W_ST_MSGIPCSSVDAParams stVDAParams);


/**
* @brief	触发RTMP推流
* @param	avurl	推流地址
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamTriggerRTMPPush(W_U8 *avurl);

/**
* @brief	触发RTMP推流(语音对接)
* @param	avurl	推流地址
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamTriggerRTMPPushAudioCall(W_U8 *avurl);

/**
* @brief	获取视频参数
* @param	pstVideoParams	当前视频配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetVideoParams(W_ST_MSGIPCSSVideoParams *pstVideoParams);
/**
* @brief	设置视频参数
* @param	stVideoParams	需要设置视频配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetVideoParams(W_ST_MSGIPCSSVideoParams stVideoParams);

W_S32 W_MsgIPCStreamUpdateUserPassword(const char *username, const char *password);

W_S32 W_MsgIPCStreamGetUserPassword(char *user, size_t userSize, char *passwd, size_t passwdSize);

/**
* @brief	获取视频参数
* @param	pstVideoParams	当前视频配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetVideoParamsV2(W_ST_MSGIPCSSVideoParams *pstVideoParams);
/**
* @brief	设置视频参数
* @param	stVideoParams	需要设置视频配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetVideoParamsV2(W_ST_MSGIPCSSVideoParams stVideoParams);

/**
* @brief	获取音频参数
* @param	pstAudioParams	当前音频配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetAudioParams(W_ST_MSGIPCSSAudioParams *pstAudioParams);
/**
* @brief	设置音频参数
* @param	stAudioParams	需要设置音频配置参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetAudioParams(W_ST_MSGIPCSSAudioParams stAudioParams);

/**
* @brief	播放音频
* @param	pu8AudioFile	音频文件
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamAudioSpeaker(const W_S8 *ps8AudioFile);

/**
* @brief	获取FV值
* @param	ps32Fv			fv值
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetISPFv(W_S32 *ps32Fv);
/**
* @brief	设置电机指令
* @param	IspDev 			isp序号
* @param	eIspMotorCmd	电机指令枚举
* @param    val             电机参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetMotorCmd(W_S32 IspDev,W_U32 eIspMotorCmd,W_U32* val);


/**
* @brief	获取当前人体告警状态
* @param	pu8Enable		状态, 0:关闭, 1:开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetHumanAlarm(W_U8 *pu8Enable);

/**
* @brief	设置人体告警状态
* @param	u8Enable		状态, 0:关闭, 1:开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetHumanAlarm(W_U8 u8Enable);

/**
* @brief	获取当前店外客流状态
* @param	pu8Enable		状态, 0:关闭, 1:开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetOutsidePF(W_U8 *pu8Enable);

/**
* @brief	设置店外客流状态
* @param	u8Enable		状态, 0:关闭, 1:开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetOutsidePF(W_U8 u8Enable);

/**
* @brief	获取当前是否开启OSD DEBUG
* @param	pu8Enable		状态, 0:关闭, 1:开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamGetFaceOSDDebug(W_U8 *pu8Enable);

/**
* @brief	设置是否开启OSD DEBUG
* @param	u8Enable		状态, 0:关闭, 1:开启
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamSetFaceOSDDebug(W_U8 u8Enable);

/* 人脸 */
W_S32 W_MsgIPCStreamAddFaceToGroup(W_ST_MsgFaceInfoReq *pstReq);
W_S32 W_MsgIPCStreamDelFaceFromGroup(W_ST_MsgFaceInfoReq *pstReq);
W_S32 W_MsgIPCStreamUpdateFaceToGroup(W_ST_MsgFaceInfoReq *pstReq);
W_S32 W_MsgIPCStreamQueryFaceList(W_ST_MsgFaceInfoReq *pstReq);
W_S32 W_MsgIPCStreamSearchFeature(W_ST_MsgFaceSearchReq *pstReq);


W_S32 W_MsgIPCStreamCreateFaceGroup(W_ST_MsgFaceGroupReq *pstReq);
W_S32 W_MsgIPCStreamUpdateFaceGroup(W_ST_MsgFaceGroupReq *pstReq);
W_S32 W_MsgIPCStreamDeleteFaceGroup(W_ST_MsgFaceGroupReq *pstReq);
W_S32 W_MsgIPCStreamQueryGroupList(W_ST_MsgFaceGroupReq *pstReq);

W_S32 W_MsgIPCStreamGetFaceParam(W_ST_MsgFaceParamReq *pstReq);
W_S32 W_MsgIPCStreamSetFaceParam(W_ST_MsgFaceParamReq *pstReq);
W_S32 W_MsgIPCStreamGetShareLib(W_ST_MsgShareLibReq *pstReq);
W_S32 W_MsgIPCStreamSetShareLib(W_ST_MsgShareLibReq *pstReq);

W_S32 W_MsgIPCStreamGetMODetect(W_ST_MsgMODetectParamReq *pstReq);
W_S32 W_MsgIPCStreamSetMODetect(W_ST_MsgMODetectParamReq *pstReq);

W_S32 W_MsgIPCStreamGetClerkCorrectRule(W_ST_MsgClerkCorrectParamReq *pstReq);
W_S32 W_MsgIPCStreamSetClerkCorrectRule(W_ST_MsgClerkCorrectParamReq *pstReq);
W_S32 W_MsgIPCStreamResetCorrectClerk(W_ST_MsgResetCorrectClerkReq *pstReq);

W_S32 W_MsgIPCStreamGetPflow(W_ST_MsgPflowParamReq *pstReq);
W_S32 W_MsgIPCStreamSetPflow(W_ST_MsgPflowParamReq *pstReq);
W_S32 W_MsgIPCStreamSetHotSpot(W_ST_MsgHotSpotParamReq *pstReq);

W_S32 W_MsgIPCStreamGetAlgoList(W_ST_MsgAlgoListReq *pstReq);
W_S32 W_MsgIPCStreamSetAlgoList(W_ST_MsgAlgoListReq *pstReq);
W_S32 W_MsgIPCStreamGetAlgoRule(W_ST_MsgAlgoRuleReq *pstReq);
W_S32 W_MsgIPCStreamSetAlgoRule(W_ST_MsgAlgoRuleReq *pstReq);
W_S32 W_MsgIPCStreamGetPflowPass(W_ST_MsgPflowPassReq *pstReq);
W_S32 W_MsgIPCStreamSetPflowPass(W_ST_MsgPflowPassReq *pstReq);
W_S32 W_MsgIPCStreamGetAlgoCapa(W_ST_MsgAlgoCapabiliteReq *pstReq);
W_S32 W_MsgIPCStreamGetAlgoActivate(W_ST_MsgAlgoActivateReq *pstReq);
W_S32 W_MsgIPCStreamSetAlgoActivate(W_ST_MsgAlgoActivateReq *pstReq);
W_S32 W_MsgIPCStreamGetAlgoConfig(W_ST_MsgAlgoConfigReq *pstReq);
W_S32 W_MsgIPCStreamSetAlgoConfig(W_ST_MsgAlgoConfigReq *pstReq);
W_S32 W_MsgIPCStreamDelAlgoConfig(W_ST_MsgDelAlgoCnfReq *pstReq);
W_S32 W_MsgIPCStreamGetWebSvrPort(W_ST_MsgWebSvrPortReq *pstReq);
W_S32 W_MsgIPCStreamGetIPCMoveConfig(W_ST_MsgIPCMoveCnfReq *pstReq);
W_S32 W_MsgIPCStreamSetIPCMoveConfig(W_ST_MsgIPCMoveCnfReq *pstReq);
W_S32 W_MsgIPCStreamSetAlgoStdPic(W_ST_MsgAlgoStdPicReq *pstReq);
W_S32 W_MsgIPCStreamSetPflowHotspots(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamGetPflowHotspots(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamDelPflowHotspots(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamGetAreaOSDStatus(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamSetAreaOSDStatus(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamGetPflowCheck(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamSetPflowCheck(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamGetAlarmCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamSetAlarmCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamGetDayNightCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamSetDayNightCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamGetPflowMultiCamCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamSetPflowMultiCamCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamGetReidCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamSetReidCfg(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamGetAlgoType(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamSetAlgoType(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamGetMultiLabelConfig(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamSetMultiLabelConfig(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamGetClothesDetect(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamSetClothesDetect(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamGetMultidevPassline(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);
W_S32 W_MsgIPCStreamSetMultidevPassline(W_ST_MsgCommonReq *pstReq, W_ST_MsgCommonResp *pstResp);

/*
******************************************************************************************
******************************  w_ipc_appwtd msg interface  ******************************
******************************************************************************************
*/
/**
* @brief	重启
* @param	N/A
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCAWDReboot();

/**
* @brief	执行系统命令
* @param	N/A
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCStreamDoSystemCmd(W_ST_MsgSystemCmdReq *pstReq);

/* 
******************************************************************************************
***************************  w_ipc_networking msg interface ******************************
******************************************************************************************
*/
/**
* @brief	WiFi连接
* @param	SSID
* @param	PSK
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCNWMWiFiConnect(W_S8 *ps8SSID, W_S8 *ps8PSK);

/**
* @brief	WiFi连接状态查询
* @param	ps32Mode 网络模式
* @param	ps32State Wifi连接状态
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCNWMWiFiStatus(W_S32 *ps32Mode, W_S32 *ps32State);

/**
* @brief	是否需要连接WiFi
* @param 	是否需要
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_MsgIPCNWMWiFiIsNeed(W_S32 *ps32Need);


#ifdef SUNRISE_X1_SUPPORT
typedef struct W_FaceSnapParam_ST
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
}W_ST_FaceSnapParam;

typedef struct W_X1FaceSnapParam_ST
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
} W_ST_X1FaceSnapParam;

W_S32 W_MsgIPCStreamSetX1ModeType(W_U8 modeType);
W_S32 W_MsgIPCStreamGetX1ModeType(W_U8 *pModeType);
W_S32 W_MsgIPCStreamSetStoreType(W_U8 storeType);
W_S32 W_MsgIPCStreamGetStoreType(W_U8 *pStoreType);
W_S32 W_MsgIPCStreamSetLocalCompare(W_U8 compSwitch);
W_S32 W_MsgIPCStreamGetLocalCompare(W_U8 *pCompSwitch);
W_S32 W_MsgIPCStreamSetFaceSnapParam(W_ST_FaceSnapParam *pFaceSnapParam);
W_S32 W_MsgIPCStreamGetFaceSnapParam(W_ST_FaceSnapParam *pFaceSnapParam);
W_S32 W_MsgIPCStreamExtratFeature(W_S8 *pFaceUrl, W_S8 *pFeaName, W_S32 feaType);
W_S32 W_MsgIPCStreamFeatureDelete(W_S8 *pFeaName, W_S32 feaType);
W_S32 W_MsgIPCStreamFeatureUpdate(W_S8 *pFaceUrl, W_S8 *pFeaName, W_S32 feaType);
W_S32 W_MsgIPCStreamFeatureList(W_ST_MsgFeatureOpration *pFeaListReq, W_U8 *pOutFea, W_S32 outLen);
W_S32 W_MsgIPCStreamGetX1Ver(W_S8 *ps8Ver, W_S32 s32Len);
W_S32 W_MsgIPCStreamX1SetFaceSnapParam(W_ST_X1FaceSnapParam *pstCfg);
W_S32 W_MsgIPCStreamX1GetFaceSnapParam(W_ST_X1FaceSnapParam *pstCfg);
#endif

#ifdef __cplusplus
#if __cplusplus
	}
#endif
#endif /* __cplusplus */
	
#endif /* _W_MSG_IPC_H_ */

