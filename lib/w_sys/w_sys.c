/**
* @file			w_sys.c
* @brief		万店掌系统函数实现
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


#include "w_sys.h"
#include "md5.h"
#include "w_errcode.h"
#include "w_log.h"
#include <mntent.h>


#include <errno.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/time.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <mqueue.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <errno.h>
#include <dirent.h>
#include <arpa/inet.h>
#include <sys/wait.h>


#define BYTE_SWITCH(i,j)	{tmp = p_data[i]; p_data[i] = p_data[j]; p_data[j] = tmp;}


void LittleToBig64(W_U8* p_data)
{
	W_U8	tmp = 0;
	BYTE_SWITCH(0, 7)
	BYTE_SWITCH(1, 6)
	BYTE_SWITCH(2, 5)
	BYTE_SWITCH(3, 4)
}

void LittleToBig32(W_U8* p_data)
{
	W_U8 tmp = 0;
	BYTE_SWITCH(0, 3)
	BYTE_SWITCH(1, 2)
}

void LittleToBig24(W_U8* p_data)
{
	W_U8 tmp = 0;
	BYTE_SWITCH(0, 2)
}

void LittleToBig16(W_U8* p_data)
{
	W_U8 tmp = 0;
	BYTE_SWITCH(0, 1)
}

static char NM_keyStr[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=";
const char CFG_keyStr[] = "ACEGIKMOQSUWYBDFHJLNPRTVXZacegikmoqsuwybdfhjlnprtvxz0246813579=+/";

/* aaaack but it's fast and const should make it shared text page. */
/* Base-64 decoding.  This represents binary data as printable ASCII
** characters.  Three 8-bit binary bytes are turned into four 6-bit
** values, like so:
**
**   [11111111]  [22222222]  [33333333]
**
**   [111111] [112222] [222233] [333333]
**
** Then the 6-bit values are represented using the characters "A-Za-z0-9+/".
*/
/* unused-const-variable */
#if 0
static const char NM_pr2six[256] =
{
    /* ASCII table */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* 00-0F */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* 10-1F */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 62, 64, 64, 64, 63,   /* 20-2F */
	52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 64, 64, 64, 64, 64, 64,   /* 30-3F */
	64,  0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14,   /* 40-4F */
	15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 64, 64, 64, 64, 64,   /* 50-5F */
	64, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40,   /* 60-6F */
	41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 64, 64, 64, 64, 64,   /* 70-7F */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* 80-8F */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* 90-9F */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* A0-AF */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* B0-BF */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* C0-CF */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* D0-DF */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* E0-EF */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64    /* F0-FF */
};
const char CFG_pr2six[256] =
{
    /* ASCII table */
    64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* 00-0F */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* 10-1F */
    64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 63, 64, 64, 64, 64,	  /* 20-2F */
    52, 57, 53, 58, 54, 59, 55, 60, 56, 61, 64, 64, 64, 62, 64, 64,   /* 30-3F */
    64,  0, 13,  1, 14,  2, 15,  3, 16,  4, 17, 5,  18,  6, 19,  7,   /* 40-4F */
    20,  8, 21,  9, 22, 10, 23, 11, 24, 12, 25, 64, 64, 64, 64, 64,   /* 50-5F */
    64, 26, 39, 27, 40, 28, 41, 29, 42, 30, 43, 31, 44, 32, 45, 33,   /* 60-6F */
    46, 34, 47, 35, 48, 36, 49, 37, 50, 38, 51, 64, 64, 64, 64, 64,   /* 70-7F */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* 80-8F */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* 90-9F */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* A0-AF */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* B0-BF */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* C0-CF */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* D0-DF */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,   /* E0-EF */
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64    /* F0-FF */
};
#endif
/**********************************************************************
 *Function name: base64encode
 *Parameter:
 *	const char* string 		- the input  string for encoding
 *	int in_len				- the characters number in 'const char* string'.
 *	char *encoded		 	- the output string after encoding.
 *	int en_size				- the output buffer size.
 *  const char *base_key	- the KEY for decode base64 string, if want to use normal KEY, keep it as NULL.
 *							- it MUST be one of NULL, NM_keyStr,CFG_keyStr
 *Return Value:
 *	-1	- parameter error
 *	-2  - output buffer size is smaller.
 *	>=0	- OK, it means the decode characters number.
 ********************************************************************/
W_S32 W_SysBase64encode(W_CHAR *pcString,W_S32 s32InLen, W_CHAR *pcEncoded,W_S32 s32EnSize, const W_CHAR *pcBasekey)
{
    W_S32 s32I;
    W_CHAR *p;
	const W_CHAR *pcB64Key = NM_keyStr;
	W_S32 s32Len = s32InLen;

	if (pcBasekey != NULL){
		pcB64Key = pcBasekey;
	}
	if (NULL == pcString || NULL == pcEncoded || s32InLen <0){
		return W_FAIL;
	}
	if(((s32InLen +2)/3)*4 >= s32EnSize){
		return W_FAIL;
	}
	
    p = pcEncoded;
    for (s32I = 0; s32I < s32Len - 2; s32I += 3) {
		*p++ = pcB64Key[(pcString[s32I] >> 2) & 0x3F];
		*p++ = pcB64Key[((pcString[s32I] & 0x3) << 4) | ((W_S32) (pcString[s32I + 1] & 0xF0) >> 4)];
		*p++ = pcB64Key[((pcString[s32I + 1] & 0xF) << 2) | ((W_S32) (pcString[s32I + 2] & 0xC0) >> 6)];
		*p++ = pcB64Key[pcString[s32I + 2] & 0x3F];
	}
    if (s32I < s32Len) {
		*p++ = pcB64Key[(pcString[s32I] >> 2) & 0x3F];
		if (s32I == (s32Len - 1)) {
			*p++ = pcB64Key[((pcString[s32I] & 0x3) << 4)];
			*p++ = pcB64Key[64];
		}
		else {
			*p++ = pcB64Key[((pcString[s32I] & 0x3) << 4) | ((int) (pcString[s32I + 1] & 0xF0) >> 4)];
			*p++ = pcB64Key[((pcString[s32I + 1] & 0xF) << 2)];
		}
		*p++ = pcB64Key[64];
	}

    *p = '\0';
    return p - pcEncoded;
}

W_S8 *W_SysBase64Decode(const W_S8 *code)
{  
	if (NULL == code) {
		return NULL;
	}
	//根据base64表，以字符找到对应的十进制数据  
    int table[] = {
		0,0,0,0,0,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,62,0,0,0,
		63,52,53,54,55,56,57,58,
		59,60,61,0,0,0,0,0,0,0,0,
		1,2,3,4,5,6,7,8,9,10,11,12,
		13,14,15,16,17,18,19,20,21,
		22,23,24,25,0,0,0,0,0,0,26,
		27,28,29,30,31,32,33,34,35,
		36,37,38,39,40,41,42,43,44,
		45,46,47,48,49,50,51
	};
    W_U32 len;
    W_U32 str_len;
    W_S8 *res = NULL;
    int i,j;

	//计算解码后的字符串长度
    len=strlen((const char*)code);
	//判断编码后的字符串后是否有=
    if(strstr(code,"=="))
        str_len=len/4*3-2;
    else if(strstr(code,"="))
        str_len=len/4*3-1;
    else
        str_len=len/4*3;

    res=malloc(sizeof(W_S8)*str_len+1);
    if (NULL == res) {
    	return NULL;
    }
    res[str_len]='\0';

	//以4个字符为一位进行解码
    for(i=0,j=0;i < len-2;j+=3,i+=4)
    {
    	//取出第一个字符对应base64表的十进制数的前6位与第二个字符对应base64表的十进制数的后2位进行组合
        res[j]=((W_S8)table[(W_U8)code[i]])<<2 | (((W_S8)table[(W_U8)code[i+1]])>>4);
        //取出第二个字符对应base64表的十进制数的后4位与第三个字符对应bas464表的十进制数的后4位进行组合
        res[j+1]=(((W_S8)table[(W_U8)code[i+1]])<<4) | (((W_S8)table[(W_U8)code[i+2]])>>2);
        //取出第三个字符对应base64表的十进制数的后2位与第4个字符进行组合
        res[j+2]=(((W_S8)table[(W_U8)code[i+2]])<<6) | ((W_S8)table[(W_U8)code[i+3]]);
    }

    return res;
}  

W_VOID W_SysGetVer(W_CHAR* pcVerStr, W_U32 u32StrLen)
{
	if(pcVerStr && (u32StrLen > 0)){
		snprintf(pcVerStr, u32StrLen, "%s %s", W_SYS_LIB_VERSION, BUILD_INFO);
	}
	return ;
}

W_U32 W_SysGetMsec(void)
{
	struct timespec tp;
	clock_gettime(CLOCK_MONOTONIC, &tp);
	return ((tp.tv_sec * 1000 + (tp.tv_nsec/1000)/1000)&0xFFFFFFFF);
}

W_U32 W_SysGetPassedTime(W_U32 u32BaseTime)
{
	W_U32 u32CurTime = W_SysGetMsec();
	if(u32CurTime < u32BaseTime){
		return (0xFFFFFFFF - u32BaseTime + u32CurTime);
	}
	return u32CurTime - u32BaseTime;
}


W_S32 W_SysRWLockInit(pthread_rwlock_t* pstRwlock, pthread_rwlockattr_t* pstAttr)
{
	if(NULL == pstRwlock){
		return W_ERR_COMM_ILLEGAL_PARAM;
	}
	if(pstAttr){
		if(pthread_rwlockattr_init(pstAttr)){
			return W_FAIL;
		}
		pthread_rwlockattr_setkind_np(pstAttr,PTHREAD_RWLOCK_PREFER_WRITER_NONRECURSIVE_NP);
	}
	if(pthread_rwlock_init(pstRwlock,pstAttr)){
		if(pstAttr){
			pthread_rwlockattr_destroy(pstAttr);
		}
		return W_FAIL;
	}
	return W_SUCC;
}

W_VOID W_SysRWLockDestroy(pthread_rwlock_t* pstRwlock, pthread_rwlockattr_t* pstAttr)
{
	if(pstRwlock){
		pthread_rwlock_destroy(pstRwlock);
	}
	if(pstAttr){
		pthread_rwlockattr_destroy(pstAttr);
	}
	return ;
}

#if 0
W_S32 W_SysFullyWrite(W_S32 s32fd, W_VOID *pvBuf, W_S32 s32Nbytes)
{
	W_S32 s32Ret = 0;
	W_S32 s32NWritten = 0;

	while ( s32NWritten < s32Nbytes ){
		s32Ret = write(s32fd, (W_U8 *)pvBuf + s32NWritten, s32Nbytes - s32NWritten);
		if(s32Ret < 0){
			if(EINTR == errno|| EAGAIN == errno){
				W_SysMSleep(10);
				continue;
			}
			return W_FAIL;
		}
		else if(0 == s32Ret){
			W_SysMSleep(10);
			continue;
		}
		else{
			s32NWritten += s32Ret;
		}
	}
	return s32NWritten;
}
#endif
/* 
 * Random number generation
 */ 
W_U32 W_SysRandom32(W_U32 u32Seed) 
{
	srand (u32Seed); 
	return rand ();
}

W_S32 W_SysWritev(W_S32 s32fd, struct iovec *pstIov, W_S32 s32Iovcnt)
{
	W_S32 s32I = 0; 
	for(s32I = 0; s32I < s32Iovcnt; s32I++){
		if(W_SysFullyWrite(s32fd, pstIov[s32I].iov_base, pstIov[s32I].iov_len) != pstIov[s32I].iov_len){
			return W_FAIL;
		}
	}
	return W_SUCC;
}


W_BOOL W_SysIsFileExist(const W_CHAR *pcFile)
{
	if(access(pcFile, F_OK)!=0){
		return W_FALSE;
	}
	return W_TRUE;
}

W_S32 W_SysPipeCall(const W_S8 *as8Cmd, W_S8 *ps8OutBuf, W_S32 s32BufLen)
{
    FILE *fp;
    W_S32 s32Len = 0;

    W_LOGD("[PIPE CMD]: %s\n", as8Cmd);
    fp = popen(as8Cmd, "r");
    if (!fp) {
        W_LOGE("popen %s failed!\n", as8Cmd);
        return -1;
    }

    if (ps8OutBuf != NULL) {
        s32Len = fread(ps8OutBuf, 1, s32BufLen, fp);
        if (s32Len >= s32BufLen) {
        	s32Len = s32BufLen - 1;
        }
        ps8OutBuf[s32Len] = '\0';
    }
    
    pclose(fp);

    return s32Len;
}

W_BOOL W_SysIsProcExist(const W_S8 *ps8Proc)
{
	W_S8 as8Cmd[128];
	W_S8 as8Pid[32];

	memset(as8Cmd, 0, sizeof(as8Cmd));
	memset(as8Pid, 0, sizeof(as8Pid));
	snprintf(as8Cmd, sizeof(as8Cmd) - 1, "pidof %s", ps8Proc);
	if (W_SysPipeCall(as8Cmd, as8Pid, sizeof(as8Pid)) <= 0) {
		return W_FALSE;
	}
	W_LOGD("proc: %s\n", as8Pid);
	snprintf(as8Pid, sizeof(as8Pid) - 1, "/proc/%d", atoi(as8Pid));
	W_LOGD("proc: %s\n", as8Pid);

	return W_SysIsFileExist(as8Pid);
}

W_BOOL W_SysFileEqual(const W_S8 *ps8DstFile, const W_S8 *ps8SrcFile)
{
    W_S8 as8Cmd[256];
    W_S8 as8DstCksum[128];
    W_S8 as8SrcCksum[128];

    memset(as8Cmd, 0, sizeof(as8Cmd));
    snprintf(as8Cmd, sizeof(as8Cmd) - 1, "cksum %s | awk '{print $1}'", ps8DstFile);
    
    memset(as8DstCksum, 0, sizeof(as8DstCksum));
    W_SysPipeCall(as8Cmd, as8DstCksum, sizeof(as8DstCksum));

    memset(as8Cmd, 0, sizeof(as8Cmd));
    snprintf(as8Cmd, sizeof(as8Cmd) - 1, "cksum %s | awk '{print $1}'", ps8SrcFile);
    memset(as8SrcCksum, 0, sizeof(as8SrcCksum));
    W_SysPipeCall(as8Cmd, as8SrcCksum, sizeof(as8SrcCksum));

    if (0 == strcmp(as8SrcCksum, as8DstCksum)) {
    	return W_TRUE;
    } else {
    	return W_FALSE;
    }
}

static struct mntent *getmntent_rr(FILE* stream, struct mntent* result,
		char* buffer, int bufsize)
{
	struct mntent* ment = getmntent(stream);
	if (!ment) {
		return NULL;
	}
	return memcpy(result, ment, sizeof(*ment));
}

W_BOOL W_SysIsPtnRW(const W_S8 *ps8MntDir)
{
	const W_S8 * bb_path_mtab_file = "/proc/mounts";
	struct mntent mtpair;

	FILE *mountTable = setmntent(bb_path_mtab_file, "r");

	if (!mountTable)
		W_LOGE("no %s", bb_path_mtab_file);

	while (getmntent_rr(mountTable, &mtpair, NULL, 0)) {
		if (0 == strcmp(mtpair.mnt_dir, ps8MntDir)) {
			if (NULL != strstr(mtpair.mnt_opts, "rw")) {
				endmntent(mountTable);
				return W_TRUE;
			} else {
				endmntent(mountTable);
				return W_FALSE;			
			}
		}
	}

	endmntent(mountTable);
	return W_FALSE;
}

W_BOOL W_SysFindMtdByMntPoint(const W_S8 *ps8MntDir, W_S8 *ps8Mtd, W_S32 s32Len)
{
	const W_S8 * bb_path_mtab_file = "/proc/mounts";
	struct mntent mtpair;

	if (!ps8Mtd) {
		return W_FAIL;
	}

	memset(ps8Mtd, 0, s32Len);
	FILE *mountTable = setmntent(bb_path_mtab_file, "r");

	if (!mountTable)
		W_LOGE("no %s", bb_path_mtab_file);

	while (getmntent_rr(mountTable, &mtpair, NULL, 0)) {
		if (0 == strcmp(mtpair.mnt_dir, ps8MntDir)) {
			endmntent(mountTable);
			strncpy(ps8Mtd, mtpair.mnt_fsname, s32Len);
			return W_SUCC;
		}
	}
	
	endmntent(mountTable);
	return W_FAIL;
}

W_BOOL W_SysIsPtnMount(const W_S8 *ps8MntDir)
{
	const W_S8 * bb_path_mtab_file = "/proc/mounts";
	struct mntent mtpair;

	FILE *mountTable = setmntent(bb_path_mtab_file, "r");

	if (!mountTable)
		W_LOGE("no %s", bb_path_mtab_file);

	while (getmntent_rr(mountTable, &mtpair, NULL, 0)) {
		if (0 == strcmp(mtpair.mnt_dir, ps8MntDir)) {
			endmntent(mountTable);
			return W_TRUE;
		}
	}

	endmntent(mountTable);
	return W_FALSE;
}

static W_U32 g_u32CrcTable[256];
static W_S32 g_s32CrcTableEmpty = 1;

/* 
 * 初始化crc表,生成32位大小的crc表 
 * 也可以直接定义出crc表,直接查表, 
 * 但总共有256个,看着眼花,用生成的比较方便. 
 */  
static W_VOID W_SysInitCrcTable()
{  
	W_U32 c;  
	W_U32 i, j;  

	for (i = 0; i < 256; i++) 
	{  
		c = (W_U32)i;

		for (j = 0; j < 8; j++) 
		{  
			if (c & 1)  
				c = 0xedb88320L ^ (c >> 1);  
			else  
				c = c >> 1;  
		}  

		g_u32CrcTable[i] = (W_U32)c;  
	}  
}  

/* 计算buffer的crc校验码 */  
static W_U32 W_SysCrc32NoComp(W_U32 u32Crc, const W_U8 *pu8Buffer, W_U32 u32Size)  
{  
	W_U32 i;  
	if (g_s32CrcTableEmpty) {
		W_SysInitCrcTable();
		g_s32CrcTableEmpty = 0;
	}

	for (i = 0; i < u32Size; i++) 
	{  
		u32Crc = g_u32CrcTable[(u32Crc ^ pu8Buffer[i]) & 0xff] ^ (u32Crc >> 8);  
	}  

	return u32Crc ;  
}  

W_U32 W_SysCrc32(W_U32 u32Crc, const W_U8 *pu8Buffer, W_U32 u32Size)
{
	return (W_U32) (W_SysCrc32NoComp(u32Crc ^ 0xffffffffL, pu8Buffer, u32Size) ^ 0xffffffffL);
}

W_VOID W_SysReboot(SysRebootFunc pFunc, W_VOID *pArg)
{
	if (pFunc) {
		pFunc(pArg);
	}

	sleep(1);
	system("reboot");
}


W_VOID W_MsgDestroyMsgID(W_S32 s32MsgID)
{
	if(s32MsgID > 0){
		msgctl(s32MsgID, IPC_RMID, NULL);
	}
	return ;
}

#define W_MSG_MAX_PROJECT_ID_FOR_FTOK		255
#define W_MSG_START_PROJECT_ID_FOR_FTOK		'A'

static W_S32 g_s32MsgPrjID = W_MSG_START_PROJECT_ID_FOR_FTOK;

static W_S32 W_MsgGetProjectIdForFtok(void)
{
	if (g_s32MsgPrjID > W_MSG_MAX_PROJECT_ID_FOR_FTOK){
		g_s32MsgPrjID = W_MSG_START_PROJECT_ID_FOR_FTOK;
	}
	return g_s32MsgPrjID++;
}
W_S32 W_MsgCreatMsgQueue(W_U32 u32QueueSize, W_CHAR* pcQueueName)
{
	key_t stMsgKey;
	struct msqid_ds stMsgInfo;
	W_S32 s32Msgfd = 0;
	W_S32 s32MsgID = 0;

	if(W_SysIsFileExist(pcQueueName)){
		unlink(pcQueueName);
	}
	s32Msgfd = creat(pcQueueName, 0666);
	if(s32Msgfd < 0){
		return W_FAIL;
	}
	
	stMsgKey = ftok(pcQueueName, W_MsgGetProjectIdForFtok());
	if(-1 == stMsgKey){
		goto CLEAN_EXIT;
	}
	
CREAT:
	s32MsgID = msgget(stMsgKey,IPC_CREAT|IPC_EXCL|0666);
	if(s32MsgID < 0){
		if(EEXIST == errno){
			s32MsgID= msgget(stMsgKey,IPC_CREAT|0666);
			if(s32MsgID < 0){
				goto CLEAN_EXIT;
			}
			W_MsgDestroyMsgID(s32MsgID);
			goto CREAT;
		}
		else{
			goto CLEAN_EXIT;
		}
	}

	memset(&stMsgInfo, 0, sizeof(stMsgInfo));
	
	if(msgctl(s32MsgID, IPC_STAT, &stMsgInfo) < 0){
		goto CLEAN_EXIT;
	}
	stMsgInfo.msg_qbytes = u32QueueSize;
	if(msgctl(s32MsgID, IPC_SET, &stMsgInfo) < 0){
		goto CLEAN_EXIT;
	}
	W_SysFullyWrite(s32Msgfd, &s32MsgID, sizeof(s32MsgID));
	close(s32Msgfd);
	return s32MsgID;
	
CLEAN_EXIT:
	W_MsgDestroyMsgID(s32MsgID);
	if(s32Msgfd > 0){
		close(s32Msgfd);
	}
	unlink(pcQueueName);
	return W_FAIL;
}


W_VOID W_SysFastMemcpy(W_U8* pu8Dst, W_U8* pu8Src, W_U32 u32Len)
{
	W_U32 *pu32Src = (W_U32 *)pu8Src;
	W_U32 *pu32Dst = (W_U32 *)pu8Dst;
	W_U32 u32CopyCount = (u32Len/sizeof(W_U32));
	W_U32 u32CopyLen = u32CopyCount*sizeof(W_U32);
	W_U32 u32LeftLen = (u32Len%sizeof(W_U32));
	

	while(u32CopyCount > 0){
		*pu32Dst = *pu32Src;
		pu32Dst++;
		pu32Src++;
		u32CopyCount--;
	}

	if(u32LeftLen > 0){
		memcpy(pu8Dst+u32CopyLen, pu8Src+u32CopyLen, u32LeftLen);
	}
	return ;
}


W_S32 W_SysGetFileSize(const W_S8 *file)
{
    W_S32 s32FileSize = -1;      
    struct stat statbuff;  
    if(stat(file, &statbuff) < 0){  
        return s32FileSize;  
    }else{  
        s32FileSize = statbuff.st_size;  
    } 

    return s32FileSize;
}

static W_S32 W_SysFileFilter(const struct dirent *pstDir)
{
	if ('.' == pstDir->d_name[0]){
		return 0;
	}
	return 1;
}

W_U32 W_SysGetDirSize(const W_S8 *ps8Dir)
{
	W_S32 s32TotalFileNum;
	W_U32 u32DirSize = 0;
	struct dirent **pstFilelist;
	struct stat dir_stat;
	char fileName[256] = {0};
	int i;

	// 参数传递进来的目录不存在，直接返回
    if ( 0 != access(ps8Dir, F_OK) ) {
        return 0;
    }

    // 获取目录属性失败，返回错误
    if ( 0 > stat(ps8Dir, &dir_stat) ) {
        perror("get directory stat error");
        return -1;
    }

     if ( S_ISREG(dir_stat.st_mode) ) {  // 普通文件直接返回文件大小
        return W_SysGetFileSize(ps8Dir);
    } else if ( S_ISDIR(dir_stat.st_mode) ) { // 目录文件，累加目录中所有文件的大小
    	s32TotalFileNum = scandir(ps8Dir, &pstFilelist, W_SysFileFilter, alphasort);	
    	for (i = 0; i < s32TotalFileNum; i++) {
    		snprintf(fileName, sizeof(fileName), "%s/%s", ps8Dir, pstFilelist[i]->d_name);
    		u32DirSize += W_SysGetFileSize(fileName);
    	}
    	if(s32TotalFileNum >= 0){
			while(s32TotalFileNum--){
				free(pstFilelist[s32TotalFileNum]);
			}
			free(pstFilelist);
		}
    }

    return u32DirSize;
}

W_S32 W_SysDelFirstFileOfDir(const W_S8 *ps8Dir)
{
	W_S32 s32TotalFileNum;
	struct dirent **pstFilelist;
	struct stat dir_stat;
	char fileName[256] = {0};

	// 参数传递进来的目录不存在，直接返回
    if ( 0 != access(ps8Dir, F_OK) ) {
        return 0;
    }

    // 获取目录属性失败，返回错误
    if ( 0 > stat(ps8Dir, &dir_stat) ) {
        perror("get directory stat error");
        return -1;
    }

     if ( S_ISREG(dir_stat.st_mode) ) {  // 普通文件直接返回文件大小
        remove(ps8Dir);
    } else if ( S_ISDIR(dir_stat.st_mode) ) { // 目录文件，累加目录中所有文件的大小
    	s32TotalFileNum = scandir(ps8Dir, &pstFilelist, W_SysFileFilter, alphasort);
    	if (s32TotalFileNum > 0) {
    		snprintf(fileName, sizeof(fileName), "%s/%s", ps8Dir, pstFilelist[0]->d_name);
    		remove(fileName);	
    	}
    	if(s32TotalFileNum >= 0){
			while(s32TotalFileNum--){
				free(pstFilelist[s32TotalFileNum]);
			}
			free(pstFilelist);
		}
    }

    return 0;
}

W_S32 W_SysRmDir(const W_S8 *ps8Dir)
{
	char cur_dir[] = ".";
    char up_dir[] = "..";
    char dir_name[128];
    DIR *dirp = NULL;
    struct dirent *dp = NULL;
    struct stat dir_stat;

    // 参数传递进来的目录不存在，直接返回
    if ( 0 != access(ps8Dir, F_OK) ) {
        return 0;
    }

    // 获取目录属性失败，返回错误
    if ( 0 > stat(ps8Dir, &dir_stat) ) {
        perror("get directory stat error");
        return -1;
    }

    if ( S_ISREG(dir_stat.st_mode) ) {  // 普通文件直接删除
        remove(ps8Dir);
    } else if ( S_ISDIR(dir_stat.st_mode) ) {   // 目录文件，递归删除目录中内容
        dirp = opendir(ps8Dir);
        while ( (dp=readdir(dirp)) != NULL ) {
            // 忽略 . 和 ..
            if ( (0 == strcmp(cur_dir, dp->d_name)) || (0 == strcmp(up_dir, dp->d_name)) ) {
                continue;
            }

            sprintf(dir_name, "%s/%s", ps8Dir, dp->d_name);
            W_SysRmDir(dir_name);   // 递归调用
        }
        closedir(dirp);
        rmdir(ps8Dir);     // 删除空目录
    } else {
        perror("unknow file type!");    
    }

    return 0;
}

W_S32 W_SysMkDir(const W_S8 *ps8Dir, mode_t mode)
{
	W_S8 as8Dir[256] = {0};
	W_S8 *p = NULL;
	W_S8 *pHeader = NULL;

	if (ps8Dir && strlen(ps8Dir) > 0) {
		strncpy(as8Dir, ps8Dir, strlen(ps8Dir));
		as8Dir[strlen(ps8Dir)] = '\0';
	} else {
		return W_FAIL;
	}

	pHeader = p = as8Dir;
	/* skip root path */
	if (*p == '/') {
		p++;
	}
	while (*p != '\0') {
		if (*p == '/') {
			*p = '\0';
			if (0 != access(pHeader, F_OK)) {
				if (0 != mkdir(pHeader, mode)) {
					return W_FAIL;
				}
			}
			*p = '/';
		}
		p++;
	}

	if (0 != access(pHeader, F_OK)) {
		if (0 != mkdir(pHeader, mode)) {
			return W_FAIL;
		}
		printf("mkdir %s\n", pHeader);
	}

	return W_SUCC;
}

/* Milliseconds. */
W_VOID W_SysDelayMs(W_U32 u32Msec)
{
	struct timeval delay;
	delay.tv_sec = u32Msec/1000;
	delay.tv_usec = (u32Msec % 1000) * 1000;
	select(0, NULL, NULL, NULL, &delay);

	return ;
}


/**
 * compute the value of a string
 * @param  dest_str
 * @param  dest_len
 * @param  md5_str
 * @param  md5_len
 * @return 0: ok, -1: fail
 */
W_S32 W_SysStringMD5Sum(unsigned char *dest_str, unsigned int dest_len, char *md5_str, int md5_len)
{
	int i;
	unsigned char md5_value[W_SYS_MD5_SIZE];
	MD5_CTX md5;

	if (md5_str == NULL || md5_len <= 0) {
        W_LOGE("Invalid Paramter!\n");
        return W_FAIL;
    }
    memset(md5_str, 0, md5_len);

	// init md5
	MD5Init(&md5);

	MD5Update(&md5, dest_str, dest_len);

	MD5Final(&md5, md5_value);

	// convert md5 value to md5 string
	for(i = 0; i < W_SYS_MD5_SIZE; i++)
	{
		snprintf(md5_str + i*2, 2+1, "%02x", md5_value[i]);
	}

	return W_SUCC;
}

/**
 * compute the value of a file
 * @param  file_path
 * @param  md5_str
 * @param  md5_len
 * @return 0: ok, -1: fail
 */
W_S32 W_SysFileMD5Sum(const char *file_path, char *md5_str, int md5_len)
{
	int i;
	int fd;
	int ret;
	const int READ_DATA_SIZE = 1024;
	unsigned char data[READ_DATA_SIZE];
	unsigned char md5_value[W_SYS_MD5_SIZE];
	MD5_CTX md5;

	if (md5_str == NULL || md5_len <= 0) {
        W_LOGE("Invalid Paramter!\n");
        return W_FAIL;
    }
    memset(md5_str, 0, md5_len);

	fd = open(file_path, O_RDONLY);
	if (-1 == fd)
	{
		perror("open");
		return W_FAIL;
	}

	// init md5
	MD5Init(&md5);

	while (1)
	{
		ret = read(fd, data, READ_DATA_SIZE);
		if (-1 == ret)
		{
			perror("read");
			close(fd);
			return W_FAIL;
		}

		MD5Update(&md5, data, ret);

		if (0 == ret || ret < READ_DATA_SIZE)
		{
			break;
		}
	}

	close(fd);

	MD5Final(&md5, md5_value);

	// convert md5 value to md5 string
	for(i = 0; i < W_SYS_MD5_SIZE; i++)
	{
		snprintf(md5_str + i*2, 2+1, "%02x", md5_value[i]);
	}

	return W_SUCC;
}

W_S32 W_SysFileCopy(const W_S8 *oldpath, const W_S8 *newpath)
{
    char block[4096];
    int in, out;
    int nread;

    if( (in = open(oldpath, O_RDONLY ) ) < 0 )
    {
        perror(oldpath);
        return -errno;
    }

    if( (out = open( newpath,  O_WRONLY | O_CREAT | O_TRUNC) ) < 0 )
    {
        close(in);
        perror(newpath);
        return -errno;
    }

    while(( nread = read(in, block, sizeof(block)) ) > 0)
    {
        write(out, block, nread);
    }

    fsync(out);
    close(in);
    close(out);
    return 0;
}

typedef struct _tzfile_header_t {
	char magic[4];
	char version;
	char reserved[15];
	int ttisutcnt;	/* coded number of trans. time flags */
	int ttisstdcnt;	/* coded number of trans. time flags */
	int leapcnt;		/* coded number of leap seconds */
	int timecnt;		/* coded number of transition times */
	int typecnt;		/* coded number of local time types */
	int charcnt;		/* coded number of abbr. chars */
} __attribute__((packed))tzfile_header_t;

W_S32 W_SysGenTzfile(const W_S8 *pstz, const W_S8 *tzfile, int reverse)
{
	tzfile_header_t tz_head;
	char tz_end[8] = {0};
	char tz_chars_h[4]= {0};
	char tz_chars_e[1] = {0};
	char tz_chars_b[32] = {0};

	int hours = 0;
	int minutes = 0;
	int positive = 0;
	int tz = 0;
	FILE *fp = NULL;

	if (pstz[0] != '+' && pstz[0] != '-') {
		W_LOGE("tz format error!\n");
		return -1;
	}

	if (pstz[0] == '+') {
		positive = 1;
	} else if (pstz[0] == '-') {
		positive = 0;
	}

	if (sscanf(&pstz[1], "%d:%d", &hours, &minutes) <= 0) {
		W_LOGE("tz format error!\n");
		return 0;
	}
	W_LOGI("pstz = %s, hours = %d, minutes = %d\n", pstz, hours, minutes);

	if (reverse) {
		positive = !positive;
	}

	fp = fopen(tzfile, "w+");
	if (fp == NULL) {
		W_LOGE("open %s fail!\n", tzfile);
		return -1;
	}

	memset(&tz_head, 0, sizeof(tz_head));
	tz_head.magic[0] = 'T';
	tz_head.magic[1] = 'Z';
	tz_head.magic[2] = 'i';
	tz_head.magic[3] = 'f';
	tz_head.version = '2';
	memset(tz_head.reserved, 0, sizeof(tz_head.reserved));
	tz_head.ttisutcnt = htonl(1);
	tz_head.ttisstdcnt = htonl(1);
	tz_head.leapcnt = htonl(0);
	tz_head.timecnt = htonl(0);
	tz_head.typecnt = htonl(1);
	tz_head.charcnt = htonl(4);
	tz_end[0] = 0;
	tz_end[1] = 0;
	tz_end[2] = 'G';
	tz_end[3] = 'M';
	tz_end[4] = 'T';
	tz_end[5] = 0;
	tz_end[6] = 0;
	tz_end[7] = 0;

	tz = (hours*60 + minutes) * 60;
	if (!positive) {
		tz = 0-tz;
	}
	tz = htonl(tz);

	fwrite((char*)&tz_head, 1, sizeof(tzfile_header_t), fp);
	fwrite((char*)&tz, 1, sizeof(tz), fp);
	fwrite((char*)tz_end, 1, sizeof(tz_end), fp);

	fwrite((char*)&tz_head, 1, sizeof(tzfile_header_t), fp);
	fwrite((char*)&tz, 1, sizeof(tz), fp);
	fwrite((char*)tz_end, 1, sizeof(tz_end), fp);

	tz_chars_h[0] = '\n';
	tz_chars_h[1] = 'G';
	tz_chars_h[2] = 'M';
	tz_chars_h[3] = 'T';
	if (positive) {
		snprintf(tz_chars_b, sizeof(tz_chars_b), "-%d:%d", hours, minutes);
	} else {
		snprintf(tz_chars_b, sizeof(tz_chars_b), "%d:%d", hours, minutes);
	}
	tz_chars_e[0] = '\n';
	fwrite((char*)tz_chars_h, 1, sizeof(tz_chars_h), fp);
	fwrite((char*)tz_chars_b, 1, strlen(tz_chars_b), fp);
	fwrite((char*)tz_chars_e, 1, sizeof(tz_chars_e), fp);

	fclose(fp);
	fp = NULL;

	return 0;
}

W_S32 W_SysTimeGenTzfile(const W_S8 *tzfile, int time)
{
	tzfile_header_t tz_head;
	char tz_end[8] = {0};
	char tz_chars_h[4]= {0};
	char tz_chars_e[1] = {0};
	char tz_chars_b[32] = {0};

	int hours = 0;
	int minutes = 0;
	int positive = 0;
	int tz = 0;
	FILE *fp = NULL;

	if (time < 0) {
		positive = 0;
	} else {
		positive = 1;
	}

	hours = abs(time)/60/60;
	minutes = (abs(time)/60)%60;

	W_LOGI("[%s] hours = %d, minutes = %d\n", positive ? "+":"-", hours, minutes);

	fp = fopen(tzfile, "w+");
	if (fp == NULL) {
		W_LOGE("open %s fail!\n", tzfile);
		return -1;
	}

	memset(&tz_head, 0, sizeof(tz_head));
	tz_head.magic[0] = 'T';
	tz_head.magic[1] = 'Z';
	tz_head.magic[2] = 'i';
	tz_head.magic[3] = 'f';
	tz_head.version = '2';
	memset(tz_head.reserved, 0, sizeof(tz_head.reserved));
	tz_head.ttisutcnt = htonl(1);
	tz_head.ttisstdcnt = htonl(1);
	tz_head.leapcnt = htonl(0);
	tz_head.timecnt = htonl(0);
	tz_head.typecnt = htonl(1);
	tz_head.charcnt = htonl(4);
	tz_end[0] = 0;
	tz_end[1] = 0;
	tz_end[2] = 'G';
	tz_end[3] = 'M';
	tz_end[4] = 'T';
	tz_end[5] = 0;
	tz_end[6] = 0;
	tz_end[7] = 0;

	tz = htonl(time);

	fwrite((char*)&tz_head, 1, sizeof(tzfile_header_t), fp);
	fwrite((char*)&tz, 1, sizeof(tz), fp);
	fwrite((char*)tz_end, 1, sizeof(tz_end), fp);

	fwrite((char*)&tz_head, 1, sizeof(tzfile_header_t), fp);
	fwrite((char*)&tz, 1, sizeof(tz), fp);
	fwrite((char*)tz_end, 1, sizeof(tz_end), fp);

	tz_chars_h[0] = '\n';
	tz_chars_h[1] = 'G';
	tz_chars_h[2] = 'M';
	tz_chars_h[3] = 'T';
	if (positive) {
		snprintf(tz_chars_b, sizeof(tz_chars_b), "-%d:%d", hours, minutes);
	} else {
		snprintf(tz_chars_b, sizeof(tz_chars_b), "%d:%d", hours, minutes);
	}
	tz_chars_e[0] = '\n';
	fwrite((char*)tz_chars_h, 1, sizeof(tz_chars_h), fp);
	fwrite((char*)tz_chars_b, 1, strlen(tz_chars_b), fp);
	fwrite((char*)tz_chars_e, 1, sizeof(tz_chars_e), fp);

	fclose(fp);
	fp = NULL;

	return 0;
}

W_S32 W_SysParseTzfile(const W_S8 *tzfile, int *hours, int *minutes)
{
	int ret = 0;
	int tz = 0;
	FILE *fp = NULL;
	tzfile_header_t tz_head;
	int oneTzSectionSize = sizeof(tzfile_header_t)+sizeof(tz)+8;
	char *buf = NULL;

	int fsize = W_SysGetFileSize(tzfile);
	if (fsize <= 0) {
		W_LOGE("file %s size error!\n", tzfile);
		return -1;
	}

	fp = fopen(tzfile, "r");
	if (fp == NULL) {
		W_LOGE("open %s fail!\n", tzfile);
		return -1;
	}

	buf = (char *) calloc(1, fsize);
	if (!buf) {
		ret = -1;
		goto EXIT;
	}
	fread(buf, 1, fsize, fp);
	memcpy(&tz_head, buf, sizeof(tzfile_header_t));
	if (!(tz_head.magic[0] == 'T' &&
		tz_head.magic[1] == 'Z' &&
		tz_head.magic[2] == 'i' &&
		tz_head.magic[3] == 'f' &&
		tz_head.version == '2'))
	{
		ret = -1;
		goto EXIT;
	}
	memcpy(&tz_head, buf + oneTzSectionSize, sizeof(tzfile_header_t));
	if (!(tz_head.magic[0] == 'T' &&
		tz_head.magic[1] == 'Z' &&
		tz_head.magic[2] == 'i' &&
		tz_head.magic[3] == 'f' &&
		tz_head.version == '2'))
	{
		ret = -1;
		goto EXIT;
	}

	memcpy(&tz, buf + sizeof(tzfile_header_t), sizeof(tz));
	tz = ntohl(tz);
	*hours = (tz/60)/60;
	*minutes = (tz/60)%60;

	W_LOGI("tz = %08x, hours = %d, minutes = %d\n", tz, *hours, *minutes);

	ret = 0;

EXIT:
	if (buf) {
		free(buf);
		buf = NULL;
	}
	if (fp) {
		fclose(fp);
		fp = NULL;
	}

	return ret;
}

W_S32 W_SysTZCompare(const char *pstz, int dsthours, int dstminutes, int reverse)
{
	int positive = 0;
	int tz = 0, dsttz = 0;
	int hours = 0, minutes = 0;
	if (pstz[0] != '+' && pstz[0] != '-') {
		W_LOGE("tz format error!\n");
		return 0;
	}

	if (pstz[0] == '+') {
		positive = 1;
	} else if (pstz[0] == '-') {
		positive = 0;
	}

	if (sscanf(&pstz[1], "%d:%d", &hours, &minutes) <= 0) {
		W_LOGE("tz format error!\n");
		return 0;
	}
	W_LOGI("pstz = %s, hours = %d, minutes = %d\n", pstz, hours, minutes);

	if (reverse) {
		positive = !positive;
	}

	tz = (hours*60 + minutes) * 60;
	if (!positive) {
		tz = 0-tz;
	}

	dsttz = (dsthours*60 + dstminutes) * 60;

	return tz == dsttz;
}

W_S32 W_SysSystem(const char *filename, char *const argv[])
{
    struct stat s;
    int status;
    pid_t pid;

    if (stat(filename, &s) != 0) {
        W_LOGE("cannot find '%s'", filename);
        return -1;
    }

    W_LOGI("executing '%s'\n", filename);

    pid = fork();

    if (pid == 0) {
        setpgid(0, getpid());
        /* execute */
        execv(filename, argv);
        W_LOGE("can't run %s (%s)\n", filename, strerror(errno));
        /* exit */
        _exit(0);
    }

    if (pid < 0) {
        W_LOGE("failed to fork and start '%s'\n", filename);
        return -1;
    }

    if (-1 == waitpid(pid, &status, WCONTINUED | WUNTRACED)) {
        W_LOGE("wait for child error\n");
        return -1;
    }

    if (WIFEXITED(status)) {
        W_LOGI("executed '%s' done\n", filename);
    }

    W_LOGI("executed '%s' return %d\n", filename, WEXITSTATUS(status));
    return 0;
}

static ssize_t safe_read(int fd, void *buf, size_t count)
{
	ssize_t n;

	for (;;) {
		n = read(fd, buf, count);
		if (n >= 0 || errno != EINTR)
			break;
		/* Some callers set errno=0, are upset when they see EINTR.
		 * Returning EINTR is wrong since we retry read(),
		 * the "error" was transient.
		 */
		errno = 0;
		/* repeat the read() */
	}

	return n;
}

static ssize_t full_read(int fd, void *buf, size_t len)
{
	ssize_t cc;
	ssize_t total;

	total = 0;

	while (len) {
		cc = safe_read(fd, buf, len);

		if (cc < 0) {
			if (total) {
				/* we already have some! */
				/* user can do another read to know the error code */
				return total;
			}
			return cc; /* read() returns -1 on failure. */
		}
		if (cc == 0)
			break;
		buf = ((char *)buf) + cc;
		total += cc;
		len -= cc;
	}

	return total;
}

W_S32 W_SysFullyRead(W_S32 s32fd, W_VOID *pvBuf, W_S32 s32Nbytes)
{
	return full_read(s32fd, pvBuf, s32Nbytes);
}

static ssize_t safe_write(int fd, const void *buf, size_t count)
{
	ssize_t n;

	for (;;) {
		n = write(fd, buf, count);
		if (n >= 0 || errno != EINTR)
			break;
		/* Some callers set errno=0, are upset when they see EINTR.
		 * Returning EINTR is wrong since we retry write(),
		 * the "error" was transient.
		 */
		errno = 0;
		/* repeat the write() */
	}

	return n;
}

static ssize_t full_write(int fd, const void *buf, size_t len)
{
	ssize_t cc;
	ssize_t total;

	total = 0;

	while (len) {
		cc = safe_write(fd, buf, len);

		if (cc < 0) {
			if (total) {
				/* we already wrote some! */
				/* user can do another write to know the error code */
				return total;
			}
			return cc;  /* write() returns -1 on failure. */
		}

		total += cc;
		buf = ((const char *)buf) + cc;
		len -= cc;
	}

	return total;
}

W_S32 W_SysFullyWrite(W_S32 s32fd, W_VOID *pvBuf, W_S32 s32Nbytes)
{
	return full_write(s32fd, pvBuf, s32Nbytes);
}