/**
* @file			w_iniparser.h
* @brief		app启动项配置解析文件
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


#ifndef __W_INIPARSER_H__
#define __W_INIPARSER_H__

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

#include "w_type.h"

#define W_APPLDR_CFG "/opt/apploader.ini"

typedef struct W_Mtd_ST {
	W_S8 as8Point[128];             ///< 挂载节点
	W_S8 as8Block[128];             ///< 物理块
	W_S8 as8Filesystem[128];        ///< 文件系统类型
	W_S32 s32Flags;                 ///< 挂载标志
	W_S32 s32SkipMount;             ///< 是否跳过挂载
} W_ST_Mtd;

typedef struct W_File_ST {
	W_S8 as8Name[128];              ///< 文件(目录)名
} W_ST_File;

typedef struct W_AppProc_ST {
	W_S8 as8Name[128];              ///< 应用(进程)名
	W_S8 as8Args[128];              ///< 参数列表
	W_U32 u32LogSize;               ///< 日志大小
	W_S32 s32Delay;                 ///< 延时时间(秒)
	W_S32 s32Run;                   ///< 是否运行
} W_ST_AppProc;

/**
* @brief	自定义推送
*/
typedef struct W_CustomPush_ST {
	W_S32   s32Enable;				/* 实时人形数据存放路径 */
	W_S32   s32Protocol;			/* 实时人形数据存放路径 */
	W_S8    as8PushUrl[256];		/* 备份人形数据存放路径 */
} W_ST_CustomPush;

/**
* @brief	解析MTD配置
* @param	ps8CfgName 	    [in]  配置文件名称
* @param	ppstMtds 	    [out] MTD结构体
* @param	ps32MtdCount    [out] MTD数量
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgParseMtd(W_S8 *ps8CfgName, W_ST_Mtd **ppstMtds, W_S32 *ps32MtdCount);

/**
* @brief	解析必要文件配置
* @param	ps8CfgName 	    [in]  配置文件名称
* @param	ps8SecName 	    [in]  section名称
* @param	ppstFiles 	    [out] 文件结构体
* @param	ps32FileCount   [out] 文件数量
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgParseFile(W_S8 *ps8CfgName, const W_S8 *ps8SecName, W_ST_File **ppstFiles, W_S32 *ps32FileCount);

/**
* @brief	解析APP配置
* @param	ps8CfgName 	        [in]  配置文件名称
* @param	ppstAppProcs        [out] 应用(进程)结构体
* @param	ps32AppProcCount    [out] 应用(进程)数量
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgParseApp(W_S8 *ps8CfgName, W_ST_AppProc **ppstAppProcs, W_S32 *ps32AppProcCount);

W_S32 W_CfgParsePreApp(W_S8 *ps8CfgName, W_ST_AppProc **ppstAppProcs, W_S32 *ps32AppProcCount);

/**
* @brief	解析一个APP
* @param	ps8CfgName 	        [in]  配置文件名称
* @param	ps8AppName        	[in]  应用(进程)名字
* @param	pstAppProc    		[out] 应用(进程)结构
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgParseOneApp(W_S8 *ps8CfgName, W_S8 *ps8AppName, W_ST_AppProc *pstAppProc);

/**
* @brief	解析自定义推送地址配置
* @param	ps8CfgName 	    [in]  配置文件名称
* @param	pstCfg 	    	[out] 自定义推送地址
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgParseCustomPush(W_S8 *ps8CfgName, W_ST_CustomPush *pstCfg);

/**
* @brief	保存自定义推送地址配置
* @param	ps8CfgName 	    [in]  配置文件名称
* @param	pstCfg 	    	[out] 自定义推送地址
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgDumpCustomPush(W_S8 *ps8CfgName, W_ST_CustomPush *pstCfg);

/**
* @brief	解析心跳推送地址配置
* @param	ps8CfgName 	    [in]  配置文件名称
* @param	pstCfg 	    	[out] 自定义推送地址
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgParseHeartbeat(W_S8 *ps8CfgName, W_ST_CustomPush *pstCfg);

/**
* @brief	保存心跳推送地址配置
* @param	ps8CfgName 	    [in]  配置文件名称
* @param	pstCfg 	    	[out] 自定义推送地址
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	<0				错误码
*/
W_S32 W_CfgDumpHeartbeat(W_S8 *ps8CfgName, W_ST_CustomPush *pstCfg);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif/* __W_INIPARSER_H__ */
