/**
* @file			w_thread.c
* @brief		万店掌线程库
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

#include "w_thread.h"
#include "w_errcode.h"
#include "w_sys.h"

#include <signal.h>
#include <errno.h>
#include <stdio.h>
#include <unistd.h>






#define W_THREAD_DEF_TIMEOUT			3000	//3000ms

W_VOID W_ThreadGetVer(W_CHAR* pcVerStr, W_U32 u32StrLen)
{
	if(pcVerStr && (u32StrLen > 0)){
		snprintf(pcVerStr, u32StrLen, "%s %s", W_THREAD_LIB_VERSION, BUILD_INFO);
	}
	return ;
}


W_S32 W_ThreadCreate(W_ST_ThreadTask *pstThreadID, W_THREADFUNC pfThreadFunc, W_S32 s32Priority, 
												W_S32 s32StackSize, W_VOID *pvArg)
{
	W_S32 s32Status =0;
	pthread_attr_t stThreadAttr;
	struct sched_param stSchedprm;
	
	if(NULL == pstThreadID || NULL == pfThreadFunc){
		return W_ERR_COMM_ILLEGAL_PARAM;
	}
	
	s32Status = pthread_attr_init(&stThreadAttr);
	if(s32Status) {
		return W_ERR_COMM_INIT;
	}
	
	if (s32StackSize){
		pthread_attr_setstacksize(&stThreadAttr, s32StackSize);
	}
		
	s32Status |= pthread_attr_setinheritsched(&stThreadAttr, PTHREAD_EXPLICIT_SCHED);
	s32Status |= pthread_attr_setschedpolicy(&stThreadAttr, SCHED_OTHER);
	s32Status |= pthread_attr_setdetachstate(&stThreadAttr, PTHREAD_CREATE_DETACHED);
	
	if(s32Priority>sched_get_priority_max(SCHED_OTHER)){
		s32Priority=sched_get_priority_max(SCHED_OTHER);
	}
	else if (s32Priority<sched_get_priority_min(SCHED_OTHER)){
		s32Priority=sched_get_priority_min(SCHED_OTHER);
	}

	stSchedprm.sched_priority = s32Priority;
	s32Status |= pthread_attr_setschedparam(&stThreadAttr, &stSchedprm);
	if(s32Status) {
		goto ERR;
	}
	
	s32Status = pthread_create(pstThreadID, &stThreadAttr, pfThreadFunc, pvArg);
	if(s32Status) {
		goto ERR;
	}
	pthread_attr_destroy(&stThreadAttr);
	return W_SUCC;
ERR:
	pthread_attr_destroy(&stThreadAttr);
	return W_FAIL;
}

W_BOOL W_ThreadIsAlive(W_ST_ThreadTask stThreadID, W_S32 s32MTimeout)
{
	W_S32 s32Ret = 0;
	W_S32 s32Timecount = 0;
	if(s32MTimeout > 0){
		s32Timecount = (((s32MTimeout/10)*10) < 10) ? 10: ((s32MTimeout/10)*10);
	}
	do{
		s32Ret = pthread_kill(stThreadID, 0);
		if(s32Ret == ESRCH){
			return W_FALSE;
		}
		if(0 == s32Timecount){
			return W_TRUE;
		}
		W_SysMSleep(10);
		s32Timecount -= 10;
	}while(s32Timecount >= 0);
	return W_TRUE;
}


W_S32 W_ThreadKill(W_ST_ThreadTask stThreadID, W_S32 s32MTimeout)
{
	W_S32 s32Timecount = 0;
	W_S32 s32Timeout = s32MTimeout;

	if(!W_ThreadIsAlive(stThreadID, 0)){
		return W_SUCC;
	}
	if(s32MTimeout <= 0){
		s32Timeout = W_THREAD_DEF_TIMEOUT;
	}
	s32Timecount = (((s32Timeout/10)*10) < 10)?10:((s32Timeout/10)*10);
	pthread_cancel(stThreadID);
	do{
		W_SysMSleep(10);
		s32Timecount -= 10;
		if(!W_ThreadIsAlive(stThreadID, 0)){
			return W_SUCC;
		}
	}while(s32Timecount > 0);
	return W_FAIL;
}

