/**
* @file			w_net.h
* @brief		万店掌网络组件库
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


#include "w_net.h"
#include "w_errcode.h"
#include "w_sys.h"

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


W_S32 W_NetCreatTCPServerSocket(W_S32 s32ListenPort, W_S32 s32MaxConn)
{
	W_S32 s32SocketFd = 0;
	W_S32 s32ReuseAddr = 1;
	struct sockaddr_in s32SrvSin;

	if(s32ListenPort < 0 || s32ListenPort > 65535 || s32MaxConn <= 0){
		return W_FAIL;
	}
	s32SocketFd = socket(AF_INET, SOCK_STREAM, 0);
	if (s32SocketFd < 0){
		goto EXIT;
	}
	
	if(setsockopt(s32SocketFd, SOL_SOCKET, SO_REUSEADDR, &s32ReuseAddr,sizeof(W_S32)) < 0){
		goto EXIT;
	}

	memset ((W_CHAR *) &s32SrvSin, 0, sizeof(s32SrvSin));
	s32SrvSin.sin_family = AF_INET;
	s32SrvSin.sin_port = htons(s32ListenPort);
	s32SrvSin.sin_addr.s_addr = htonl(INADDR_ANY);

	if(bind(s32SocketFd, (struct sockaddr *)&s32SrvSin, sizeof(s32SrvSin)) < 0){
		goto EXIT;
	}
	if(listen(s32SocketFd, s32MaxConn)< 0){
		goto EXIT;
	}
	return s32SocketFd;
EXIT:
	if(s32SocketFd > 0){
		close(s32SocketFd);
	}
	return W_FAIL;
}


W_S32 W_NetCreatLocalTCPServerSocket(W_CHAR* paLocalFile, W_S32 s32MaxConn)
{
	W_S32 s32SocketFd = 0;
	struct sockaddr_un stSrvUn;
	socklen_t stServerLen;
	if(!paLocalFile || s32MaxConn <= 0){
		return -1;
	}
	s32SocketFd = socket(AF_UNIX, SOCK_STREAM, 0);
	if (s32SocketFd < 0){		   
		goto EXIT;
	}
		
	if (0 == access(paLocalFile, F_OK)){
		if (0 != unlink(paLocalFile)){		
			goto EXIT;
		}
	}
	
	memset ((char *) &stSrvUn, 0, sizeof(stSrvUn));
	stSrvUn.sun_family = AF_UNIX;
	strcpy(stSrvUn.sun_path,paLocalFile);
	stServerLen = sizeof(struct sockaddr_un); 
		
	if(bind(s32SocketFd, (struct sockaddr *)&stSrvUn, stServerLen) < 0){  
		goto EXIT;
	}
	
	if(listen(s32SocketFd, s32MaxConn)< 0){
		goto EXIT;
	}
	return s32SocketFd;
EXIT:
	if(s32SocketFd > 0){
		close(s32SocketFd);
	}
	return W_FAIL;
}
W_S32 W_NetCreatLocalTCPSocket2Conn(W_CHAR* paLocalFile)
{	
	struct sockaddr_un stAddr;
	socklen_t stCliLen;
	W_S32 s32SocketFd = 0;
	if(!paLocalFile){
		goto EXIT;
	}

	s32SocketFd = socket(AF_UNIX, SOCK_STREAM, 0);
	if(s32SocketFd < 0){
		goto EXIT;
	}

	memset ((char *) &stAddr, 0, sizeof(stAddr));
	stAddr.sun_family = AF_UNIX;
	strcpy(stAddr.sun_path,paLocalFile);  
	stCliLen = sizeof(struct sockaddr_un);
	
	if(connect(s32SocketFd,( struct sockaddr*)&stAddr, stCliLen) < 0){
		close(s32SocketFd);
		goto EXIT;
	}
	return s32SocketFd;
EXIT:
	return W_FAIL;

}



W_S32 W_NetSetSocketNonblocking(W_S32 s32Socket)
{
	W_S32 s32Opts = 0;
	s32Opts = fcntl(s32Socket, F_GETFL);
	if (s32Opts < 0){
		goto EXIT;
	}
	s32Opts = (s32Opts | O_NONBLOCK);
	if (fcntl(s32Socket, F_SETFL, s32Opts) < 0){
		goto EXIT;
	}
	return W_SUCC;
EXIT:
	return W_FAIL;
}
W_S32 W_NetSetSocketKeepalive(W_S32 s32Socket, W_S32 s32Interval)
{
	W_S32 s32Val = 1;
	if(s32Socket < 0){
		goto EXIT;
	}
	if (setsockopt(s32Socket, SOL_SOCKET, SO_KEEPALIVE, &s32Val, sizeof(s32Val)) < 0){
		goto EXIT;
	}  	
	if( 0 == s32Interval){
		return W_SUCC;
	}
	s32Val = s32Interval;
	if (setsockopt(s32Socket, IPPROTO_TCP, TCP_KEEPIDLE, &s32Val, sizeof(s32Val)) < 0){
		goto EXIT; 
	}
	
	s32Val = 3;
	if(setsockopt(s32Socket, IPPROTO_TCP, TCP_KEEPINTVL, &s32Val, sizeof(s32Val)) < 0){
		goto EXIT;
	}
	
	s32Val = 3;
	if (setsockopt(s32Socket, IPPROTO_TCP, TCP_KEEPCNT, &s32Val, sizeof(s32Val)) < 0) {
		goto EXIT;
	} 
	return W_SUCC;
EXIT:
	return W_FAIL;

}
W_S32 W_NetSetTCPSocketNoDelay(W_S32 s32Socket)
{
	W_S32 s32Flag = 1;
	/* Disable the Nagle (TCP No Delay) algorithm */
	if(setsockopt(s32Socket, IPPROTO_TCP, TCP_NODELAY, &s32Flag, sizeof(s32Flag)) < 0){
		goto EXIT;
	} 
	return W_SUCC;
EXIT:
	return W_FAIL;
}

#define W_NET_MAX_STR_LEN				1024

W_S32 W_NetGetLocalIP(W_CHAR* cInterfaceName, W_S32 s32IPIndex, W_CHAR* cIPAddr, W_S32 s32IPLen)
{	
	W_S32 s32SocketFd;
	struct sockaddr_in *pstSin;
	struct ifreq *pstIfr;
	struct ifconf stConf;
	W_CHAR *pcBuf = NULL;
	W_S32 s32Num = 0;
	W_S32 s32I = 0;
	W_S32 s32Index = 0;

	if(NULL == cIPAddr){
		return W_FAIL;
	}
	s32SocketFd = socket(AF_INET,SOCK_DGRAM,0);
	if(s32SocketFd < 0){
		return W_FAIL;
	}
	pcBuf = W_Malloc(W_NET_MAX_STR_LEN);
	if(!pcBuf){
		goto ERR;
	}
	stConf.ifc_len = W_NET_MAX_STR_LEN;
	stConf.ifc_buf = pcBuf;
	
	if(ioctl(s32SocketFd,SIOCGIFCONF,&stConf) < 0){
		goto ERR;
	}
	s32Num = stConf.ifc_len/sizeof(struct ifreq);
	pstIfr = stConf.ifc_req;

	memset(cIPAddr, 0, s32IPLen);
 	for(s32I = 0;s32I<s32Num;s32I++){
		pstSin = (struct sockaddr_in *)(&pstIfr->ifr_addr);
		if(ioctl(s32SocketFd,SIOCGIFFLAGS,pstIfr) < 0){
			goto ERR;
		}
		if((0 == (pstIfr->ifr_flags & IFF_LOOPBACK)) && (pstIfr->ifr_flags & IFF_UP)){
			if(cInterfaceName != NULL){
				if(0 == strcmp(pstIfr->ifr_name, cInterfaceName)){
					if(s32IPIndex == s32Index){
						strncpy(cIPAddr, inet_ntoa(pstSin->sin_addr), s32IPLen);
						break;
					}else{
						s32Index++;
					}
				}
			}
			else{
				strncpy(cIPAddr, inet_ntoa(pstSin->sin_addr), s32IPLen);
				break;
			}
		}
		pstIfr++;
	}
	close(s32SocketFd);
	free(pcBuf);
	return W_SUCC;
ERR:
	if(s32SocketFd > 0){
		close(s32SocketFd);
	}
	if(pcBuf){
		free(pcBuf);
	}
	return W_FAIL;

}

W_S32 W_NetFullySend(W_S32 s32Socket, W_VOID *pvBuf, W_S32 s32Nbytes, W_S32 s32Mtimeout)
{

	W_S32 s32Ret = 0;	
	W_S32 s32Nsend = 0;
	W_S32 s32Timecount = 0;
	if(s32Socket < 0 || NULL == pvBuf || s32Nbytes <= 0){
		return W_FAIL;
	}
	while( s32Nsend < s32Nbytes ){
		s32Ret = send(s32Socket, (char *)pvBuf + s32Nsend, s32Nbytes - s32Nsend, MSG_DONTWAIT);
		if(s32Ret < 0){
			if(EINTR == errno|| EAGAIN == errno){
				W_SysMSleep(10);
				s32Timecount += 10;
				goto CHECK_TIMEOUT;
			}
			return W_FAIL;
		}
		else if(0 == s32Ret){
			W_SysMSleep(10);
			s32Timecount += 10;
			goto CHECK_TIMEOUT;
		}
		else{
			s32Nsend += s32Ret;
			continue;
		}
CHECK_TIMEOUT:
		if(s32Nsend < s32Nbytes){
			if(s32Timecount > s32Mtimeout){
				return W_FAIL;
			}
		}
	}
	fsync(s32Socket);
	return s32Nsend;
}


