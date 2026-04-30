/**
* @file			w_sys.h
* @brief		万店掌系统函数头文件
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

#ifndef _W_SYS_H_
#define _W_SYS_H_

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

#include "w_type.h"
#include <pthread.h>
#include <sys/uio.h>

#define BUILD_INFO						"test"	
#define W_SYS_LIB_VERSION			"1.00.001"					///<版本号

#define W_SysMSleep(x)				usleep((x)*1000)			///<毫秒sleep
#define W_Malloc(x)					calloc(1, (x))

typedef W_VOID (*SysRebootFunc)(W_VOID*);

W_VOID LittleToBig64(W_U8* p_data);
W_VOID LittleToBig32(W_U8* p_data);
W_VOID LittleToBig24(W_U8* p_data);
W_VOID LittleToBig16(W_U8* p_data);


W_VOID W_SysGetVer(W_CHAR* pcVerStr, W_U32 u32StrLen);

W_U32 W_SysGetMsec(void);
W_U32 W_SysGetPassedTime(W_U32 u32BaseTime);

W_S32 W_SysRWLockInit(pthread_rwlock_t* pstRwlock, pthread_rwlockattr_t* pstAttr);
W_VOID W_SysRWLockDestroy(pthread_rwlock_t* pstRwlock, pthread_rwlockattr_t* pstAttr);

W_S32 W_SysFullyWrite(W_S32 s32fd, W_VOID *pvBuf, W_S32 s32Nbytes);
W_S32 W_SysFullyRead(W_S32 s32fd, W_VOID *pvBuf, W_S32 s32Nbytes);

W_S32 W_SysBase64encode(W_CHAR *pcString,W_S32 s32InLen, W_CHAR *pcEncoded,W_S32 s32EnSize, const W_CHAR *pcBasekey);
W_S8 *W_SysBase64Decode(const W_S8 *code);
W_U32 W_SysRandom32(W_U32 u32Seed);
W_S32 W_SysWritev(W_S32 s32fd, struct iovec *pstIov, W_S32 s32Iovcnt);

W_BOOL W_SysIsFileExist(const W_CHAR *pcFile);
W_BOOL W_SysIsProcExist(const W_S8 *ps8Proc);
W_S32 W_SysPipeCall(const W_S8 *as8Cmd, W_S8 *ps8OutBuf, W_S32 s32BufLen);
W_BOOL W_SysFileEqual(const W_S8 *ps8DstFile, const W_S8 *ps8SrcFile);
W_BOOL W_SysFindMtdByMntPoint(const W_S8 *ps8MntDir, W_S8 *ps8Mtd, W_S32 s32Len);
W_BOOL W_SysIsPtnRW(const W_S8 *ps8MntDir);
W_BOOL W_SysIsPtnMount(const W_S8 *ps8MntDir);

W_U32 W_SysCrc32(W_U32 u32Crc, const W_U8 *pu8Buffer, W_U32 u32Size);

W_VOID W_SysReboot(SysRebootFunc pFunc, W_VOID *pArg);


W_S32 W_MsgCreatMsgQueue(W_U32 u32QueueSize, W_CHAR* pcQueueName);
W_VOID W_MsgDestroyMsgID(W_S32 s32MsgID);

W_VOID W_SysFastMemcpy(W_U8* pu8Src, W_U8* pu8Dst, W_U32 u32Len);
W_S32 W_SysGetFileSize(const W_S8 *file);
W_U32 W_SysGetDirSize(const W_S8 *ps8Dir);
W_S32 W_SysDelFirstFileOfDir(const W_S8 *ps8Dir);
W_S32 W_SysRmDir(const W_S8 *ps8Dir);
W_S32 W_SysMkDir(const W_S8 *ps8Dir, mode_t mode);
W_VOID W_SysDelayMs(W_U32 u32Msec);


#define W_SYS_MD5_SIZE		(16)
#define W_SYS_MD5_STR_LEN		(W_SYS_MD5_SIZE * 2)
W_S32 W_SysStringMD5Sum(unsigned char *dest_str, unsigned int dest_len, char *md5_str, int md5_len);
W_S32 W_SysFileMD5Sum(const char *file_path, char *md5_str, int md5_len);
W_S32 W_SysFileCopy(const W_S8 *oldpath, const W_S8 *newpath);

W_S32 W_SysGenTzfile(const W_S8 *pstz, const W_S8 *tzfile, int reverse);
W_S32 W_SysTimeGenTzfile(const W_S8 *tzfile, int time);
W_S32 W_SysParseTzfile(const W_S8 *tzfile, int *hours, int *minutes);
W_S32 W_SysTZCompare(const char *pstz, int dsthours, int dstminutes, int reverse);

W_S32 W_SysSystem(const char *filename, char *const argv[]);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* _W_SYS_H_ */

