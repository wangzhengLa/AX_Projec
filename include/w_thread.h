/**
* @file			w_thread.h
* @brief		万店掌线程库头文件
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
				V1.0|HuangGang|2018/04/25|初始发布
*/

#ifndef _W_THREAD_H_
#define _W_THREAD_H_

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

#include "w_type.h"

#include <pthread.h>

#define W_THREAD_LIB_VERSION				"1.00.001"					///<版本号
#define BUILD_INFO							"test"	

#define W_THREAD_MAX_PRIORITY				sched_get_priority_max(SCHED_OTHER)
#define W_THREAD_MIN_PRIORITY				sched_get_priority_min(SCHED_OTHER)
#define W_THREAD_DEF_PRIORITY				(W_THREAD_MAX_PRIORITY - 1)

typedef W_VOID* (*W_THREADFUNC )(W_VOID *);
/** 
* @brief	创建线程
* @param	pstThreadID		线程ID
* @param	pfThreadFunc	线程函数
* @param	s32Priority		线程优先级
* @param	s32StackSize	线程栈大小
* @param	pvArg			线程参数
* @return	返回结果
* @retval	W_SUCC			成功
* @retval	W_FAIL			失败
*/

typedef pthread_t W_ST_ThreadTask;
W_S32 W_ThreadCreate(W_ST_ThreadTask *pstThreadID, W_THREADFUNC pfThreadFunc, W_S32 s32Priority, 
												W_S32 s32StackSize, W_VOID *pvArg);
W_BOOL W_ThreadIsAlive(W_ST_ThreadTask stThreadID, W_S32 s32MTimeout);
W_S32 W_ThreadKill(W_ST_ThreadTask stThreadID, W_S32 s32MTimeout);

W_VOID W_ThreadGetVer(W_CHAR* pcVerStr, W_U32 u32StrLen);


typedef W_S32 (*W_THREADPORCFUNC )(W_VOID *);
typedef void* W_ThreadPool;
typedef void* W_ThreadPoolThread;

W_ThreadPool W_ThreadpoolCreat(W_CHAR* pcThreadpoolName,W_S32 s32MaxThread, W_S32 s32MaxIdle, W_S32 s32ThreadStackSize);
W_S32 W_ThreadpoolDestroy(W_ThreadPool phThreadPool);
W_ThreadPoolThread W_ThreadpoolGetIdleThread(W_ThreadPool phThreadPool);
W_S32 W_ThreadpoolWakeUpIdleThread(W_ThreadPoolThread phThread, W_THREADPORCFUNC pfThreadProcfunc, W_VOID* pvThreadParam);
W_S32 W_ThreadpoolGetBusyThread(W_ThreadPool phThreadPool, pthread_t *threadTasks, int maxTask);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */
	
#endif /* _W_THREAD_H_ */

