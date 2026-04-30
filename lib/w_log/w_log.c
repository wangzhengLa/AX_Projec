#include <sys/types.h>
#include <sys/socket.h>
#include <sys/file.h>
#include <sys/signal.h>
#include <sys/stat.h>
#include <stdlib.h>

#include <sys/uio.h>
#include <sys/wait.h>
#include <netdb.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>
#include <stdarg.h>
#include <paths.h>
#include <stdio.h>
#include <ctype.h>
#include <signal.h>
#include <pthread.h>
#include <sys/time.h>
#include <time.h>

#include "w_log.h"

#define ARRAY_SIZE(n) (sizeof(n)/sizeof((n)[0]))

static pthread_mutex_t g_stPthreadLock = PTHREAD_MUTEX_INITIALIZER;
static W_S8 g_as8LogTag[32];                  /* string to tag the entry with */
static W_U32 g_u32LogOption = LOG_PID;
static W_U32 g_u32LogLevel  = W_LOG_LEVEL; 
static W_BOOL g_bLogStdout  = W_TRUE;       /* 设置LOG是否输出到标准输出 */
static W_S8 g_ps8File[128];
static FILE *g_pFile = NULL;
static W_S32 g_s32FileSize = LOCAL_LOG_DEFAULT_SIZE;

W_LOG_Func g_pLogFunc = W_LOG_Log;


W_S8 g_s8LevelNames[][8] = {
    "emerg",
    "alert",
    "crit",
    "error",
    "warning",
    "notice",
    "info",
    "debug"
};

static W_VOID W_Syslog(W_S32 s32Pri, const W_S8 *ps8Fmt, va_list pstVaList)
{
	W_S8  as8LogLine[LOG_MAX_LINE_LEN + 2];
    W_S32 s32Len = 0;

    memset(as8LogLine, 0, ARRAY_SIZE(as8LogLine));

    pthread_mutex_lock(&g_stPthreadLock);
    /* See if we should just throw out this message according to g_u32LogLevel. */
    if (LOG_PRI(s32Pri) > g_u32LogLevel) {
    	pthread_mutex_unlock(&g_stPthreadLock);
    	return;
    }
    pthread_mutex_unlock(&g_stPthreadLock);

    s32Len = vsnprintf(as8LogLine, LOG_MAX_LINE_LEN - s32Len, ps8Fmt, pstVaList);  
    
    if (s32Len >= LOG_MAX_LINE_LEN) {
        s32Len = LOG_MAX_LINE_LEN;
        as8LogLine[s32Len] = '\n';
        s32Len++;
    }
    
    as8LogLine[s32Len] = '\0';

    // sleep 10 ms
    // usleep(10000);

	syslog(s32Pri, "%s", as8LogLine);
}


static int copy_file(int in, char *newpath)
{
    char block[4096];
    int out;
    int nread;
    int cur = 0;

    if( (out = open( newpath,  O_WRONLY | O_CREAT | O_TRUNC)) < 0 )
    {
        perror(newpath);
        return -errno;
    }

    cur = lseek(in, 0, SEEK_CUR);
    lseek(in, 0, SEEK_SET);
    while(( nread = read(in, block, sizeof(block)) ) > 0)
    {
        write(out, block, nread);
    }
    lseek(in, cur, SEEK_SET);

    fsync(out);
    close(out);
    return 0;
}

static W_VOID W_Log2File(const W_S8 *ps8Str)
{
    if (g_pFile == NULL) {
        return;
    }

    int fd = 0;
    struct stat st;
    char baklog[256] = {0};
    snprintf(baklog, sizeof(baklog), "%s.bak", g_ps8File);

    if (strlen(g_ps8File) > 0) {
        fd = fileno(g_pFile);
        if (fd < 0) {
            goto ERR1;
        }

        if (flock(fd, LOCK_EX)!=0) {
            goto ERR1;
        }

        if (fstat(fd, &st) != 0) {
            goto ERR2;
        }

        if (st.st_size > 0 && st.st_size > g_s32FileSize) {
            copy_file(fd, baklog);
            if (ftruncate(fd, 0) != 0) {
                goto ERR2;
            }
        }

        lseek(fd, 0, SEEK_END);

        if (write(fd, ps8Str, strlen(ps8Str)) < 0) {
            goto ERR2;
        }

        flock(fd, LOCK_UN);
    }
    return;

ERR2:
    flock(fd, LOCK_UN);
ERR1:
    return;
}

static W_VOID W_LocalLog(W_S32 s32Pri, const W_S8 *ps8Fmt, va_list pstVaList)
{
	W_S8  as8LogLine[LOG_MAX_LINE_LEN + 2];
    W_S32 s32Len = 0;
    struct timeval tv;
    struct tm *ptm = NULL;
    int s32MaxLogSize = ARRAY_SIZE(as8LogLine)-1;

    memset(as8LogLine, 0, ARRAY_SIZE(as8LogLine));

    pthread_mutex_lock(&g_stPthreadLock);
    /* See if we should just throw out this message according to g_u32LogLevel. */
    if (LOG_PRI(s32Pri) > g_u32LogLevel) {
    	pthread_mutex_unlock(&g_stPthreadLock);
    	return;
    }

    gettimeofday(&tv, NULL);
    ptm = localtime(&tv.tv_sec);

    s32Len = snprintf(as8LogLine, s32MaxLogSize, "[%04d-%02d-%02d %02d:%02d:%02d.%06ld]",
    (ptm->tm_year+1900), ptm->tm_mon+1, ptm->tm_mday,
    ptm->tm_hour, ptm->tm_min, ptm->tm_sec, tv.tv_usec%1000000);

    s32Len += vsnprintf(as8LogLine + s32Len, s32MaxLogSize - s32Len, ps8Fmt, pstVaList);
    
    if (s32Len >= s32MaxLogSize) {
        s32Len = s32MaxLogSize-1;
        as8LogLine[s32Len] = '\n';
        s32Len++;
    }
    
    as8LogLine[s32Len] = '\0';

    // sleep 10 ms
    // usleep(10000);
    if (g_bLogStdout) {
        printf("%s", as8LogLine);
        fflush(stdout);
    }
	
    W_Log2File(as8LogLine);

    pthread_mutex_unlock(&g_stPthreadLock);
}

static W_VOID W_LOG_GetProcessNameByPid(W_S32 s32Pid, W_S8 *ps8ProcName, W_S32 s32Len)
{
    W_S8 as8FileName[128];
    FILE *pstFile = NULL;
    W_S8 as8Buf[128];
    W_S8 *ps8Cur = NULL;
    W_S8 *ps8Tmp = NULL;

    if (NULL == ps8ProcName)
    {
        return;
    }

    memset(as8FileName, 0, ARRAY_SIZE(as8FileName));
    sprintf(as8FileName, "/proc/%d/status", s32Pid);

    pstFile = fopen(as8FileName, "r");
    if (NULL != pstFile)
    {
        memset(as8Buf, 0, ARRAY_SIZE(as8Buf));
        /* read the first line */
        if (NULL != fgets(as8Buf, ARRAY_SIZE(as8Buf) - 1, pstFile))
        {
            ps8Cur = strchr(as8Buf, ':');
            if (NULL != ps8Cur)
            {
                ps8Cur++;
                while(isspace(*ps8Cur))
                {
                    ps8Cur++;
                }

                ps8Tmp = ps8Cur;
                while (!isspace(*ps8Cur))
                {
                    ps8Cur++;
                }
                
                if (strlen(ps8Cur) < (size_t)s32Len)
                {
                    memcpy(ps8ProcName, ps8Tmp, (ps8Cur-ps8Tmp));
                    ps8ProcName[ps8Cur-ps8Tmp] = '\0';
                }
            }
        }
        else
        {
            strcpy(ps8ProcName, "");
        }
        fclose(pstFile);
    }
}

static W_VOID W_LOG_SetTag(W_S8 *ps8Tag)
{
	pthread_mutex_lock(&g_stPthreadLock);
	if (ps8Tag != NULL) {
		memset(g_as8LogTag, 0, ARRAY_SIZE(g_as8LogTag));
		strncpy(g_as8LogTag, ps8Tag, ARRAY_SIZE(g_as8LogTag)-1);
	}
	pthread_mutex_unlock(&g_stPthreadLock);
}

static W_VOID W_LOG_SetOption(W_U32 u32Option)
{
    pthread_mutex_lock(&g_stPthreadLock);
    g_u32LogOption = u32Option;
    pthread_mutex_unlock(&g_stPthreadLock);
}

static W_VOID W_LOG_SetLevel(W_U32 u32Level)
{
    pthread_mutex_lock(&g_stPthreadLock);
    g_u32LogLevel = LOG_PRI(u32Level);
    pthread_mutex_unlock(&g_stPthreadLock);
}

static W_VOID LOG_SigHandle(W_S32 slSigNum, siginfo_t *pstSigInfo, W_VOID *pCruft)
{
    W_U32 u32SigPara;
    W_U32 u32LogOption;
    W_U32 u32LogLevel;
    
    u32SigPara = (W_U32)pstSigInfo->si_value.sival_int;
    
    u32LogOption = GET_LOG_OPTION(u32SigPara);
    u32LogLevel  = GET_LOG_LEVEL(u32SigPara);

    setlogmask(LOG_UPTO(u32LogLevel));

    W_LOG_SetOption(u32LogOption);
    W_LOG_SetLevel(u32LogLevel);
}

/**
* @brief	打开W_LOG系统
* @param	ps8Tag		日志Tag字段，如果传入NULL则使用"当前应用名"
* @param	s32Option	日志Option字段，LOG_PID, LOG_CONS...
* @param	s32Facility	日志Facility字段，LOG_USER, LOG_DAEMON, LOG_KERN...
* @return   W_VOID
* @see      N/A
* @note     N/A 		可选，如果不调用W_LOG_OpenLog直接使用W_LOG_Log，则使用默认的参数配置:
*						ps8Tag:"syslog", "s32Option", W_LOG_LEVEL, s32Facility:"LOG_USER"
*/
W_VOID W_LOG_OpenLog(W_S8 *ps8Tag, W_S32 s32Option, W_S32 s32Facility)
{
	struct sigaction stAct;
    struct sigaction stOldAct;
    W_S8 as8TagName[32];

 //    if (0 != pthread_mutex_init(&g_stPthreadLock, NULL)) {
	// 	return;
	// }

	memset(as8TagName, 0, ARRAY_SIZE(as8TagName));

	if (ps8Tag == NULL)
		W_LOG_GetProcessNameByPid(getpid(), as8TagName, ARRAY_SIZE(as8TagName));
	else
		strncpy(as8TagName, ps8Tag, ARRAY_SIZE(as8TagName)-1);

    W_LOG_SetTag(as8TagName);
    W_LOG_SetOption((W_U32)s32Option);
    W_LOG_SetLevel(LOG_INFO);
    
    openlog(g_as8LogTag, s32Option, s32Facility);
    setlogmask(LOG_UPTO(LOG_INFO));
    
    g_pLogFunc = W_LOG_Log;
    /* register signal SIGLOGLVL handle */
    sigemptyset(&stAct.sa_mask);
    stAct.sa_flags     = SA_SIGINFO;
    stAct.sa_sigaction = LOG_SigHandle;
    
    if (0 != sigaction(SIGLOGLVL, &stAct, &stOldAct)) {
        W_LOG_Log(LOG_ERR, "Call sigaction fail.\n");
    }
}

/**
* @brief	设置LOG等级
* @param	u32Level		日志等级，LOG_DEBUG, LOG_INFO...
* @return   W_VOID
* @see      N/A
* @note     N/A
*/
W_VOID W_LOG_Level(W_U32 u32Level)
{
    W_U32 u32LogLevel;
    
    u32LogLevel  = GET_LOG_LEVEL(u32Level);

    setlogmask(LOG_UPTO(u32LogLevel));

    W_LOG_SetLevel(u32LogLevel);
}

/**
* @brief    设置LOG大小
* @param    u32LogSize        日志大小, 单位BK
* @return   W_VOID
* @see      N/A
* @note     N/A
*/
W_VOID W_LOG_LogSize(W_U32 u32LogSize)
{
    pthread_mutex_lock(&g_stPthreadLock);
    g_s32FileSize = u32LogSize;
    pthread_mutex_unlock(&g_stPthreadLock);
}

/**
* @brief    设置LOG是否输出到标准输出
* @param    bOn        W_TRUE, W_FALSE
* @return   W_VOID
* @see      N/A
* @note     N/A
*/
W_VOID W_LOG_Stdout(W_BOOL bOn)
{
    pthread_mutex_lock(&g_stPthreadLock);
    g_bLogStdout = bOn;
    pthread_mutex_unlock(&g_stPthreadLock);
}

/**
* @brief	打印syslog
* @param	s32Pri		日志Level和Facility, LOG_INFO | LOG_USER
* @param	ps8Fmt		日志格式化
* @param	...			日志内容
* @return   W_VOID
* @see      N/A
* @note     N/A
*/
W_VOID W_LOG_Log(W_S32 s32Pri, const W_S8 *ps8Fmt, ...)
{
	va_list args;

	va_start(args, ps8Fmt);
	W_Syslog(s32Pri, ps8Fmt, args);
	va_end(args);
}

/**
* @brief	简单打印
* @param	s32Pri		日志Level和Facility, LOG_INFO | LOG_USER
* @param	ps8Fmt		日志格式化
* @param	...			日志内容
* @return   W_VOID
* @see      N/A
* @note     N/A
*/
W_VOID W_LOG_LocalLog(W_S32 s32Pri, const W_S8 *ps8Fmt, ...)
{
	va_list args;

	va_start(args, ps8Fmt);
	W_LocalLog(s32Pri, ps8Fmt, args);
	va_end(args);
}

/**
* @brief	简单打印
* @param    ps8File     log保存文件
* @param    s32FileSize log文件大小
* @return   W_VOID
* @see      N/A
* @note     N/A         ps8File参数只对W_LOG_LocalLog有效，W_LOG_Log保存的文件在syslog.conf中定义
*/
W_VOID W_LOG_RegLocalLog(const W_S8 *ps8File, W_S32 s32FileSize)
{
	g_pLogFunc = W_LOG_LocalLog;

    pthread_mutex_lock(&g_stPthreadLock);
    if (ps8File != NULL) {
        if (0 == strcmp(ps8File, g_ps8File) && g_pFile != NULL) {
            pthread_mutex_unlock(&g_stPthreadLock);
            return;
        }
        
        memset(g_ps8File, 0, ARRAY_SIZE(g_ps8File));
        strncpy(g_ps8File, ps8File, ARRAY_SIZE(g_ps8File) - 1);

        if (g_pFile != NULL) {
           fclose(g_pFile);
           g_pFile = NULL;
        }
        g_pFile = fopen(g_ps8File, "a+");
        if (g_pFile != NULL) {
            g_s32FileSize = s32FileSize;
        }
    } else {
        if (g_pFile != NULL) {
           fclose(g_pFile);
           g_pFile = NULL;
        }
    }
    pthread_mutex_unlock(&g_stPthreadLock);
}

/**
* @brief	关闭日志
* @param	W_VOID
* @return   W_VOID
* @see      N/A
* @note     N/A 		可选
*/
W_VOID W_LOG_CloseLog()
{
	pthread_mutex_lock(&g_stPthreadLock);
    
    g_u32LogOption = LOG_PID;
    g_u32LogLevel  = W_LOG_LEVEL;

    if (g_pFile != NULL) {
       fclose(g_pFile);
       g_pFile = NULL;
    }
	pthread_mutex_unlock(&g_stPthreadLock);

    closelog();
}
