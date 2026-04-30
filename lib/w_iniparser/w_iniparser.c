#include "w_iniparser.h"
#include "iniparser.h"
#include "w_type.h"
#include "w_log.h"
#include "w_sys.h"
#include "w_conf.h"
#include "w_conf.h"
#include <sys/file.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>


static char *w_itoa(int value, char *str, int len, int base)
{
    switch (base) {
        case 8:
            snprintf(str, len, "%o", value);
            break;
        case 16:
            snprintf(str, len, "%x", value);
            break;
        case 10:
        default:
            snprintf(str, len, "%d", value);
            break;
    }

    return str;
}

W_S32 W_CfgParseMtd(W_S8 *ps8CfgName, W_ST_Mtd **ppstMtds, W_S32 *ps32MtdCount)
{
    W_S32 s32Ret = W_FAIL;
    W_S32 i = 0;
    W_S32 mtdNum = 0;
    W_ST_Mtd *pstMtds = NULL;

    dictionary *tmp = NULL;
    const char *value = NULL;
    char key[128] = {0};
    int valueInt = 0;

    if (!ps8CfgName || !ppstMtds || !ps32MtdCount) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        return W_FAIL;
    }

    mtdNum = iniparser_getint(tmp, "mtd:mtdNum", -1);
    if (mtdNum < 0) {
        W_LOGE("iniparser_getint mtd:mtdNum = %d\n", mtdNum);
        goto EXIT;
    }

    if (mtdNum == 0) {
        *ppstMtds = NULL;
        *ps32MtdCount = 0;
        return W_SUCC;
    }

    pstMtds = (W_ST_Mtd *) calloc(1, sizeof(W_ST_Mtd) * mtdNum);
    if (!pstMtds) {
        W_LOGE("alloc mem failed\n");
        goto EXIT;
    }
    
    for (i = 0; i < mtdNum; i++) {
        snprintf(key, sizeof(key)-1, "mtd.%d:point", i);
        value = iniparser_getstring(tmp, key, NULL);
        if (!value) {
            W_LOGE("iniparser_getstring %s is NULL\n", key);
            goto EXIT1;
        }
        snprintf(pstMtds[i].as8Point, sizeof(pstMtds[i].as8Point)-1, "%s", value);

        snprintf(key, sizeof(key)-1, "mtd.%d:block", i);
        value = iniparser_getstring(tmp, key, NULL);
        if (!value) {
            W_LOGE("iniparser_getstring %s is NULL\n", key);
            goto EXIT1;
        }
        snprintf(pstMtds[i].as8Block, sizeof(pstMtds[i].as8Block)-1, "%s", value);

        snprintf(key, sizeof(key)-1, "mtd.%d:fs", i);
        value = iniparser_getstring(tmp, key, NULL);
        if (!value) {
            W_LOGE("iniparser_getstring %s is NULL\n", key);
            goto EXIT1;
        }
        snprintf(pstMtds[i].as8Filesystem, sizeof(pstMtds[i].as8Filesystem)-1, "%s", value);

        snprintf(key, sizeof(key)-1, "mtd.%d:flags", i);
        valueInt = iniparser_getint(tmp, key, -1);
        if (valueInt < 0) {
            W_LOGE("iniparser_getint %s = %d\n", key, valueInt);
            goto EXIT1;
        }
        pstMtds[i].s32Flags = valueInt;

        snprintf(key, sizeof(key)-1, "mtd.%d:skip", i);
        pstMtds[i].s32SkipMount = iniparser_getint(tmp, key, 0);
    }

    *ppstMtds = pstMtds;
    *ps32MtdCount = mtdNum;
    s32Ret = W_SUCC;
    goto EXIT;

EXIT1:
    if (pstMtds) {
        free(pstMtds);
        pstMtds = NULL;
    }

EXIT:
    iniparser_freedict(tmp);

    return s32Ret;
}

W_S32 W_CfgParseFile(W_S8 *ps8CfgName, const W_S8 *ps8SecName, W_ST_File **ppstFiles, W_S32 *ps32FileCount)
{
    W_S32 s32Ret = W_FAIL;
    W_S32 i = 0;
    W_S32 j = 0;
    W_ST_File *pstFiles = NULL;
    W_S32 s32FileCount = 0;

    dictionary *tmp = NULL;
    char keym[128] = {0};
    int seclen = 0;

    if (!ps8CfgName || !ps8SecName || !ppstFiles || !ps32FileCount) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        return W_FAIL;
    }

    if (!iniparser_find_entry(tmp, (const char *)ps8SecName)) {
        W_LOGE("ini section: %s not found\n", ps8SecName);
        goto EXIT;
    }

    seclen  = (int)strlen(ps8SecName);
    snprintf(keym, sizeof(keym)-1,  "%s:", ps8SecName);
    for (i = 0 ; i < tmp->size ; i++) {
        if (tmp->key[i] == NULL) {
            continue;
        }

        if (!strncmp(tmp->key[i], keym, seclen+1)) {
            ++s32FileCount;
        }
    }

    pstFiles = (W_ST_File *) malloc(sizeof(W_ST_File) * s32FileCount);
    if (!pstFiles) {
        W_LOGE("alloc mem failed\n");
        goto EXIT;
    }

    for (i = 0 ; i < tmp->size ; i++) {
        if (tmp->key[i] == NULL) {
            continue;
        }

        if (!strncmp(tmp->key[i], keym, seclen+1)) {
            snprintf(pstFiles[j].as8Name, sizeof(pstFiles[j].as8Name)-1, "%s", tmp->val[i]);
            ++j;
        }
    }

    *ppstFiles = pstFiles;
    *ps32FileCount = s32FileCount;
    s32Ret = W_SUCC;

EXIT:
    iniparser_freedict(tmp);

    return s32Ret;
}

static W_S32 _W_CfgParseApp(W_S8 *ps8CfgName, W_S8 *ps8Section, W_ST_AppProc **ppstAppProcs, W_S32 *ps32AppProcCount)
{
    W_S32 s32Ret = W_FAIL;
    W_S32 i = 0;
    W_ST_AppProc *pstAppProcs = NULL;
    W_S32 appNum = 0;

    dictionary *tmp = NULL;
    const char *value = NULL;
    char key[128] = {0};
    int valueInt = 0;

    if (!ps8CfgName || !ps8Section || !ppstAppProcs || !ps32AppProcCount) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        return W_FAIL;
    }

    snprintf(key, sizeof(key)-1, "%s:appNum", ps8Section);
    appNum = iniparser_getint(tmp, key, -1);
    if (appNum < 0) {
        W_LOGE("iniparser_getint %s:appNum = %d\n", ps8Section, appNum);
        goto EXIT;
    }
   
    if (appNum == 0) {
        *ppstAppProcs = NULL;
        *ps32AppProcCount = 0;
        return W_SUCC;
    }

    pstAppProcs = (W_ST_AppProc *) malloc(sizeof(W_ST_AppProc) * appNum);
    if (!pstAppProcs) {
        W_LOGE("alloc mem failed\n");
        goto EXIT;
    }

    for (i = 0; i < appNum; i++) {
        snprintf(key, sizeof(key)-1, "%s.%d:name", ps8Section, i);
        value = iniparser_getstring(tmp, key, NULL);
        if (!value) {
            W_LOGE("iniparser_getstring %s is NULL\n", key);
            goto EXIT1;
        }
        snprintf(pstAppProcs[i].as8Name, sizeof(pstAppProcs[i].as8Name)-1, "%s", value);

        snprintf(key, sizeof(key)-1, "%s.%d:param", ps8Section, i);
        value = iniparser_getstring(tmp, key, NULL);
        if (!value) {
            W_LOGI("iniparser_getstring %s is NULL\n", key);
            memset(pstAppProcs[i].as8Args, 0, sizeof(pstAppProcs[i].as8Args));
        } else {
            snprintf(pstAppProcs[i].as8Args, sizeof(pstAppProcs[i].as8Args)-1, "%s", value);
        }

        snprintf(key, sizeof(key)-1, "%s.%d:logsize", ps8Section, i);
        valueInt = iniparser_getint(tmp, key, -1);
        if (valueInt < 0) {
            W_LOGE("iniparser_getint %s = %d, default 500\n", key, valueInt);
            valueInt = 500;
        }
        pstAppProcs[i].u32LogSize = valueInt;

        snprintf(key, sizeof(key)-1, "%s.%d:delay", ps8Section, i);
        valueInt = iniparser_getint(tmp, key, -1);
        if (valueInt < 0) {
            W_LOGE("iniparser_getint %s = %d\n", key, valueInt);
            goto EXIT1;
        }
        pstAppProcs[i].s32Delay = valueInt;

        snprintf(key, sizeof(key)-1, "%s.%d:run", ps8Section, i);
        valueInt = iniparser_getint(tmp, key, -1);
        if (valueInt < 0) {
            W_LOGE("iniparser_getint %s = %d\n", key, valueInt);
            goto EXIT1;
        }
        pstAppProcs[i].s32Run = valueInt;
    }

    *ppstAppProcs = pstAppProcs;
    *ps32AppProcCount = appNum;
    s32Ret = W_SUCC;
    goto EXIT;

EXIT1:
    if (pstAppProcs) {
        free(pstAppProcs);
        pstAppProcs = NULL;
    }

EXIT:
    iniparser_freedict(tmp);

    return s32Ret;
}

W_S32 W_CfgParseApp(W_S8 *ps8CfgName, W_ST_AppProc **ppstAppProcs, W_S32 *ps32AppProcCount)
{
    return _W_CfgParseApp(ps8CfgName, "app", ppstAppProcs, ps32AppProcCount);
}

W_S32 W_CfgParsePreApp(W_S8 *ps8CfgName, W_ST_AppProc **ppstAppProcs, W_S32 *ps32AppProcCount)
{
    return _W_CfgParseApp(ps8CfgName, "preapp", ppstAppProcs, ps32AppProcCount);
}

W_S32 W_CfgParseOneApp(W_S8 *ps8CfgName, W_S8 *ps8AppName, W_ST_AppProc *pstAppProc)
{
	W_S32 s32Ret = 0;
	W_ST_AppProc *pstAppProcs = NULL;
	W_S32 s32AppProcCount = 0;
	W_S32 i = 0;

	if (!ps8CfgName || !ps8AppName || !pstAppProc) {
		W_LOGE("W_CfgParseOneApp failed: %d\n", s32Ret);
		return W_FAIL;
	}

	s32Ret = W_CfgParseApp(ps8CfgName, &pstAppProcs, &s32AppProcCount);
	if (W_SUCC != s32Ret) {
		W_LOGE("W_CfgParseApp failed: %d\n", s32Ret);
		return W_FAIL;
	}

	for (i = 0; i < s32AppProcCount; ++i) {
		if (!strcmp(ps8AppName, pstAppProcs[i].as8Name)) {
			memcpy(pstAppProc, &pstAppProcs[i], sizeof(W_ST_AppProc));
			s32Ret = W_SUCC;
			goto OUT;
		}
	}

	s32Ret = W_FAIL;

OUT:
	if (pstAppProcs) {
		free(pstAppProcs);
		pstAppProcs = NULL;
	}

	return s32Ret;
}

#define W_TMP_LOCK_FILE "/tmp/usercfg.lock"
#define W_CFG_DEFAULT_SEG_CUSTOMPUSH                "custom_push"
#define W_CFG_DEFAULT_CUSTOMPUSH_ENABLE             0
#define W_CFG_DEFAULT_CUSTOMPUSH_PROTOCOL           1
#define W_CFG_DEFAULT_CUSTOMPUSH_URL                ""
W_S32 W_CfgParseCustomPush(W_S8 *ps8CfgName, W_ST_CustomPush *pstCfg)
{
    dictionary *tmp = NULL;
    const char *value = NULL;

    if (!ps8CfgName || !pstCfg) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        return W_FAIL;
    }

    pstCfg->s32Enable = iniparser_getint(tmp, W_CFG_DEFAULT_SEG_CUSTOMPUSH":enable", W_CFG_DEFAULT_CUSTOMPUSH_ENABLE);
    pstCfg->s32Protocol = iniparser_getint(tmp, W_CFG_DEFAULT_SEG_CUSTOMPUSH":protocol", W_CFG_DEFAULT_CUSTOMPUSH_PROTOCOL);

    value = iniparser_getstring(tmp, W_CFG_DEFAULT_SEG_CUSTOMPUSH":url", W_CFG_DEFAULT_CUSTOMPUSH_URL);
    snprintf(pstCfg->as8PushUrl, sizeof(pstCfg->as8PushUrl), "%s", value);

    return W_SUCC;
}

W_S32 W_CfgDumpCustomPush(W_S8 *ps8CfgName, W_ST_CustomPush *pstCfg)
{
    W_S32 s32Ret = W_FAIL;
    FILE *ini = NULL;
    int fd = 0;

    dictionary *tmp = NULL;
    char val[64] = {0};
    char tmpfile[256] = {0};

    if (!ps8CfgName || !pstCfg) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    fd = open(W_TMP_LOCK_FILE, O_WRONLY | O_CREAT);
    if (fd < 0) {
        W_LOGE("open lockfile %s failed\n", W_TMP_LOCK_FILE);
        return W_FAIL;
    }
    flock(fd, LOCK_EX);

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        flock(fd, LOCK_UN);
        close(fd);
        return W_FAIL;
    }

    if (!iniparser_find_entry(tmp, (const char *)W_CFG_DEFAULT_SEG_CUSTOMPUSH)) {
        s32Ret = iniparser_set(tmp, W_CFG_DEFAULT_SEG_CUSTOMPUSH, NULL);
        if (s32Ret) {
            goto EXIT;
        }
    }

    s32Ret = iniparser_set(tmp, W_CFG_DEFAULT_SEG_CUSTOMPUSH":enable", w_itoa(pstCfg->s32Enable, val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    s32Ret = iniparser_set(tmp, W_CFG_DEFAULT_SEG_CUSTOMPUSH":protocol", w_itoa(pstCfg->s32Protocol, val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    s32Ret = iniparser_set(tmp, W_CFG_DEFAULT_SEG_CUSTOMPUSH":url", (char *)pstCfg->as8PushUrl);
    if (s32Ret) {
        goto EXIT;
    }

    snprintf(tmpfile, sizeof(tmpfile), "/tmp/pf_%010u.ini", W_SysGetMsec());
    if ((ini=fopen(tmpfile, "w+"))==NULL) {
        W_LOGE("cannot open %s\n", tmpfile);
        s32Ret = W_FAIL;
        goto EXIT;
    }
    iniparser_dump_ini(tmp, ini);
    fclose(ini);
    ini = NULL;

    OVOConfCpFile2ConfMTD(ps8CfgName, tmpfile);
    unlink(tmpfile);
    s32Ret = W_SUCC;

EXIT:
    iniparser_freedict(tmp);
    flock(fd, LOCK_UN);
    close(fd);

    return s32Ret;
}

#define W_CFG_DEFAULT_SEG_HEARTBEAT                "hearbeat"
#define W_CFG_DEFAULT_HEARTBEAT_ENABLE             0
#define W_CFG_DEFAULT_HEARTBEAT_PROTOCOL           1
#define W_CFG_DEFAULT_HEARTBEAT_URL                ""
W_S32 W_CfgParseHeartbeat(W_S8 *ps8CfgName, W_ST_CustomPush *pstCfg)
{
    dictionary *tmp = NULL;
    const char *value = NULL;

    if (!ps8CfgName || !pstCfg) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        return W_FAIL;
    }

    pstCfg->s32Enable = iniparser_getint(tmp, W_CFG_DEFAULT_SEG_HEARTBEAT":enable", W_CFG_DEFAULT_HEARTBEAT_ENABLE);
    pstCfg->s32Protocol = iniparser_getint(tmp, W_CFG_DEFAULT_SEG_HEARTBEAT":protocol", W_CFG_DEFAULT_HEARTBEAT_PROTOCOL);

    value = iniparser_getstring(tmp, W_CFG_DEFAULT_SEG_HEARTBEAT":url", W_CFG_DEFAULT_HEARTBEAT_URL);
    snprintf(pstCfg->as8PushUrl, sizeof(pstCfg->as8PushUrl), "%s", value);

    return W_SUCC;
}

W_S32 W_CfgDumpHeartbeat(W_S8 *ps8CfgName, W_ST_CustomPush *pstCfg)
{
    W_S32 s32Ret = W_FAIL;
    FILE *ini = NULL;

    dictionary *tmp = NULL;
    char val[64] = {0};
    char tmpfile[256] = {0};
    int fd = 0;

    if (!ps8CfgName || !pstCfg) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    fd = open(W_TMP_LOCK_FILE, O_WRONLY | O_CREAT);
    if (fd < 0) {
        W_LOGE("open lockfile %s failed\n", W_TMP_LOCK_FILE);
        return W_FAIL;
    }
    flock(fd, LOCK_EX);

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        flock(fd, LOCK_UN);
        close(fd);
        return W_FAIL;
    }


    if (!iniparser_find_entry(tmp, (const char *)W_CFG_DEFAULT_SEG_HEARTBEAT)) {
        s32Ret = iniparser_set(tmp, W_CFG_DEFAULT_SEG_HEARTBEAT, NULL);
        if (s32Ret) {
            goto EXIT;
        }
    }

    s32Ret = iniparser_set(tmp, W_CFG_DEFAULT_SEG_HEARTBEAT":enable", w_itoa(pstCfg->s32Enable, val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    s32Ret = iniparser_set(tmp, W_CFG_DEFAULT_SEG_HEARTBEAT":protocol", w_itoa(pstCfg->s32Protocol, val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    s32Ret = iniparser_set(tmp, W_CFG_DEFAULT_SEG_HEARTBEAT":url", (char *)pstCfg->as8PushUrl);
    if (s32Ret) {
        goto EXIT;
    }

    snprintf(tmpfile, sizeof(tmpfile), "/tmp/pf_%010u.ini", W_SysGetMsec());
    if ((ini=fopen(tmpfile, "w+"))==NULL) {
        W_LOGE("cannot open %s\n", tmpfile);
        s32Ret = W_FAIL;
        goto EXIT;
    }
    iniparser_dump_ini(tmp, ini);
    fclose(ini);
    ini = NULL;

    OVOConfCpFile2ConfMTD(ps8CfgName, tmpfile);
    unlink(tmpfile);
    s32Ret = W_SUCC;

EXIT:
    iniparser_freedict(tmp);
    flock(fd, LOCK_UN);
    close(fd);

    return s32Ret;
}
