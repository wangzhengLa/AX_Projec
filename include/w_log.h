/**
* @file			w_log.h
* @brief		日志系统接口定义文件
* @details 	    详细描述
* @author		Huangzuhong
* @date			2018/04/23
* @version		V1.0
* @par			Copyright (c):
				2014-2018 Suzhou Wandianzhang Network Technology Co., Ltd.
				All rights reserved
* @par 			History:        
*   			版本|作者|日期|描述
				--|--|--|--|
				V1.0|Huangzuhong|2018/04/23|初始发布
*/

#ifndef _W_LOG_H_
#define _W_LOG_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include "w_type.h"
#include <syslog.h>
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>

#define LOCAL_LOG_BACKUP_FILE "/data/log/local_log.bak"
#define LOCAL_LOG_DEFAULT_SIZE (500 * 1024)

#define LOG_MAX_LINE_LEN 1024

#define GET_LOG_OPTION(sigpara)  (((sigpara) >> 8) & 0x7f)
#define GET_LOG_LEVEL(sigpara)   ((sigpara) & 0x07)
#define SIGLOGLVL 60

#ifndef W_LOG_LEVEL
#define W_LOG_LEVEL LOG_INFO
#endif

typedef W_VOID (*W_LOG_Func)(W_S32 s32Level, const W_S8 *ps8Fmt, ...);

extern W_LOG_Func g_pLogFunc;

W_VOID W_LOG_OpenLog(W_S8 *ps8Tag, W_S32 s32Option, W_S32 s32Facility);
W_VOID W_LOG_Level(W_U32 u32Level);
W_VOID W_LOG_LogSize(W_U32 u32LogSize);
W_VOID W_LOG_Stdout(W_BOOL bOn);
W_VOID W_LOG_Log(W_S32 s32Pri, const W_S8 *ps8Fmt, ...);
W_VOID W_LOG_CloseLog();
W_VOID W_LOG_RegLocalLog(const W_S8 *ps8File, W_S32 s32FileSize);
W_VOID W_LOG_LocalLog(W_S32 s32Pri, const W_S8 *ps8Fmt, ...);


#define W_LOGD(fmt, args...) 	do{				\
					if(g_pLogFunc != NULL) 		\
						g_pLogFunc(LOG_DEBUG, "[DEBUG][PID:%lu][%s:%d]: " fmt, getpid(), __FUNCTION__, __LINE__, ##args); \
					} while(0)

#define W_LOGI(fmt, args...) 	do{				\
					if(g_pLogFunc != NULL) 		\
						g_pLogFunc(LOG_INFO, "[INFO][PID:%lu][%s:%d]: " fmt, getpid(), __FUNCTION__, __LINE__, ##args); \
					} while(0)

#define W_LOGW(fmt, args...) 	do{				\
					if(g_pLogFunc != NULL) 		\
						g_pLogFunc(LOG_WARNING, "[WARNING][PID:%lu][%s:%d]: " fmt, getpid(), __FUNCTION__, __LINE__, ##args); \
					} while(0)

#define W_LOGE(fmt, args...) 	do{				\
					if(g_pLogFunc != NULL) 		\
						g_pLogFunc(LOG_ERR, "[ERROR][PID:%lu][%s:%d]: " fmt, getpid(), __FUNCTION__, __LINE__, ##args); \
					} while(0)


#define W_EXPORT_LOG_FILE           "/data/log/w_export.log"
#define W_EXPORT_LOG_FILE_BK        "/data/log/w_export_back.log"
#define W_EXPORT_LOG_MAX_SIZE       (524288)      /* 512K */

/* 日志类别 */
typedef enum W_LogFamily
{
    W_LOG_FAMILY_ALL        = 0,    /* 全部 */
    W_LOG_FAMILY_USER       = 1,    /* 用户操作 */
    W_LOG_FAMILY_SYS_ERR    = 2,    /* 系统异常 */
    W_LOG_FAMILY_SYS_INFO   = 3,    /* 系统消息 */
    W_LOG_FAMILY_ALARM      = 4,    /* 事件告警 */

    W_LOG_FAMILY_MAX
}W_LOG_FAMILY_E;

/* 日志类型 */
typedef enum W_LogType
{
    /* 用户操作 */
    W_LOG_TYPE_ALL        = 0,          /* 全部 */
    W_LOG_TYPE_LOGIN      = 1,          /* 登录 */
    W_LOG_TYPE_LOGOUT     = 2,          /* 登出 */
    W_LOG_TYPE_ADDUSER    = 3,          /* 添加用户 */
    W_LOG_TYPE_DELUSER    = 4,          /* 删除用户 */
    W_LOG_TYPE_ADDIPC     = 5,          /* 添加IPC */
    W_LOG_TYPE_DELIPC     = 6,          /* 删除IPC */
    W_LOG_TYPE_MODIPC     = 7,          /* 修改IPC */
    W_LOG_TYPE_VIDEOVIEW  = 8,          /* 视频预览 */
    W_LOG_TYPE_RECPLAY    = 9,          /* 录像回放 */
    W_LOG_TYPE_RECDOWN    = 10,         /* 录像下载 */
    W_LOG_TYPE_TIMESET    = 11,         /* 修改系统时间 */
    W_LOG_TYPE_CHNSET     = 12,         /* 修改通道名称 */
    W_LOG_TYPE_NAMESET    = 13,         /* 修改设备名称 */
    W_LOG_TYPE_REBOOT     = 14,         /* 重启 */
    W_LOG_TYPE_UPGRADE    = 15,         /* 升级 */
    W_LOG_TYPE_FACTORY    = 16,         /* 恢复出厂 */
    W_LOG_TYPE_CNFIMPORT  = 17,         /* 导入配置 */
    W_LOG_TYPE_CNFEXPORT  = 18,         /* 导出配置 */
    W_LOG_TYPE_AICNF      = 19,         /* AI配置 */
    W_LOG_TYPE_DISKINIT   = 20,         /* 硬盘初始化 */
    W_LOG_TYPE_DISKMOUNT  = 21,         /* 启用硬盘 */
    W_LOG_TYPE_DISKUNMOUNT= 22,         /* 停用硬盘 */
    W_LOG_TYPE_MOVING_SET = 23,         /* 移动侦测配置 */
    W_LOG_TYPE_JOBVACANCY_SET = 24,     /* 空岗配置 */

    /* 系统异常 */
    W_LOG_TYPE_DISKOFF    = 1001,       /* 硬盘掉线 */
    W_LOG_TYPE_NETOFF     = 1002,       /* 网络断开 */
    W_LOG_TYPE_NETCONN    = 1003,       /* 网络连接 */
    W_LOG_TYPE_DISKERROR  = 1004,       /* 硬盘故障 */
    W_LOG_TYPE_MEDIA_ERROR  = 1005,     /* 媒体程序异常 */
    W_LOG_TYPE_REC_CLOSE    = 1006,     /* 录像关闭 */

    /* 系统消息 */
    W_LOG_TYPE_ONLINE     = 2001,       /* 摄像机上线 */
    W_LOG_TYPE_OFFLINE    = 2002,       /* 摄像机下线 */
    W_LOG_TYPE_POE_ON     = 2003,       /* PoE网口连接 */
    W_LOG_TYPE_POE_OFF    = 2004,       /* PoE网口断开 */

    /* 事件告警 */
    W_LOG_TYPE_MOVING_START = 3001,     /* 移动侦测开始 */
    W_LOG_TYPE_MOVING_END   = 3002,     /* 移动侦测结束 */
    W_LOG_TYPE_JOBVACANCY_START = 3003, /* 空岗开始 */
    W_LOG_TYPE_JOBVACANCY_END   = 3004, /* 空岗结束 */

    W_LOG_TYPE_MAX
}W_LOG_TYPE_E;

/**
 * @brief 操作日志记录新接口
 * @param s32LogFamily  日志类别，枚举值详见 W_LOG_FAMILY_E
 * @param s32LogType    日志类型，枚举值详见 W_LOG_TYPE_E
 * @param ps8LogDetail  日志详情，字符串
 * @param ps8LogExtra   日志扩展，JSON格式字符串，可以包含ChnId、TimeStamp、ReqIp、User等字段内容
 * @return 无
*/
void W_OperateLog(int s32LogFamily, int s32LogType, const char *ps8LogDetail, const char *ps8LogExtra);

/* 操作日志记录旧接口，为了兼容暂时保留 */
void W_ExportLog(int reqSrc, const char *pName, int logFamily, int logType, const char *pLogDetail);

#ifdef __cplusplus
}
#endif

#endif
