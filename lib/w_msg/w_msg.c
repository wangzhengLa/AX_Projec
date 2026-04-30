/**
* @file			w_msg.c
* @brief		万店掌消息通讯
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
#define _GNU_SOURCE
#include "w_type.h"
#include "w_msg.h"
#include "w_sys.h"
#include "w_thread.h"
#include "w_net.h"
#include "w_errcode.h"

#include <arpa/inet.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <fcntl.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/un.h>
#include <sys/sendfile.h>
#include <arpa/nameser.h>
#include <resolv.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <signal.h>
#include <mqueue.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <errno.h>
#include <pthread.h>




#define W_MSGSVR_MAX_RECV_BUF_LEN				(0x80000) 	///< 512KB
#define W_MSGSVR_DEF_TIMEOUT					1000	//1s	
#define W_MSGSVR_DEF_RECV_TIMEOUT				100		//100


#define WMsgDbgPrt(x, args...)		printf(x, ##args)
#define WMsgErrPrt(x, args...)		printf(x, ##args)

typedef struct W_MsgServer_ST{
	W_BOOL bTerm;
	W_S32 s32ListenSocket;
	W_U32 u32MaxConn;
	W_ST_ThreadTask stThreadID;
	W_ST_ThreadTask *stCliThreadIDs;
	W_VOID *pvUserParam;
	W_MsgLocalSocketServerMsgProcFunc pfMsgProcFunc;
}W_ST_MSGServer;



typedef struct W_MsgCliProc_ST{
	W_S32 s32CliSocket;
	W_S32 s32CliIdx;
	W_ST_ThreadTask stThreadID;
	W_VOID *pvUserParam;
	W_ST_MSGServer* pstServer;
	W_MsgLocalSocketServerMsgProcFunc pfMsgProcFunc;
}W_ST_MsgCliProc;



W_VOID* W_MsgServerCliProcTaskMain(W_VOID *pvArg)
{
	W_ST_MsgCliProc *pstCliProc = (W_ST_MsgCliProc *)pvArg;
	W_ST_MSGServer *pstServer = pstCliProc->pstServer;
	W_ST_MsgHdr stMsgHdr;
	W_U8* pu8Recv = (W_U8*)&stMsgHdr;
	W_S32 s32RecvLen = 0;
	struct epoll_event stEpv;
	struct epoll_event stEvents;
	W_S32 s32EpollFd = 0;
	W_S32 s32Nfds = 0;
	W_BOOL bNeedMsgHdr = W_TRUE;
	W_S32 s32NeedRecvLen = sizeof(W_ST_MsgHdr);
	W_U8 *pu8MsgBuf = NULL;
	W_S32 s32Ret = 0;
		
	s32EpollFd = epoll_create(1);
	if(s32EpollFd < 0){
		goto EXIT;
	}
	memset(&stEpv, 0, sizeof(struct epoll_event));	
	stEpv.data.fd = pstCliProc->s32CliSocket;
	stEpv.events = EPOLLIN;
	if(epoll_ctl(s32EpollFd, EPOLL_CTL_ADD, pstCliProc->s32CliSocket, &stEpv) < 0){
		goto EXIT;
	}
	//WMsgDbgPrt("In\n");

	memset(&stEvents, 0, sizeof(stEvents));
	while(!pstServer->bTerm){
		
		s32Nfds = epoll_wait(s32EpollFd, &stEvents, 1, W_MSGSVR_DEF_TIMEOUT);
		if(s32Nfds > 0){
				if(stEvents.data.fd != pstCliProc->s32CliSocket){
					goto EXIT;
				}
				s32Ret= recv(pstCliProc->s32CliSocket, pu8Recv + s32RecvLen, s32NeedRecvLen - s32RecvLen, MSG_DONTWAIT);
				if(s32Ret < 0){
					if(EINTR == errno || EAGAIN == errno){
						W_SysMSleep(W_MSGSVR_DEF_RECV_TIMEOUT);
						continue;
					}
					else{
						goto EXIT;	
					}
				}
				else if(0 == s32Ret){
					goto EXIT;
				}
				else{
					s32RecvLen += s32Ret;
					if(s32NeedRecvLen == s32RecvLen){
						if(bNeedMsgHdr){
							stMsgHdr.u32Type = ntohl(stMsgHdr.u32Type);
							stMsgHdr.u32Length = ntohl(stMsgHdr.u32Length);
							if(stMsgHdr.u32Length > W_MSGSVR_MAX_RECV_BUF_LEN ){
								goto EXIT;
							}

							if (NULL == pu8MsgBuf && stMsgHdr.u32Length > 0) {
								pu8MsgBuf = (W_U8 *)W_Malloc(stMsgHdr.u32Length);
								if(!pu8MsgBuf){
									goto EXIT;
								}
							}
							pu8Recv = pu8MsgBuf;
							s32NeedRecvLen = stMsgHdr.u32Length;
							s32RecvLen = 0;
							bNeedMsgHdr = W_FALSE;
							if(0 == s32NeedRecvLen){
								pu8Recv = (W_U8*)&stMsgHdr;
								s32NeedRecvLen = sizeof(stMsgHdr);
								bNeedMsgHdr = W_TRUE;
								if(pstServer->pfMsgProcFunc(pstCliProc->s32CliSocket, stMsgHdr.u32Type, 
																		0, NULL,pstCliProc->pvUserParam)< 0){
									goto EXIT;
								}
							}
						}
						else{
							pu8Recv = (W_U8*)&stMsgHdr;
							s32NeedRecvLen = sizeof(stMsgHdr);
							bNeedMsgHdr = W_TRUE;
							if(pstServer->pfMsgProcFunc(pstCliProc->s32CliSocket, stMsgHdr.u32Type, 
																	stMsgHdr.u32Length, pu8MsgBuf, pstCliProc->pvUserParam)< 0){
								goto EXIT;
							}
							if (pu8MsgBuf) {
								free(pu8MsgBuf);
								pu8MsgBuf = NULL;
							}
						}
					}
				}
			}
			else if(s32Nfds < 0){
				if(EINTR == errno){ 		
					W_SysMSleep(W_MSGSVR_DEF_RECV_TIMEOUT);
					continue;		
				}
				goto EXIT;
			}
		}
	EXIT:
		//WMsgDbgPrt("out\n");
		if(pstCliProc->s32CliSocket){
			close(pstCliProc->s32CliSocket);
		}
		if(s32EpollFd > 0){
			close(s32EpollFd);
		}
		if(pu8MsgBuf){
			free(pu8MsgBuf);
		}

		pstCliProc->pstServer->stCliThreadIDs[pstCliProc->s32CliIdx] = 0;
		free(pstCliProc);
		pthread_exit(NULL);
}

static W_S32 W_FindEmptyCliIdx(W_ST_MSGServer *pstServer)
{
	int i = 0;
	for (i = 0; i < pstServer->u32MaxConn; i++) {
		if (pstServer->stCliThreadIDs[i] == 0) {
			return i;
		}
	}

	return -1;
}

static W_S32 W_JoinCliThread(W_ST_MSGServer *pstServer)
{
	int i = 0;
	for (i = 0; i < pstServer->u32MaxConn; i++) {
		if (pstServer->stCliThreadIDs[i] != 0) {
			W_ThreadKill(pstServer->stCliThreadIDs[i], 3000);
		}
	}

	return 0;
}

static W_S32 W_MsgCreatCliProcThread(W_ST_MSGServer* pstServer, W_S32 s32CliSocket, 
									W_MsgLocalSocketServerMsgProcFunc pfMsgProcFunc, W_VOID *pvUserParam)
{
	W_S32 s32Ret = 0;
	W_S32 s32CliIdx = 0;
	W_ST_MsgCliProc *pstCliArg = NULL;

	s32CliIdx = W_FindEmptyCliIdx(pstServer);
	if (s32CliIdx < 0) {
		return W_FAIL;
	}

	pstCliArg = (W_ST_MsgCliProc*)W_Malloc(sizeof(W_ST_MsgCliProc));
	if(NULL == pstCliArg){
		goto EXIT;
	}
	pstCliArg->pvUserParam = pvUserParam;
	pstCliArg->s32CliSocket = s32CliSocket;
	pstCliArg->pfMsgProcFunc = pfMsgProcFunc;
	pstCliArg->pstServer = pstServer;
	pstCliArg->s32CliIdx = s32CliIdx;
	s32Ret = W_ThreadCreate(&pstServer->stCliThreadIDs[s32CliIdx], W_MsgServerCliProcTaskMain, W_THREAD_DEF_PRIORITY, 0, pstCliArg);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}	
	return W_SUCC;
EXIT:
	if(pstCliArg){
		close(s32CliSocket);
		free(pstCliArg);
	}
	return W_FAIL;
}

W_VOID* W_MsgServerListenTaskMain(W_VOID *pvArg)
{
	W_ST_MSGServer *pstMsgSvr = (W_ST_MSGServer *)pvArg;

    char acThreadName[64]={0};
    snprintf(acThreadName, sizeof(acThreadName)-1, "IPC_MSG");
    pthread_setname_np(pthread_self(), acThreadName);

    struct epoll_event stEpv;
    struct epoll_event* pstEvents = NULL;
	W_S32 s32EpollFd = 0;
    W_S32 s32Nfds = 0;
	
    W_S32 s32Idx = 0;
    socklen_t stAddrLen = sizeof(struct sockaddr_in);
    struct sockaddr stAddr;
    W_S32 s32CliFd = 0;

    s32EpollFd = epoll_create(pstMsgSvr->u32MaxConn);
    if(s32EpollFd < 0){
        goto EXIT;
    }
    memset(&stEpv, 0, sizeof(struct epoll_event));
    stEpv.data.fd = pstMsgSvr->s32ListenSocket;
    stEpv.events  = EPOLLIN;
    if(epoll_ctl(s32EpollFd, EPOLL_CTL_ADD, pstMsgSvr->s32ListenSocket, &stEpv) < 0){
        goto EXIT;
    }

    pstEvents = (struct epoll_event*)W_Malloc(pstMsgSvr->u32MaxConn*sizeof(struct epoll_event));
    if(NULL == pstEvents){
        goto EXIT;
    }
	
    while(pstMsgSvr->bTerm != W_TRUE){
        s32Nfds = epoll_wait(s32EpollFd, pstEvents, pstMsgSvr->u32MaxConn, W_MSGSVR_DEF_TIMEOUT);
        if(s32Nfds > 0){
            for(s32Idx = 0; s32Idx < s32Nfds; s32Idx++){
                if(pstEvents[s32Idx].data.fd != pstMsgSvr->s32ListenSocket){
                    continue;
                }
                bzero(&stAddr, sizeof(stAddr));
                s32CliFd = accept(pstMsgSvr->s32ListenSocket, (struct sockaddr *)&stAddr, &stAddrLen);
                if(s32CliFd < 0){
                    continue;
                }
				//WMsgDbgPrt("accept new connection:%d\n", s32CliFd);
                W_MsgCreatCliProcThread(pstMsgSvr, s32CliFd, pstMsgSvr->pfMsgProcFunc, pstMsgSvr->pvUserParam);
            }
        }else if(s32Nfds < 0){
            if(EINTR == errno){
                continue;
            }
            goto EXIT;
        }
    }
EXIT:
	W_JoinCliThread(pstMsgSvr);

    if(s32EpollFd > 0){
        close(s32EpollFd);
    }
    if(pstEvents){
        free(pstEvents);
    }
    pstMsgSvr->stThreadID = 0;
    pthread_exit(NULL);	
}

W_HandlerMsgLocalSocketServer W_MsgLocalSocketServerSetup(W_CHAR* pcServerName, W_U32 u32MaxConn, 
												W_MsgLocalSocketServerMsgProcFunc pfMsgProcFunc, W_VOID *pvUserParam)

{
	W_S32 s32Ret = 0;
	W_ST_MSGServer *pstMsgSvr = NULL;
	pstMsgSvr = (W_ST_MSGServer *)W_Malloc(sizeof(W_ST_MSGServer));

	
	pstMsgSvr->s32ListenSocket = W_NetCreatLocalTCPServerSocket(pcServerName, u32MaxConn);
	if(pstMsgSvr->s32ListenSocket < 0){		
		goto EXIT;
	}
	pstMsgSvr->u32MaxConn = u32MaxConn;
	pstMsgSvr->pvUserParam = pvUserParam;
	pstMsgSvr->pfMsgProcFunc = pfMsgProcFunc;
	pstMsgSvr->stCliThreadIDs = W_Malloc(sizeof(W_ST_ThreadTask) * u32MaxConn);
	s32Ret = W_ThreadCreate(&pstMsgSvr->stThreadID, W_MsgServerListenTaskMain, W_THREAD_DEF_PRIORITY, 0, pstMsgSvr);
	if(s32Ret != W_SUCC){
		goto EXIT;
	}
	return (W_HandlerMsgLocalSocketServer)pstMsgSvr;
EXIT:
	if(pstMsgSvr != NULL){
		free(pstMsgSvr);
	}
	return NULL;
}

W_S32 W_MsgLocalSocketServerTeardown(W_HandlerMsgLocalSocketServer phServer)
{
	if(phServer){
		W_ST_MSGServer *pstMsgSvr = (W_ST_MSGServer *) phServer;
		pstMsgSvr->bTerm = W_TRUE;
		if (pstMsgSvr->stThreadID) {
			W_ThreadKill(pstMsgSvr->stThreadID, 3000);
		}

		if (pstMsgSvr->stCliThreadIDs) {
			free(pstMsgSvr->stCliThreadIDs);
		}
		free(pstMsgSvr);

		return W_SUCC;
	}

	return W_FAIL;
}

W_S32 W_MsgLocalSocketSend(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen, W_U8* pu8MsgData)
{
	struct iovec stIov[2];
	W_ST_MsgHdr stMsgHdr;
	W_S32 s32IovCnt = 1;

	if((pu8MsgData && u32MsgDataLen <=0) || (!pu8MsgData && u32MsgDataLen > 0)){
		return W_ERR_COMM_ILLEGAL_PARAM;
	}
	stMsgHdr.u32Type = htonl(u32MsgType);
	stMsgHdr.u32Length = htonl(u32MsgDataLen);
		
	
	stIov[0].iov_base = &stMsgHdr;
	stIov[0].iov_len = sizeof(W_ST_MsgHdr);
	
	if(pu8MsgData){
		stIov[1].iov_base = pu8MsgData;
		stIov[1].iov_len = u32MsgDataLen;
		s32IovCnt = 2;
	}
	
	if(W_SysWritev(s32PeerSocket,stIov,s32IovCnt) != W_SUCC){
		return W_FAIL;
	}
	return W_SUCC;
}


#define W_MSG_RECV_CHK_TIMEOUT()			do{\
												if(bNeedCheckTimeout){\
													if(W_SysGetPassedTime(lActiveTime) > s32Timeout){\
														s32Ret = W_ERR_COMM_TIMEOUT;\
														goto EXIT;\
													}\
												}\
											}while(0)

W_S32 W_MsgLocalMsgRecv(W_S32 s32PeerSocket, W_U32 u32MsgType, W_U32 u32MsgDataLen, W_U8* pu8MsgData, W_S32 s32Timeout, W_S32 *s32Stop)
{

	W_ST_MsgHdr stMsgHdr;
	W_CHAR *pcRecv = (W_CHAR*)&stMsgHdr;
	W_S32 s32RecvedLen = 0;
	struct epoll_event stEpv;
	struct epoll_event stEvents;
	W_S32 s32EpollFd = 0;
	W_S32 s32Nfds = 0;
	W_S32 s32Ret = W_SUCC;
	W_BOOL bNeedHdr = W_TRUE;
		
	W_S32 s32NeedLen = sizeof(stMsgHdr);
	W_BOOL bNeedCheckTimeout = W_TRUE;
	W_LONG lActiveTime = 0;
	

	
	s32EpollFd = epoll_create(1);
	if(s32EpollFd < 0){
		goto EXIT;
	}
		
	stEpv.data.fd = s32PeerSocket;
	stEpv.events = EPOLLIN;
	if(epoll_ctl(s32EpollFd, EPOLL_CTL_ADD, s32PeerSocket, &stEpv) < 0){
		goto EXIT;
	}
	lActiveTime = W_SysGetMsec();
	bNeedCheckTimeout = (s32Timeout > 0) ? W_TRUE:W_FALSE;
		
	while(!(*s32Stop)){
		s32Nfds = epoll_wait(s32EpollFd, &stEvents, 1, W_MSGSVR_DEF_RECV_TIMEOUT);
		if(s32Nfds > 0){
			if(stEvents.data.fd != s32PeerSocket){
				s32Ret = W_ERR_COMM_RECV;
				goto EXIT;
			}
			s32Ret = recv(s32PeerSocket, pcRecv + s32RecvedLen, s32NeedLen - s32RecvedLen, MSG_DONTWAIT);
			if(s32Ret < 0){
				if(EINTR == errno || EAGAIN == errno){
					W_MSG_RECV_CHK_TIMEOUT();
					W_SysMSleep(W_MSGSVR_DEF_RECV_TIMEOUT);
					continue;
				}
					
				else{
					s32Ret = W_ERR_COMM_RECV;
					goto EXIT; 
				}
			}
			else if(0 == s32Ret){
				s32Ret = W_ERR_COMM_PEER_CLOSE;
				goto EXIT;
			}
			else{
				lActiveTime = W_SysGetMsec();
				s32RecvedLen += s32Ret;
				if(s32NeedLen == s32RecvedLen){
					if(bNeedHdr){
						stMsgHdr.u32Type = ntohl(stMsgHdr.u32Type);
						stMsgHdr.u32Length = ntohl(stMsgHdr.u32Length);
						if(stMsgHdr.u32Type != u32MsgType || stMsgHdr.u32Length > u32MsgDataLen ){
							s32Ret = W_ERR_COMM_RECV;
							goto EXIT;
						}	
						pcRecv = (W_CHAR *)pu8MsgData;
						s32NeedLen = stMsgHdr.u32Length;
						s32RecvedLen = 0;
						bNeedHdr = W_FALSE;
						if(0 == s32NeedLen){
							s32Ret = W_SUCC;
							break;
						}
					}
					else{
						s32Ret = W_SUCC;
						break;
					}
				}
			}
		}
		else if(s32Nfds < 0){
			if(EINTR == errno){
				W_MSG_RECV_CHK_TIMEOUT();
				W_SysMSleep(W_MSGSVR_DEF_RECV_TIMEOUT);
				continue;		
			}
			s32Ret = W_ERR_COMM_RECV;
			goto EXIT;
		}
		else{
			W_MSG_RECV_CHK_TIMEOUT();
		}
	}
EXIT:
	if(s32EpollFd > 0){
			close(s32EpollFd);
	}
	return s32Ret;

	
}

