#include "w_thread.h"
#include "w_sys.h"
#include "w_errcode.h"


#include <sys/ipc.h>
#include <sys/msg.h>
#include <string.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/prctl.h>
#include <unistd.h>



#define OVO_THREADPOOL_MAX_THREADNUM				30000	//on 32bit system, the pid-max is 32768

#define OVO_THREADPOOL_MSGQUEUE						"/tmp/ovoThreadpoolMsgQueue"
#define OVO_THREADPOOL_MSG_TYPE_ADD_IDLE			1

#define OVO_THREAD_STATUS_IDLE						0
#define OVO_THREAD_STATUS_BUSY						1
#define OVO_THREADPOOL_WAIT_TIMEOUT					10000	//10s
#define OVO_THREADPOOL_LOOP_WAIT					10		//10ms

#if 0
#define OVO_THREADPOOL_LOG_FILE						"/var/log/ovoThreadpool.log"
#define OVO_THREADPOOL_MAX_LOG_FILESIZE				0x40000				//4MB

#define OVO_THREADPOOL_LOG_LVL_ERR					OVO_LOG_LEVEL_ERR
#define OVO_THREADPOOL_LOG_LVL_WRN					OVO_LOG_LEVEL_WRN
#define OVO_THREADPOOL_LOG_LVL_INF					OVO_LOG_LEVEL_INF
#define OVO_THREADPOOL_LOG_LVL_DBG					OVO_LOG_LEVEL_DBG
#define OVO_THREADPOOL_LOG_LVL_MAX					OVO_LOG_LEVEL_MAX

#endif

#define OVO_THREADPOOLPrt(x, args...)				printf(x, ##args)
#define OVO_THREADPOOLPrt2F(x, args...)				printf(x, ##args)

#define OVO_THREADPOOL_MAX_NAME_LEN					15
#define OVO_THREADPOOL_DEF_NAME						"ovoThrPool"

#define OVO_THREADPOOL_MSGQUEUE_PATH				"/tmp"
#define OVO_THREADPOOL_MSGQUEUE_MAX_LEN				(128)

typedef struct S_OVOThreadpoolMsg{
	long type;
	int nodeID;
	int status;
}OVOThreadpoolMsg;

typedef struct S_OVOThreadInfo{
	int status;
	char name[OVO_THREADPOOL_MAX_NAME_LEN + 1];
	pthread_t threadID;
	pthread_cond_t cond;
    pthread_mutex_t mutex;
	W_THREADPORCFUNC proc;
	void* param;
}OVOThreadInfo;

typedef struct S_OVOThreadpoolNode{
	OVOThreadInfo info;
	int manageMsgID;
	struct S_OVOThreadpoolNode *prev;
	struct S_OVOThreadpoolNode *next;
}OVOThreadpoolNode;

typedef struct S_OVOThreadpoolList{
	int num;
	OVOThreadpoolNode *head;
	OVOThreadpoolNode *tail;
	pthread_mutex_t mutex;
}OVOThreadpoolList;

typedef struct S_OVOThreadpoolHandler{
	int term;
	int maxThread;
	int maxIdle;
	int threadStackSize;
	char name[OVO_THREADPOOL_MAX_NAME_LEN - 5 + 1 ];

	int totalThreadNum;
	int *threadTable;
	
	pthread_t manageThreadID;
	char manageThreadName[OVO_THREADPOOL_MAX_NAME_LEN + 1];
	int manageMsgID;

	OVOThreadpoolList idleThreadList;
}OVOThreadpoolHandler;

static OVOThreadpoolNode* creatThreadpoolNode(int msgID)
{
	OVOThreadpoolNode *node = NULL;
	int mutexInited = 0;
	int conInited = 0;
	node = (OVOThreadpoolNode *)malloc(sizeof(OVOThreadpoolNode));
	if(NULL == node){
		goto EXIT;
	}
	memset(node, 0, sizeof(OVOThreadpoolNode));
	if(pthread_mutex_init(&(node->info.mutex), NULL)!=0){
		goto EXIT;
	}
	mutexInited = 1;
	if(pthread_cond_init(&(node->info.cond), NULL)!=0){
		goto EXIT;
	}
	conInited = 1;
	
	node->info.status = OVO_THREAD_STATUS_IDLE;
	node->manageMsgID = msgID;
	return node;
EXIT:
	if(node){
		if(mutexInited){
			pthread_mutex_destroy(&node->info.mutex);
		}
		if(conInited){
			pthread_cond_destroy(&node->info.cond);
		}
		free(node);
	}
	return NULL;
}

static int freeThreadpoolNode(OVOThreadpoolNode *node)
{
	pthread_mutex_destroy(&node->info.mutex);
	pthread_cond_destroy(&node->info.cond);
	free(node);
	return 0;
}
static int addIdleNode(OVOThreadpoolHandler *handler, OVOThreadpoolNode *node)
{
	OVOThreadpoolNode *tmp = NULL;
	pthread_mutex_lock(&(handler->idleThreadList.mutex));
	if(NULL == handler->idleThreadList.head){
		handler->idleThreadList.head = handler->idleThreadList.tail = node;
		handler->idleThreadList.head->prev = handler->idleThreadList.head->next = NULL;
		handler->idleThreadList.tail->prev = handler->idleThreadList.tail->next = NULL;
	}
	else{
		tmp = handler->idleThreadList.tail;
		handler->idleThreadList.tail->next = node;
		
		handler->idleThreadList.tail = node;
		handler->idleThreadList.tail->prev = tmp;
		handler->idleThreadList.tail->next = NULL;
	}
	handler->idleThreadList.num++;
	pthread_mutex_unlock(&(handler->idleThreadList.mutex));
	return 0;
}

static void* threadpoolThread(void *param)
{
	OVOThreadpoolNode *node = (OVOThreadpoolNode *)param;
	OVOThreadpoolMsg threadMsg;
	int needSendMsg = 0;
	prctl(PR_SET_NAME, node->info.name, 0, 0, 0);
	
	memset(&threadMsg, 0, sizeof(threadMsg));
	threadMsg.type = OVO_THREADPOOL_MSG_TYPE_ADD_IDLE;
	threadMsg.nodeID = (int)node;
	threadMsg.status = OVO_THREAD_STATUS_IDLE;
	
	while(1){
		pthread_mutex_lock(&(node->info.mutex));
		
		if(needSendMsg){
			msgsnd(node->manageMsgID, &threadMsg, sizeof(threadMsg), IPC_NOWAIT);
			needSendMsg = 0;
		}
		pthread_cond_wait(&(node->info.cond), &(node->info.mutex));
		node->info.status = OVO_THREAD_STATUS_BUSY;
		pthread_mutex_unlock(&(node->info.mutex));
		
		//LOG_DEBUG_MSG("threadID:%d,%s running\n", (int)node->info.threadID, node->info.name);
		node->info.proc(node->info.param);
		
		node->info.status = OVO_THREAD_STATUS_IDLE;
		needSendMsg = 1;
	}
	pthread_exit(NULL);
}

static int createIdleThread(OVOThreadpoolHandler *handler)
{
	OVOThreadpoolNode *node = NULL;
	node = creatThreadpoolNode(handler->manageMsgID);
	if(NULL == node){
		goto EXIT;
	}
	snprintf(node->info.name, sizeof(node->info.name), "%s%05d", handler->name, handler->totalThreadNum);
	node->info.name[sizeof(node->info.name)-1]='\0';
	
	if(W_ThreadCreate(&node->info.threadID, threadpoolThread, W_THREAD_DEF_PRIORITY, handler->threadStackSize, node) != W_SUCC){
		freeThreadpoolNode(node);
		goto EXIT;
	}
	handler->threadTable[handler->totalThreadNum] = (int)node;
	handler->totalThreadNum++;
	addIdleNode(handler, node);
	return 0;
EXIT:
	return -1;
}

static int threadpoolFreeAllThreads(OVOThreadpoolHandler *handler)
{
	int i = 0;
	OVOThreadpoolNode *node = NULL;
	for(i = 0; i < handler->totalThreadNum; i++){
		node =(OVOThreadpoolNode *) handler->threadTable[i];
		W_ThreadKill(node->info.threadID, OVO_THREADPOOL_WAIT_TIMEOUT);
		freeThreadpoolNode(node);
	}
	handler->totalThreadNum = 0;
	return 0;
}

static int cleanHandler(OVOThreadpoolHandler *handler, int mutexInited)
{
	if(handler->threadTable){
		free(handler->threadTable);
	}
	if(mutexInited){
		pthread_mutex_destroy(&(handler->idleThreadList.mutex));
	}
	
	if(handler->manageMsgID > 0){
		W_MsgDestroyMsgID(handler->manageMsgID);
	}
	memset(handler, 0, sizeof(OVOThreadpoolHandler));
	free(handler);
	return 0;
}
static void* OVOThreadpoolManageThread(void *param)
{
	int i = 0;
	int ret = 0;
	int creatThreadNum = 0;
	int stopCreatThread = 0;
	OVOThreadpoolNode *node = NULL;
	OVOThreadpoolMsg threadMsg;
	OVOThreadpoolHandler *handler = (OVOThreadpoolHandler *)param;
	prctl(PR_SET_NAME, handler->manageThreadName, 0, 0, 0);
	while(!handler->term){
		while(!handler->term){
			ret = msgrcv(handler->manageMsgID, &threadMsg, sizeof(threadMsg), 0, IPC_NOWAIT);
			if(ret < 0){
				if(EINTR == errno|| EAGAIN == errno || ENOMSG == errno)
				{
					break;
				}
				else{
					goto EXIT;
				}
			}
			else if(0 == ret){
				break;
			}
			else{
				if(OVO_THREADPOOL_MSG_TYPE_ADD_IDLE == threadMsg.type && OVO_THREAD_STATUS_IDLE == threadMsg.status){
					node = (OVOThreadpoolNode *)threadMsg.nodeID;
					addIdleNode(handler,node);
				}
			}
		}

		//��Ҫʼ�ձ����������̣߳���ͻ����������
		if(handler->totalThreadNum < handler->maxThread&& !stopCreatThread){
			creatThreadNum = (handler->maxIdle - handler->idleThreadList.num);
			if(creatThreadNum > 0){
				for(i = 0; i < creatThreadNum; i++){
					if(handler->term){
						goto EXIT;
					}
					if(createIdleThread(handler)<0){
						stopCreatThread = 1;
						break;
					}
				}
			}
		}
		
		W_SysMSleep(OVO_THREADPOOL_LOOP_WAIT);
	}
EXIT:
	//OVO_THREADPOOLPrt2F(OVO_THREADPOOL_LOG_LVL_DBG, " manage thread exit\n");
	threadpoolFreeAllThreads(handler);
	cleanHandler(handler, 0);
	pthread_exit(NULL);
}
W_ThreadPool W_ThreadpoolCreat(W_CHAR* pcThreadpoolName,W_S32 s32MaxThread, W_S32 s32MaxIdle, W_S32 s32ThreadStackSize)
{	
	int i = 0;
	int mutexInited = 0;
	OVOThreadpoolHandler *handler = NULL;
	W_CHAR cTPMsgQueueName[OVO_THREADPOOL_MSGQUEUE_MAX_LEN]  = {0};

	if(s32MaxThread <= 0 || s32MaxIdle < 0 || s32MaxThread > OVO_THREADPOOL_MAX_THREADNUM){
		return NULL;
	}
	

	handler = (OVOThreadpoolHandler *)malloc(sizeof(OVOThreadpoolHandler));
	if(NULL == handler){
		OVO_THREADPOOLPrt2F("fail to malloc mem for threadpool with maxThread=%d, maxIdle=%d, threadStackSize=%d\n",s32MaxThread, s32MaxIdle, s32ThreadStackSize);
		//LOG_ERROR_MSG("fail to malloc mem for threadpool with maxThread=%d, maxIdle=%d, threadStackSize=%d\n",maxThread, maxIdle, threadStackSize);
		return NULL;
	}
	
	memset(handler, 0, sizeof(OVOThreadpoolHandler));
	handler->maxThread = s32MaxThread;
	if(0 == s32MaxIdle || s32MaxIdle > s32MaxThread){
		s32MaxIdle = s32MaxThread/10;
		if(0 == s32MaxIdle){
			s32MaxIdle = 1;
		}
	}
	handler->maxIdle = s32MaxIdle;
	if(s32ThreadStackSize > 0){
		handler->threadStackSize = s32ThreadStackSize;
	}
	if(pcThreadpoolName){
		strncpy(handler->name, pcThreadpoolName, sizeof(handler->name));
		handler->name[sizeof(handler->name)-1]='\0';
	}
	else{
		strncpy(handler->name, OVO_THREADPOOL_DEF_NAME, sizeof(handler->name));
		handler->name[sizeof(handler->name)-1]='\0';
	}
	snprintf(handler->manageThreadName, sizeof(handler->manageThreadName), "%sMgr", handler->name);
	handler->manageThreadName[sizeof(handler->manageThreadName)-1]='\0';

	snprintf(cTPMsgQueueName, sizeof(cTPMsgQueueName), "%s/%s_MsgQueue", OVO_THREADPOOL_MSGQUEUE_PATH, handler->name);
	handler->manageMsgID = W_MsgCreatMsgQueue(handler->maxIdle*sizeof(OVOThreadpoolMsg)*2, (char *)cTPMsgQueueName);
	if(handler->manageMsgID < 0){
		OVO_THREADPOOLPrt2F("fail to creat msg queue of %s,  error=%s\n",cTPMsgQueueName, strerror(errno));
		//LOG_ERROR_MSG("fail to creat msg queue of %s,  error=%s\n",OVO_THREADPOOL_MSGQUEUE, strerror(errno));
		goto CLEAN_EXIT;
	}
	
	if(pthread_mutex_init(&(handler->idleThreadList.mutex), NULL)!=0){
		OVO_THREADPOOLPrt2F("fail to init mutex of idleThreadList\n");
		//LOG_ERROR_MSG("fail to init mutex of idleThreadList\n");
		goto CLEAN_EXIT;
	}
	mutexInited = 1;
	
	handler->threadTable = (int*)malloc(sizeof(int)*handler->maxThread);
	if(NULL == handler->threadTable){
		OVO_THREADPOOLPrt2F("fail to malloc mem for threadTable with maxThread=%d\n", handler->maxThread);
		//LOG_ERROR_MSG("fail to malloc mem for threadTable with maxThread=%d\n", handler->maxThread);
		goto CLEAN_EXIT;
	}
	for(i = 0; i < handler->maxIdle; i++){
		if(createIdleThread(handler)<0){
			OVO_THREADPOOLPrt2F("fail to creat %d idle thread\n", i);
			//LOG_ERROR_MSG("fail to creat %d idle thread\n", i);
			goto CLEAN_EXIT;
		}
		
//		LOG_DEBUG_MSG("success to creat %d idle thread\n", i);
	}
	if(W_ThreadCreate(&handler->manageThreadID, OVOThreadpoolManageThread, W_THREAD_DEF_PRIORITY, 0, handler) != W_SUCC){
		OVO_THREADPOOLPrt2F("fail to creat manage thread\n");
		//LOG_ERROR_MSG("fail to creat manage thread\n");
		goto CLEAN_EXIT;
	}
	OVO_THREADPOOLPrt2F("success to creat threadpool with maxThread=%d, maxIdle=%d, threadStackSize=%d\n",s32MaxThread, s32MaxIdle, s32ThreadStackSize);
	//LOG_DEBUG_MSG("success to creat threadpool with maxThread=%d, maxIdle=%d, threadStackSize=%d\n",maxThread, maxIdle, threadStackSize);
	return (W_ThreadPool)handler;
CLEAN_EXIT:
	if(handler){
		threadpoolFreeAllThreads(handler);
		cleanHandler(handler, mutexInited);
	}
	if(W_SysIsFileExist(OVO_THREADPOOL_MSGQUEUE)){
		unlink(OVO_THREADPOOL_MSGQUEUE);
	}
	return NULL;
}
W_S32 W_ThreadpoolDestroy(W_ThreadPool phThreadPool)
{
	OVOThreadpoolHandler *pHandler = (OVOThreadpoolHandler *)phThreadPool;
	if(NULL == pHandler){
		return W_ERR_COMM_ILLEGAL_PARAM;
	}

	pHandler->term = 1;
	if(W_ThreadIsAlive(pHandler->manageThreadID, OVO_THREADPOOL_WAIT_TIMEOUT)){
		//OVO_THREADPOOLPrt2F(OVO_THREADPOOL_LOG_LVL_ERR, "fail to wait threadpool manage thread exit, need kill it\n");
		W_ThreadKill(pHandler->manageThreadID, OVO_THREADPOOL_WAIT_TIMEOUT);
		
		threadpoolFreeAllThreads(pHandler);
		cleanHandler(pHandler, 1);
	}
	if(W_SysIsFileExist(OVO_THREADPOOL_MSGQUEUE)){
		unlink(OVO_THREADPOOL_MSGQUEUE);
	}
	return W_SUCC;
}
W_ThreadPoolThread W_ThreadpoolGetIdleThread(W_ThreadPool phThreadPool)
{
	OVOThreadpoolNode *node = NULL;
	OVOThreadpoolHandler *pHandler = (OVOThreadpoolHandler *)phThreadPool;
	if(NULL == phThreadPool){
		return NULL;
	}
	
	pthread_mutex_lock(&(pHandler->idleThreadList.mutex));
	
	if(pHandler->idleThreadList.num > 0){
		node = pHandler->idleThreadList.head;
		if(pHandler->idleThreadList.head->next != NULL){
			pHandler->idleThreadList.head = pHandler->idleThreadList.head->next;
			pHandler->idleThreadList.head->prev = NULL;
		}
		else{
			pHandler->idleThreadList.head = pHandler->idleThreadList.tail = NULL;
		}
		
		pHandler->idleThreadList.num--;
	}
	pthread_mutex_unlock(&(pHandler->idleThreadList.mutex));
	if(node){
		return (W_ThreadPoolThread)node;
	}
	return NULL;
}
W_S32 W_ThreadpoolWakeUpIdleThread(W_ThreadPoolThread phThread, W_THREADPORCFUNC pfThreadProcfunc, W_VOID* pvThreadParam)
{
	OVOThreadpoolNode *node = NULL;
	if(NULL == phThread || NULL == pfThreadProcfunc){
		return W_ERR_COMM_ILLEGAL_PARAM;
	}
	
	node = (OVOThreadpoolNode*)phThread;
	node->info.proc = pfThreadProcfunc;
	node->info.param = pvThreadParam;
	
	pthread_mutex_lock(&node->info.mutex);
	pthread_cond_signal(&node->info.cond);
	pthread_mutex_unlock(&node->info.mutex);
	return W_SUCC;
}


W_S32 W_ThreadpoolGetBusyThread(W_ThreadPool phThreadPool, pthread_t *threadTasks, int maxTask)
{
	OVOThreadpoolHandler *pHandler = (OVOThreadpoolHandler *)phThreadPool;
	if(NULL == pHandler){
		return W_ERR_COMM_ILLEGAL_PARAM;
	}

	OVOThreadpoolNode *node = NULL;

	int i, taskIdx;
	taskIdx = 0;
	for (i = 0; i < pHandler->totalThreadNum; i++) {
		node = (OVOThreadpoolNode *) pHandler->threadTable[i];
		if (taskIdx < maxTask && OVO_THREAD_STATUS_BUSY == node->info.status) {
			if (NULL != threadTasks) {
				threadTasks[taskIdx] = node->info.threadID;	
			}
			taskIdx++;
		}
	}

	return taskIdx;
}