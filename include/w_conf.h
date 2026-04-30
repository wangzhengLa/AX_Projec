/************************************************************************
Copyright(C) 2015 Suzhou Keda Technology Co., Ltd. All rights reserved. 
*************************************************************************/

#ifndef _OVO_CONF_H_
#define _OVO_CONF_H_

/************************************************************************
Description
------------------------------------------------------------------------
Provide functions of reading configuration values from the confiuration file 
The confiuration file has fixed format, like:
[SEGMENT1]
key=value
[SEGMENT2]
key=value
......
*************************************************************************/

/************************************************************************ 
Revision History
------------------------------------------------------------------------
Rev V1.0.0 Date 20151008 Author HuangGang
Intitial release. 
------------------------------------------------------------------------
*************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

/************************************************************************ 
Read string or int from file according to the segment and key
------------------------------------------------------------------------
Input:
		file: 						The configuration file.
		seg: 					The segment where key locate.The maximum length 
								of the segment should not be no more than 1024 Bytes
		key:						The configuration key, the maximum length of the key
								should not be no more than 512 Bytes
		valLen:					Length of key value
------------------------------------------------------------------------
OutPut:   val:						The key value, if the val is string, it will include 
								the terminating '\0' character
------------------------------------------------------------------------
Return:   
		OVO_CONF_OK			success.
		OVO_CONF_ERR_INPUT		the input parameters is wrong
		OVO_CONF_ERR_READ		fail to read
------------------------------------------------------------------------
Note:
		The maximum length of the value in the configuration file should be no more
		than 512 Bytes
*************************************************************************/
#include "w_type.h"
#include "w_conf_comm.h"

#define OVO_CONF_OK				0
#define OVO_CONF_ERR_INPUT		-1
#define OVO_CONF_ERR_READ		-2

#define OVO_CONF_MAX_TAG_LEN	128
#define OVO_CONF_MAX_KEY_LEN			512
#define OVO_CONF_MAX_VAL_LEN			512
#define OVO_CONF_MAX_LINE_LEN			(OVO_CONF_MAX_VAL_LEN + OVO_CONF_MAX_KEY_LEN + 1)
#define OVO_CONF_MAX_SEG_LEN			(OVO_CONF_MAX_LINE_LEN + 2)
#define OVO_CONF_DEF_SPLIT				'&'
#define OVO_CONF_DEF_EQU				'='

typedef struct S_OVODevInfoSegItem {
	W_U32	crc;		/* CRC32 over data bytes	*/
	W_U8	data[OVO_CONF_DEVINFO_SEG_SIZE]; /* Environment data		*/	
} OVODevInfoSegItem;

typedef enum E_OVO_CONF_VAL_TYPE{
	OVO_CONF_VAL_TYPE_STR = 0,
	OVO_CONF_VAL_TYPE_INT,
}OVO_CONF_VAL_TYPE;

typedef struct S_OVOConfItem{
	const char *seg;
	const char *key;
	int valType;
	char *valStr;
	int *valInt;
	int valLen;
	int hasDefault;
	const char *defaultStr;
	int defaultInt;
}OVOConfItem;


typedef struct S_OVOStrConfItem{
	char *key;
	char split;
	char equ;
	int valType;
	char *valStr;
	int *valInt;
	int valLen;
}OVOStrConfItem;

typedef struct S_OVOStrConfNode {
	OVOStrConfItem *pItem;
	struct S_OVOStrConfNode *next;
} OVOStrConfNode, *OVOStrConfList;

int OVOConfReadStrFromFile(char* file, const char *seg, const char *key, char *val, int valLen);
int OVOConfReadIntFromFile(char* file, const char *seg, const char *key, int *val);
int OVOConfReadFloatFromFile(char* file, const char *seg, const char *key, float *val);

int OVOConfReadSetFromFile(char* file, OVOConfItem *confTable, int totalSize);
int OVOConfReadSetFromStr(char* str, OVOStrConfItem *confTable);

int OVOConfReadStrFromStr(char* str, char split, char equ, const char *key, char *val, int valLen);
int OVOConfReadIntFromStr(char* str,char split, char equ, const char *key, int *val);

int OVOConfCpy(OVOStrConfItem* dest, int destSize, OVOStrConfItem *confTable, int totalSize);

int OVOConfReadStrFromMtd(char* mtddev, unsigned int offset, const char *seg, const char *key, char *val, int valLen);
int OVOConfReadJsonFromFile(char* file, const char *tag, char *jsonstr, int jsonLen);

int OVOConfReadMtd(char* mtddev, char *buffer, int buffer_size);
int OVOConfParseDevinfo(char* buffer, unsigned int offset, const char *seg, const char *key, char *val, int valLen);

int Conf2StrConf(OVOConfItem *pItem, OVOStrConfItem *strConf);
int OVOConfWriteSetToFile(char* file, const char *seg, OVOStrConfItem *confTable, int itemSize);

W_S32 OVOConfCpFile2ConfMTD(const W_S8 *ps8DstFile, const W_S8 *ps8SrcFile);

extern W_S32 W_NetConfInit(const W_S8 *seg, OVOConfItem **ppNetConfTable);
extern W_S32 W_NetConfRelease(OVOConfItem *netConfTable);

/* 硬件能力集 */
typedef struct W_HWCapability_ST {
	W_S32 s32LenType;					/* 镜头类型: 	0-定焦, 1-变焦 */
	W_S32 s32HaveSpeaker;				/* 有无喇叭: 	0-没有, 1-有 */
	W_S32 s32HaveMic;					/* 有无拾音器: 	0-没有, 1-有 */
	W_S32 s32HaveWiFi;					/* 有无WiFi: 	0-没有, 1-有 */
	W_S32 s32HaveIR;					/* 有无红外: 	0-没有, 1-有 */
	W_S32 s32HavePS;					/* 有无光敏: 	0-没有, 1-有 */
	W_S32 s32HaveLED;					/* 有无指示灯: 	0-没有, 1-有 */
	W_S32 s32HaveIRCUT;					/* 有无IRCUT: 	0-没有, 1-有 */
	W_S32 s32HaveT01;					/* 有无T01: 	0-没有, 1-有 */
	W_S32 s32HaveKeyPower;				/* 有无RESET按键: 	0-没有, 1-有 */
	W_S32 s32HaveLineout;				/* 有无Lineout: 	0-没有, 1-有 */
	W_S32 s32HaveEth;					/* 有无以太网: 	0-没有, 1-有 */
	W_S32 s32HavePTZ;					/* 有无云台: 	0-没有, 1-有 */
	W_S8 *ps8WlanModule;				/* wifi模组 */
} W_ST_HWCapability;


typedef struct W_HWModelCapability_ST {
	W_S8 *ps8Model;
	W_ST_HWCapability stHWCap;
} W_ST_HWModelCapability;

/* 软件能力集 */
typedef struct W_SWCapability_ST {
	W_S32 s32ChnMaxNum;					/* 最大通道数目 */
	W_S32 s32PoEOutNum;					/* PoE输出口数目 */
	W_S32 s32PoEDevNum;				    /* PoE设备数目 */
	W_S32 s32SupportAI;					/* 是否支持AI：0-不支持, 1-支持 */
	W_S32 s32DiskCount;					/* 硬盘盘位 */
	W_S32 s32HdmiOutNum;				/* HDMI输出口数目 */
	W_S32 s32HdmiAudioNum;				/* HDMI音频数目 */
	W_S32 s32AuxOutNum;					/* AUX输出口数目 */
	W_S32 s32SupportXiaoFa;				/* 是否支持小发：0-不支持, 1-支持 */
	W_S32 s32SupportXiaoYin;			/* 是否支持小音：0-不支持, 1-支持 */
	W_S32 s32SupportBeep;				/* 是否支持蜂鸣器：0-不支持, 1-支持 */
	W_S32 s32SupportLed;				/* 是否支持LED指示灯：0-不支持, 1-支持 */
	W_S32 s32NPUCardMaxNum;				/* 最大算力卡数目 */
	W_S32 s32NPUCardDefNum;				/* 出厂默认算力卡数目 */
	W_S32 s32SupportYZS;				/* 是否支持云值守：0-不支持, 1-支持 */
} W_ST_SWCapability;

typedef struct W_SWModelCapability_ST {
	W_S8 *ps8Model;
	W_ST_SWCapability stSWCap;
} W_ST_SWModelCapability;

extern W_ST_HWModelCapability *g_pstHWCapSet;
extern W_S32 W_ConfMatchHWCap(W_S8 *ps8Model, W_ST_HWCapability *pstHWCap);
extern W_S32 W_ConfReadHWCap(W_ST_HWCapability *pstHWCap);
extern W_S32 W_ConfWriteHWCap(W_ST_HWCapability *pstHWCap);
extern W_ST_HWModelCapability *W_ConfGetHWCapSet();

extern W_ST_SWModelCapability *g_pstSWCapSet;
extern W_S32 W_ConfMatchSWCap(W_S8 *ps8Model, W_ST_SWCapability *pstSWCap);
extern W_S32 W_ConfReadSWCap(W_ST_SWCapability *pstSWCap);
extern W_S32 W_ConfWriteSWCap(W_ST_SWCapability *pstSWCap);
extern W_ST_SWModelCapability *W_ConfGetSWCapSet();

#ifdef __cplusplus
}
#endif

#endif


