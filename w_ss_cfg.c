#include <stdlib.h>

#include "w_type.h"
#include "w_log.h"
#include "w_sys.h"
#include "w_dev.h"
#include "iniparser.h"

#include "w_ss.h"
#include "w_ss_cfg.h"

//为配置文件管理（如 iniparser）提供统一的格式化输出接口
//将浮点数转换成字符串，保留两位小数
static char *w_ftoa(float value, char *str, int len)
{
    snprintf(str, len, "%.2f", value);
    return str;
}
//将整数按照指定的进制（Base）转换成字符串。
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


#define W_CFG_DEFAULT_SEG_BODY                      "body"
#define W_CFG_DEFAULT_BODY_RTPATH                   "/data/body/rtpath"
#define W_CFG_DEFAULT_BODY_BKPATH                   "/data/body/bkpath"
#define W_CFG_DEFAULT_BODY_BASEURL                  "http://www.ovopark.com/service/getServerMap.action"
#define W_CFG_DEFAULT_BODY_BASEURL_JSONKEY          "zuulServerUrl"
#define W_CFG_DEFAULT_BODY_POSTURI                  "shopweb-ipos/iposDeviceAlert/uploadImage"
#define W_CFG_DEFAULT_BODY_DEFAULT_POSTURL          "http://121.40.179.54:9527"
W_S32 W_CfgParseBody(const W_S8 *ps8CfgName, W_ST_BodyCfg *pstBodyCfg)
{
    dictionary *tmp = NULL;
    const char *value = NULL;

    if (!ps8CfgName || !pstBodyCfg) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        return W_FAIL;
    }

    ///<实时人形数据存放路径
    value = iniparser_getstring(tmp, W_CFG_DEFAULT_SEG_BODY":rtpath", W_CFG_DEFAULT_BODY_RTPATH);
    snprintf(pstBodyCfg->as8BodyPath, sizeof(pstBodyCfg->as8BodyPath), "%s", value);

    ///<备份人形数据存放路径
    value = iniparser_getstring(tmp, W_CFG_DEFAULT_SEG_BODY":bkpath", W_CFG_DEFAULT_BODY_BKPATH);
    snprintf(pstBodyCfg->as8BodyBackupPath, sizeof(pstBodyCfg->as8BodyBackupPath), "%s", value);

    ///<获取上传接口的接口
    value = iniparser_getstring(tmp, W_CFG_DEFAULT_SEG_BODY":baseurl", W_CFG_DEFAULT_BODY_BASEURL);
    snprintf(pstBodyCfg->as8BaseUrl, sizeof(pstBodyCfg->as8BaseUrl), "%s", value);

    ///<获取上传接口的key
    value = iniparser_getstring(tmp, W_CFG_DEFAULT_SEG_BODY":baseurljsonkey", W_CFG_DEFAULT_BODY_BASEURL_JSONKEY);
    snprintf(pstBodyCfg->as8BaseUrlKey, sizeof(pstBodyCfg->as8BaseUrlKey), "%s", value);

    ///<上传接口uri
    value = iniparser_getstring(tmp, W_CFG_DEFAULT_SEG_BODY":posturi", W_CFG_DEFAULT_BODY_POSTURI);
    snprintf(pstBodyCfg->as8PostUri, sizeof(pstBodyCfg->as8PostUri), "%s", value);

    ///<默认上传地址
    value = iniparser_getstring(tmp, W_CFG_DEFAULT_SEG_BODY":defaultposturl", W_CFG_DEFAULT_BODY_DEFAULT_POSTURL);
    snprintf(pstBodyCfg->as8PostDefaultUrl, sizeof(pstBodyCfg->as8PostDefaultUrl), "%s", value);

    return W_SUCC;
}

W_S32 W_CfgParseVideo(const W_S8 *ps8CfgName, W_ST_VidEncCfg **ppstVidCfgs, W_S32 *ps32CfgCount)
{
    W_S32 s32Ret = W_FAIL;
    W_S32 i = 0;
    W_S32 j = 0;
    W_S32 s32Val = 0;
    W_ST_VidEncCfg *pstVidCfgs = NULL;
    W_S32 s32CfgCount = 0;
    W_ST_DevManufactureInfo stDevInfo = {0};
    W_ST_VidEncCfg          stVidCfgDefault[W_MAX_VENC_NUM];
    dictionary *tmp = NULL;
    const char *value = NULL, *vDefEncFormat=NULL;
    char key[256] = {0};

    if (!ps8CfgName || !ppstVidCfgs || !ps32CfgCount) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    memset(&stVidCfgDefault, 0, sizeof(stVidCfgDefault));
    s32Ret = W_DevReadManufactureInfo(&stDevInfo);
    if (s32Ret != W_SUCC) {
        W_LOGE("fail at: W_DevReadManufactureInfo, errno=%d\n",s32Ret);
        W_DevSetDefManufactureInfo(&stDevInfo);
    }
    W_LOGI("Model: %s\n", stDevInfo.cModelNum);
    vDefEncFormat = strcmp(stDevInfo.cModelNum, "robot-dome")==0 ? "h264":"h265";

    for(i=0; i<W_MAX_VENC_NUM; i++)
    {
        stVidCfgDefault[i].s32FPS = 25;
        stVidCfgDefault[i].s32Gop = 50;
        stVidCfgDefault[i].s32BitrateControl = 0;
        stVidCfgDefault[i].s32H264Profile = 1;
        stVidCfgDefault[i].s32H264MaxQP = 40;
        stVidCfgDefault[i].s32H264MinQP = 30;
        stVidCfgDefault[i].s32ResolutionNum = W_MAX_RESOLUTION_NUM;

        if(i==W_VIDEO_CHN_ID_MAIN)
        {
            stVidCfgDefault[i].s32Bitrate = 2048;
            if((strcmp(stDevInfo.cModelNum, "D6P-C")==0) || (strcmp(stDevInfo.cModelNum, "D6P-C Ver.B")==0))
            {
                stVidCfgDefault[i].s32Width             = 2304;
                stVidCfgDefault[i].s32Height            = 1296;

            }
            else
            {
                stVidCfgDefault[i].s32Width             = 2560;
                stVidCfgDefault[i].s32Height            = 1440;
            }
            stVidCfgDefault[i].a2s32Resolution[0][0]= stVidCfgDefault[i].s32Width;
            stVidCfgDefault[i].a2s32Resolution[0][1]= stVidCfgDefault[i].s32Height;
            stVidCfgDefault[i].a2s32Resolution[1][0]= 1920;
            stVidCfgDefault[i].a2s32Resolution[1][1]= 1080;
            stVidCfgDefault[i].a2s32Resolution[2][0]= 1280;
            stVidCfgDefault[i].a2s32Resolution[2][1]= 720;
        }
        else
        {
            stVidCfgDefault[i].s32Bitrate           = 512;
            stVidCfgDefault[i].s32Width             = 640;
            stVidCfgDefault[i].s32Height            = 480;
            stVidCfgDefault[i].a2s32Resolution[0][0]= 1280;
            stVidCfgDefault[i].a2s32Resolution[0][1]= 720;
            stVidCfgDefault[i].a2s32Resolution[1][0]= 640;
            stVidCfgDefault[i].a2s32Resolution[1][1]= 480;
            stVidCfgDefault[i].a2s32Resolution[2][0]= 640;
            stVidCfgDefault[i].a2s32Resolution[2][1]= 360;
        }
    }

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        return W_FAIL;
    }

    s32CfgCount = iniparser_getint(tmp, "video:videoNum", W_MAX_VENC_NUM);
    if (s32CfgCount > W_MAX_VENC_NUM) {
        s32CfgCount = W_MAX_VENC_NUM;
    }

    pstVidCfgs = (W_ST_VidEncCfg *) malloc(sizeof(W_ST_VidEncCfg) * s32CfgCount);
    if (!pstVidCfgs) {
        W_LOGE("alloc mem failed\n");
        goto EXIT;
    }

    for (i = 0; i < s32CfgCount; i++) {
        /* 视频编码类型 */
        snprintf(key, sizeof(key)-1, "video.%d:enctype", i);
        value = iniparser_getstring(tmp, key, vDefEncFormat);
        if (!strcmp(value, "h264")) {
            pstVidCfgs[i].s32EncType = W_PT_H264;
        } else if (!strcmp(value, "h265")) {
            pstVidCfgs[i].s32EncType = W_PT_H265;
        } else if (!strcmp(value, "mjpeg")) {
            pstVidCfgs[i].s32EncType = W_PT_MJPEG;
        } else if (!strcmp(value, "jpeg")) {
            pstVidCfgs[i].s32EncType = W_PT_JPEG;
        } else {
            W_LOGE("invalid video payload type: %s\n", value);
            goto EXIT1;
        }
        /* 是否开启SmartH265 */
        snprintf(key, sizeof(key)-1, "video.%d:smartEnable", i);
        s32Val = iniparser_getint(tmp, key, 0);
        if(pstVidCfgs[i].s32EncType == W_PT_H265 && s32Val==1)
            pstVidCfgs[i].s32EncType = W_PT_H265_PLUS;

        /* 视频宽度 */
        snprintf(key, sizeof(key)-1, "video.%d:width", i);
        pstVidCfgs[i].s32Width = iniparser_getint(tmp, key, stVidCfgDefault[i].s32Width);

        /* 视频高度 */
        snprintf(key, sizeof(key)-1, "video.%d:height", i);
        pstVidCfgs[i].s32Height = iniparser_getint(tmp, key, stVidCfgDefault[i].s32Height);

        /* 帧率 */
        snprintf(key, sizeof(key)-1, "video.%d:fps", i);
        pstVidCfgs[i].s32FPS = iniparser_getint(tmp, key, stVidCfgDefault[i].s32FPS);
        W_LOGE("cfg__s32FPS:%d\n",pstVidCfgs[i].s32FPS);
        /* I帧间隔 */
        snprintf(key, sizeof(key)-1, "video.%d:gop", i);
        pstVidCfgs[i].s32Gop = iniparser_getint(tmp, key, stVidCfgDefault[i].s32Gop);

        /* 码率控制 */
        snprintf(key, sizeof(key)-1, "video.%d:bitrate", i);
        pstVidCfgs[i].s32Bitrate = iniparser_getint(tmp, key, stVidCfgDefault[i].s32Bitrate);

        /* 码流控制模式 */
        snprintf(key, sizeof(key)-1, "video.%d:bitratecontrol", i);
        pstVidCfgs[i].s32BitrateControl = iniparser_getint(tmp, key, stVidCfgDefault[i].s32BitrateControl);

        /* H264 Profile */
        snprintf(key, sizeof(key)-1, "video.%d:h264profile", i);
        pstVidCfgs[i].s32H264Profile = iniparser_getint(tmp, key, stVidCfgDefault[i].s32H264Profile);

        /* H264最大QP值 */
        snprintf(key, sizeof(key)-1, "video.%d:h264maxqp", i);
        pstVidCfgs[i].s32H264MaxQP = iniparser_getint(tmp, key, stVidCfgDefault[i].s32H264MaxQP);

        /* H264最小QP值 */
        snprintf(key, sizeof(key)-1, "video.%d:h264minqp", i);
        pstVidCfgs[i].s32H264MinQP = iniparser_getint(tmp, key, stVidCfgDefault[i].s32H264MinQP);

        /* 支持的分辨率个数 */
        snprintf(key, sizeof(key)-1, "video.%d:support_resolution_num", i);
        pstVidCfgs[i].s32ResolutionNum = iniparser_getint(tmp, key, stVidCfgDefault[i].s32ResolutionNum);

        for (j = 0; j < pstVidCfgs[i].s32ResolutionNum; j++) {
            /* 支持的分辨宽度 */
            snprintf(key, sizeof(key)-1, "video.%d:support_width.%d", i, j);
            pstVidCfgs[i].a2s32Resolution[j][0] = iniparser_getint(tmp, key, stVidCfgDefault[i].a2s32Resolution[j][0]);

            /* 支持的分辨高度 */
            snprintf(key, sizeof(key)-1, "video.%d:support_height.%d", i, j);
            pstVidCfgs[i].a2s32Resolution[j][1] = iniparser_getint(tmp, key, stVidCfgDefault[i].a2s32Resolution[j][1]);

            if (pstVidCfgs[i].a2s32Resolution[j][0] > stVidCfgDefault[i].a2s32Resolution[j][0] ||
                pstVidCfgs[i].a2s32Resolution[j][1] > stVidCfgDefault[i].a2s32Resolution[j][1]) {
                pstVidCfgs[i].a2s32Resolution[j][0] = stVidCfgDefault[i].a2s32Resolution[j][0];
                pstVidCfgs[i].a2s32Resolution[j][1] = stVidCfgDefault[i].a2s32Resolution[j][1];
            }
        }

        /* 超出最大 w x h  */
        if (pstVidCfgs[i].s32Width > pstVidCfgs[i].a2s32Resolution[0][0]
            || pstVidCfgs[i].s32Height > pstVidCfgs[i].a2s32Resolution[0][1]) {
            pstVidCfgs[i].s32Width = pstVidCfgs[i].a2s32Resolution[0][0];
            pstVidCfgs[i].s32Height = pstVidCfgs[i].a2s32Resolution[0][1];
        }
    }

    *ppstVidCfgs = pstVidCfgs;
    *ps32CfgCount = s32CfgCount;
    s32Ret = W_SUCC;
    goto EXIT;

EXIT1:
    if (pstVidCfgs) {
        free(pstVidCfgs);
        pstVidCfgs = NULL;
    }

EXIT:
    iniparser_freedict(tmp);

    return s32Ret;
}

W_S32 W_CfgDumpVideo(const W_S8 *ps8CfgName, W_ST_VidEncCfg *pstVidCfgs, W_S32 s32CfgCount)
{
    W_S32 s32Ret = W_FAIL;
    FILE *ini = NULL;

    dictionary *tmp = NULL;
    char val[64] = {0};
    char tmpfile[256] = {0};
    char key[256] = {0};
    W_ST_VidEncCfg *pstVidCfg = NULL;
    W_S32 i = 0, j=0, s32SmartEnable=0;

    if (!ps8CfgName || !pstVidCfgs) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    if (s32CfgCount > W_MAX_VENC_NUM || s32CfgCount < 1) {
        W_LOGE("input param invalid, count %d not (1, %d]\n", s32CfgCount, W_MAX_VENC_NUM);
        return W_FAIL;
    }

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        return W_FAIL;
    }

    if (!iniparser_find_entry(tmp, (const char *)"video")) {
        s32Ret = iniparser_set(tmp, "video", NULL);
        if (s32Ret) {
            goto EXIT;
        }
    }

    s32Ret = iniparser_set(tmp, "video:videonum", w_itoa(s32CfgCount, val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    for (i = 0; i < s32CfgCount; i++) {
        pstVidCfg = &pstVidCfgs[i];

        snprintf(key, sizeof(key)-1, "video.%d", i);
        if (!iniparser_find_entry(tmp, (const char *)key)) {
            s32Ret = iniparser_set(tmp, key, NULL);
            if (s32Ret) {
                goto EXIT;
            }
        }

        /* 视频编码类型 */
        s32SmartEnable = 0;
        snprintf(key, sizeof(key)-1, "video.%d:enctype", i);
        if (pstVidCfg->s32EncType == W_PT_H264) {
            s32Ret = iniparser_set(tmp, key, "h264");
        } else if (pstVidCfg->s32EncType == W_PT_H265) {
            s32Ret = iniparser_set(tmp, key, "h265");
        } else if (pstVidCfg->s32EncType == W_PT_H265_PLUS) {
            s32Ret = iniparser_set(tmp, key, "h265");
            s32SmartEnable = 1;
        } else if (pstVidCfg->s32EncType == W_PT_MJPEG) {
            s32Ret = iniparser_set(tmp, key, "mjpeg");
        } else if (pstVidCfg->s32EncType == W_PT_JPEG) {
            s32Ret = iniparser_set(tmp, key, "jpeg");
        } else {
            W_LOGE("Invalid enctype %d\n", pstVidCfg->s32EncType);
            s32Ret = -1;
        }
        if (s32Ret) {
            goto EXIT;
        }

        snprintf(key, sizeof(key)-1, "video.%d:smartEnable", i);
        s32Ret = iniparser_set(tmp, key, w_itoa(s32SmartEnable, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        /* 视频宽度 */
        snprintf(key, sizeof(key)-1, "video.%d:width", i);
        s32Ret = iniparser_set(tmp, key, w_itoa((int)pstVidCfg->s32Width, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        /* 视频高度 */
        snprintf(key, sizeof(key)-1, "video.%d:height", i);
        s32Ret = iniparser_set(tmp, key, w_itoa((int)pstVidCfg->s32Height, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        /* 帧率 */
        snprintf(key, sizeof(key)-1, "video.%d:fps", i);
        s32Ret = iniparser_set(tmp, key, w_itoa((int)pstVidCfg->s32FPS, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        /* I帧间隔 */
        snprintf(key, sizeof(key)-1, "video.%d:gop", i);
        s32Ret = iniparser_set(tmp, key, w_itoa((int)pstVidCfg->s32Gop, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        /* 码率控制 */
        snprintf(key, sizeof(key)-1, "video.%d:bitrate", i);
        s32Ret = iniparser_set(tmp, key, w_itoa((int)pstVidCfg->s32Bitrate, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        /* 码流控制模式 */
        snprintf(key, sizeof(key)-1, "video.%d:bitratecontrol", i);
        s32Ret = iniparser_set(tmp, key, w_itoa((int)pstVidCfg->s32BitrateControl, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        /* H264 Profile */
        snprintf(key, sizeof(key)-1, "video.%d:h264profile", i);
        s32Ret = iniparser_set(tmp, key, w_itoa((int)pstVidCfg->s32H264Profile, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        /* H264最大QP值 */
        snprintf(key, sizeof(key)-1, "video.%d:h264maxqp", i);
        s32Ret = iniparser_set(tmp, key, w_itoa((int)pstVidCfg->s32H264MaxQP, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        /* H264最小QP值 */
        snprintf(key, sizeof(key)-1, "video.%d:h264minqp", i);
        s32Ret = iniparser_set(tmp, key, w_itoa((int)pstVidCfg->s32H264MinQP, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        for(j=0; j<pstVidCfg->s32ResolutionNum;j++)
        {
            snprintf(key, sizeof(key)-1, "video.%d:support_width.%d", i, j);
            s32Ret = iniparser_set(tmp, key, w_itoa((int)pstVidCfg->a2s32Resolution[j][0], val, sizeof(val), 10));
            if (s32Ret) {
                goto EXIT;
            }

            snprintf(key, sizeof(key)-1, "video.%d:support_height.%d", i, j);
            s32Ret = iniparser_set(tmp, key, w_itoa((int)pstVidCfg->a2s32Resolution[j][1], val, sizeof(val), 10));
            if (s32Ret) {
                goto EXIT;
            }
        }
    }

    snprintf(tmpfile, sizeof(tmpfile), "/tmp/ss_%010u.ini", W_SysGetMsec());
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

    return s32Ret;
}


#define W_CFG_SECTION_AUDIO                 "audio"
#define W_CFG_DEFAULT_AUDIO_ENCTYPE         "g711a"
#define W_CFG_DEFAULT_AUDIO_SAMPLERATE      (W_IPCSS_AU_SAMPERATE_8000)
#define W_CFG_DEFAULT_AUDIO_INVOL           (100)
#define W_CFG_DEFAULT_AUDIO_OUTVOL          (98)
#define W_CFG_DEFAULT_AUDIO_INMUTE          (0)
#define W_CFG_DEFAULT_AUDIO_OUTMUTE         (0)

W_S32 W_CfgParseAudio(const W_S8 *ps8CfgName, W_ST_AudEncCfg *pstAudCfg)
{
    W_S32 s32Ret = W_FAIL;

    dictionary *tmp = NULL;
    const char *value = NULL;

    if (!ps8CfgName || !pstAudCfg) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        return W_FAIL;
    }

    if (!iniparser_find_entry(tmp, (const char *)W_CFG_SECTION_AUDIO)) {
        s32Ret = iniparser_set(tmp, W_CFG_SECTION_AUDIO, NULL);
        if (s32Ret) {
            goto EXIT;
        }
    }

    /* 音频编码类型 */
    value = iniparser_getstring(tmp, W_CFG_SECTION_AUDIO":enctype", W_CFG_DEFAULT_AUDIO_ENCTYPE);
    if (!value) {
        W_LOGE("iniparser_getstring %s is NULL\n", W_CFG_SECTION_AUDIO":enctype");
        goto EXIT;
    }
    if (!strcmp(value, "aaclc")) {
        pstAudCfg->s32EncType = W_PT_AACLC;
    } else if (!strcmp(value, "aac")) {
        pstAudCfg->s32EncType = W_PT_AAC;
    } else if (!strcmp(value, "g711a")) {
        pstAudCfg->s32EncType = W_PT_G711A;
    } else if (!strcmp(value, "g711u")) {
        pstAudCfg->s32EncType = W_PT_G711U;
    } else {
        W_LOGE("invalid audio payload type: %s\n", value);
        goto EXIT;
    }

    /* 音频采样率 */
    pstAudCfg->s32SampleRate = iniparser_getint(tmp, W_CFG_SECTION_AUDIO":samplerate", W_CFG_DEFAULT_AUDIO_SAMPLERATE);

    /* 输入音量 */
    pstAudCfg->s32InputVolume = iniparser_getint(tmp, W_CFG_SECTION_AUDIO":inputvolume", W_CFG_DEFAULT_AUDIO_INVOL);
    
    /* 输出音量 */
    pstAudCfg->s32OutputVolume = iniparser_getint(tmp, W_CFG_SECTION_AUDIO":outputvolume", W_CFG_DEFAULT_AUDIO_OUTVOL);

    /* 输入静音开关 */
    pstAudCfg->bInputMuteOn = iniparser_getint(tmp, W_CFG_SECTION_AUDIO":inputmuteon", W_CFG_DEFAULT_AUDIO_INMUTE) ? W_TRUE : W_FALSE;

    /* 输出静音开关 */
    pstAudCfg->bOutPutMuteOn = iniparser_getint(tmp, W_CFG_SECTION_AUDIO":outputmuteon", W_CFG_DEFAULT_AUDIO_OUTMUTE) ? W_TRUE : W_FALSE;
    
    s32Ret = W_SUCC;

EXIT:
    iniparser_freedict(tmp);

    return s32Ret;
}

W_S32 W_CfgDumpAudio(const W_S8 *ps8CfgName, W_ST_AudEncCfg *pstAudCfg)
{
    W_S32 s32Ret = W_FAIL;
    FILE *ini = NULL;

    dictionary *tmp = NULL;
    char val[64] = {0};
    char tmpfile[256] = {0};

    if (!ps8CfgName || !pstAudCfg) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        return W_FAIL;
    }

    if (!iniparser_find_entry(tmp, (const char *)W_CFG_SECTION_AUDIO)) {
        s32Ret = iniparser_set(tmp, W_CFG_SECTION_AUDIO, NULL);
        if (s32Ret) {
            goto EXIT;
        }
    }

    /* 音频编码类型 */
    if (pstAudCfg->s32EncType == W_PT_AACLC) {
        s32Ret = iniparser_set(tmp, W_CFG_SECTION_AUDIO":enctype", "aaclc");
    } else if (pstAudCfg->s32EncType == W_PT_AAC) {
        s32Ret = iniparser_set(tmp, W_CFG_SECTION_AUDIO":enctype", "aac");
    } else if (pstAudCfg->s32EncType == W_PT_G711A) {
        s32Ret = iniparser_set(tmp, W_CFG_SECTION_AUDIO":enctype", "g711a");
    } else if (pstAudCfg->s32EncType == W_PT_G711U) {
        s32Ret = iniparser_set(tmp, W_CFG_SECTION_AUDIO":enctype", "g711u");
    } else {
        W_LOGE("invalid audio payload type: %d\n", pstAudCfg->s32EncType);
        goto EXIT;
    }
    if (s32Ret) {
        goto EXIT;
    }

    /* 音频采样率 */
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_AUDIO":samplerate", w_itoa((int)pstAudCfg->s32SampleRate, val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    /* 输入音量 */
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_AUDIO":inputvolume", w_itoa((int)pstAudCfg->s32InputVolume, val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    /* 输出音量 */
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_AUDIO":outputvolume", w_itoa((int)pstAudCfg->s32OutputVolume, val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    /* 输入静音开关 */
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_AUDIO":inputmuteon", w_itoa((int)pstAudCfg->bInputMuteOn, val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    /* 输出静音开关 */
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_AUDIO":outputmuteon", w_itoa((int)pstAudCfg->bOutPutMuteOn, val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    snprintf(tmpfile, sizeof(tmpfile), "/tmp/ss_%010u.ini", W_SysGetMsec());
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

    return s32Ret;
}

#define W_CFG_SECTION_ISP                       "isp"
#define W_CFG_DEFAULT_ISP_SELECTME              (0)
#define W_CFG_DEFAULT_ISP_SNS_COUNT             (1)
#define W_CFG_DEFAULT_ISP_SNS_TYPE              (W_SNS_TYPE_IMX327_MIPI_2L)
#define W_CFG_DEFAULT_ISP_WDRMODE               (1)
#define W_CFG_DEFAULT_ISP_FILP                  (0)
#define W_CFG_DEFAULT_ISP_MIRROR                (0)
#define W_CFG_DEFAULT_ISP_VIDEO_FORMAT          (50)
#define W_CFG_DEFAULT_ISP_LDC                   (0)
#define W_CFG_DEFAULT_ISP_WB_MODE               (0)
#define W_CFG_DEFAULT_ISP_WB_RGAIN              (128)
#define W_CFG_DEFAULT_ISP_WB_BGAIN              (128)
#define W_CFG_DEFAULT_ISP_SCENE                 (0)
#define W_CFG_DEFAULT_ISP_EV_COMP               (30)

static W_S32 W_CfgParseImageIntStr(const char *inputStr, W_S32 *pOutputArray, W_S32 outputNum, W_S32 outputMin, W_S32 outputMax)
{
    if(!inputStr || !pOutputArray || outputNum<=0)
    {
        W_LOGE("invalid input.\n");
        return -1;
    }

    W_S32 s32Num=0, s32Value=0;
    char *pcInput=NULL, *pcToken=NULL, *pcEnd=NULL;

    pcInput = strdup(inputStr);
    if(!pcInput) return -1;

    pcToken = strtok(pcInput, ",");
    while(pcToken)
    {
        s32Value = (W_S32)strtol(pcToken, &pcEnd, 10);
        if(*pcEnd != '\0') goto PARSE_ERROR_EXIT;
        if(s32Value<outputMin || s32Value >outputMax) goto PARSE_ERROR_EXIT;

        s32Num++;
        if(s32Num > outputNum) goto PARSE_ERROR_EXIT;
        pOutputArray[s32Num-1] = s32Value;
        pcToken = strtok(NULL, ",");
    }

    if(s32Num!=outputNum) goto PARSE_ERROR_EXIT;

    free(pcInput);
    return 0;

PARSE_ERROR_EXIT:
    free(pcInput);
    return -1;
}
//从配置文件中读取参数
W_S32 W_CfgParseISP(const W_S8 *ps8CfgName, W_ST_ISPCfg *pstISPCfg)
{
    W_S32 s32Ret = W_FAIL;
    dictionary *tmp = NULL;
    W_S32 i = 0;
    const char *value = NULL;
    char key[256] = {0};

    if (!ps8CfgName || !pstISPCfg) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        return W_FAIL;
    }

    /* 选择从配置文件读取sensor, lens类型 */
    pstISPCfg->s32SelectCfg = iniparser_getint(tmp, W_CFG_SECTION_ISP":select_me", W_CFG_DEFAULT_ISP_SELECTME);

    /* sensor 数量 */
    pstISPCfg->s32SnsCnt = iniparser_getint(tmp, W_CFG_SECTION_ISP":sns_count", W_CFG_DEFAULT_ISP_SNS_COUNT);
    if (pstISPCfg->s32SnsCnt > W_MAX_SENSOR_NUM) {
        W_LOGE("sensor count %d not in range (0, %d]\n", pstISPCfg->s32SnsCnt, W_MAX_SENSOR_NUM);
        goto EXIT;
    }
    for (i = 0; i < pstISPCfg->s32SnsCnt; i++) {
        /* sensor 类型 */
        snprintf(key, sizeof(key)-1, W_CFG_SECTION_ISP":sns_type.%d", i);
        pstISPCfg->s32SnsType[i] = iniparser_getint(tmp, key, W_CFG_DEFAULT_ISP_SNS_TYPE);
    }

    /* wdr Mode */
    pstISPCfg->s32WDRMode = iniparser_getint(tmp, W_CFG_SECTION_ISP":wdr", W_CFG_DEFAULT_ISP_WDRMODE);

    /* 视频制式 */
    pstISPCfg->u8VideoFormat = iniparser_getint(tmp, W_CFG_SECTION_ISP":videoformat", W_CFG_DEFAULT_ISP_VIDEO_FORMAT);

    /* 场景模式 */
    pstISPCfg->s32Scene = iniparser_getint(tmp, W_CFG_SECTION_ISP":scene", W_CFG_DEFAULT_ISP_SCENE);

    /* 曝光补偿 */
    pstISPCfg->s32EvComp = iniparser_getint(tmp, W_CFG_SECTION_ISP":evcomp", W_CFG_DEFAULT_ISP_EV_COMP);
    W_LOGE("cfg___pstISPCfg->s32EvComp: %d \n", pstISPCfg->s32EvComp);
    /* 翻转 */
    pstISPCfg->bFlip = iniparser_getint(tmp, W_CFG_SECTION_ISP":flip", W_CFG_DEFAULT_ISP_FILP);
    pstISPCfg->bMirror = iniparser_getint(tmp, W_CFG_SECTION_ISP":mirror", W_CFG_DEFAULT_ISP_MIRROR);
     W_LOGE("pstISPCfg->bMirror : %d \n", pstISPCfg->bMirror );
    /* 畸变矫正 */
    pstISPCfg->bLDC = iniparser_getint(tmp, W_CFG_SECTION_ISP":ldc", W_CFG_DEFAULT_ISP_LDC);

    /* 白平衡 */
    pstISPCfg->s32WBMode = iniparser_getint(tmp, W_CFG_SECTION_ISP":wbmode", W_CFG_DEFAULT_ISP_WB_MODE);
    pstISPCfg->s32WBBgain = iniparser_getint(tmp, W_CFG_SECTION_ISP":wbBgain", W_CFG_DEFAULT_ISP_WB_BGAIN);
    pstISPCfg->s32WBRgain = iniparser_getint(tmp, W_CFG_SECTION_ISP":wbRgain", W_CFG_DEFAULT_ISP_WB_RGAIN);

    value = iniparser_getstring(tmp, W_CFG_SECTION_ISP":brightness_all", NULL);
    if(value)
    {
        if(W_CfgParseImageIntStr(value, pstISPCfg->s32Brightness, 0, 0, 100))
        {
            pstISPCfg->s32Brightness[0] = -1;
        }
    }
    else
    {
        pstISPCfg->s32Brightness[0] = -1;
    }

    value = iniparser_getstring(tmp, W_CFG_SECTION_ISP":contrast_all", NULL);
    if(value)
    {
        if(W_CfgParseImageIntStr(value, pstISPCfg->s32Contrast, 0, 0, 100))
        {
            pstISPCfg->s32Contrast[0] = -1;
        }
    }
    else
    {
        pstISPCfg->s32Contrast[0] = -1;
    }

    value = iniparser_getstring(tmp, W_CFG_SECTION_ISP":saturation_all", NULL);
    if(value)
    {
        if(W_CfgParseImageIntStr(value, pstISPCfg->s32Saturation, 0, 0, 127))
        {
            pstISPCfg->s32Saturation[0] = -1;
        }
    }
    else
    {
        pstISPCfg->s32Saturation[0] = -1;
    }

    value = iniparser_getstring(tmp, W_CFG_SECTION_ISP":sharpness_all", NULL);
    if(value)
    {
        if(W_CfgParseImageIntStr(value, pstISPCfg->s32Sharpness, 0, 0, 1023))
        {
            pstISPCfg->s32Sharpness[0] = -1;
        }
    }
    else
    {
        pstISPCfg->s32Sharpness[0] = -1;
    }

    s32Ret = W_SUCC;

EXIT:
    iniparser_freedict(tmp);

    return s32Ret;
}
//把当前内存里的 ISP 配置保存/写回到配置文件里的
W_S32 W_CfgDumpISP(const W_S8 *ps8CfgName, W_ST_ISPCfg *pstISPCfg)
{
    W_S32 s32Ret = W_FAIL;
    FILE *ini = NULL;

    dictionary *tmp = NULL;
    char val[128] = {0};
    char tmpfile[256] = {0};

    if (!ps8CfgName || !pstISPCfg) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        return W_FAIL;
    }

    if (!iniparser_find_entry(tmp, (const char *)W_CFG_SECTION_ISP)) {
        s32Ret = iniparser_set(tmp, W_CFG_SECTION_ISP, NULL);
        if (s32Ret) {
            goto EXIT;
        }
    }

    s32Ret = iniparser_set(tmp, W_CFG_SECTION_ISP":wdr", w_itoa(pstISPCfg->s32WDRMode, val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    s32Ret = iniparser_set(tmp, W_CFG_SECTION_ISP":videoformat", w_itoa(pstISPCfg->u8VideoFormat, val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    /* 硬件问题, 翻转 */
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_ISP":flip", w_itoa((int)(pstISPCfg->bFlip), val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_ISP":mirror", w_itoa((int)(pstISPCfg->bMirror), val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    /* 畸变矫正 */
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_ISP":ldc", w_itoa((int)(pstISPCfg->bLDC), val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    /* 场景模式 */
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_ISP":scene", w_itoa((int)(pstISPCfg->s32Scene), val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    /* 曝光补偿 */
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_ISP":evcomp", w_itoa((int)(pstISPCfg->s32EvComp), val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    /* 白平衡 */
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_ISP":wbmode", w_itoa((int)(pstISPCfg->s32WBMode), val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_ISP":wbBgain", w_itoa((int)(pstISPCfg->s32WBBgain), val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_ISP":wbRgain", w_itoa((int)(pstISPCfg->s32WBRgain), val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    snprintf(val, sizeof(val)-1, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
        pstISPCfg->s32Brightness[0], pstISPCfg->s32Brightness[1],pstISPCfg->s32Brightness[2],pstISPCfg->s32Brightness[3],
        pstISPCfg->s32Brightness[4],pstISPCfg->s32Brightness[5],pstISPCfg->s32Brightness[6],pstISPCfg->s32Brightness[7],
        pstISPCfg->s32Brightness[8],pstISPCfg->s32Brightness[9],pstISPCfg->s32Brightness[10],pstISPCfg->s32Brightness[11],
        pstISPCfg->s32Brightness[12],pstISPCfg->s32Brightness[13],pstISPCfg->s32Brightness[14],pstISPCfg->s32Brightness[15]);
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_ISP":brightness_all", val);
    if (s32Ret) {
        goto EXIT;
    }

    snprintf(val, sizeof(val)-1, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
        pstISPCfg->s32Contrast[0], pstISPCfg->s32Contrast[1],pstISPCfg->s32Contrast[2],pstISPCfg->s32Contrast[3],
        pstISPCfg->s32Contrast[4],pstISPCfg->s32Contrast[5],pstISPCfg->s32Contrast[6],pstISPCfg->s32Contrast[7],
        pstISPCfg->s32Contrast[8],pstISPCfg->s32Contrast[9],pstISPCfg->s32Contrast[10],pstISPCfg->s32Contrast[11],
        pstISPCfg->s32Contrast[12],pstISPCfg->s32Contrast[13],pstISPCfg->s32Contrast[14],pstISPCfg->s32Contrast[15]);
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_ISP":contrast_all", val);
    if (s32Ret) {
        goto EXIT;
    }

    snprintf(val, sizeof(val)-1, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
        pstISPCfg->s32Saturation[0], pstISPCfg->s32Saturation[1],pstISPCfg->s32Saturation[2],pstISPCfg->s32Saturation[3],
        pstISPCfg->s32Saturation[4],pstISPCfg->s32Saturation[5],pstISPCfg->s32Saturation[6],pstISPCfg->s32Saturation[7],
        pstISPCfg->s32Saturation[8],pstISPCfg->s32Saturation[9],pstISPCfg->s32Saturation[10],pstISPCfg->s32Saturation[11],
        pstISPCfg->s32Saturation[12],pstISPCfg->s32Saturation[13],pstISPCfg->s32Saturation[14],pstISPCfg->s32Saturation[15]);
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_ISP":saturation_all", val);
    if (s32Ret) {
        goto EXIT;
    }

    snprintf(val, sizeof(val)-1, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
        pstISPCfg->s32Sharpness[0], pstISPCfg->s32Sharpness[1],pstISPCfg->s32Sharpness[2],pstISPCfg->s32Sharpness[3],
        pstISPCfg->s32Sharpness[4],pstISPCfg->s32Sharpness[5],pstISPCfg->s32Sharpness[6],pstISPCfg->s32Sharpness[7],
        pstISPCfg->s32Sharpness[8],pstISPCfg->s32Sharpness[9],pstISPCfg->s32Sharpness[10],pstISPCfg->s32Sharpness[11],
        pstISPCfg->s32Sharpness[12],pstISPCfg->s32Sharpness[13],pstISPCfg->s32Sharpness[14],pstISPCfg->s32Sharpness[15]);
    s32Ret = iniparser_set(tmp, W_CFG_SECTION_ISP":sharpness_all", val);
    if (s32Ret) {
        goto EXIT;
    }
    
    snprintf(tmpfile, sizeof(tmpfile), "/tmp/ss_%010u.ini", W_SysGetMsec());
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

    return s32Ret;
}

#define W_CFG_SECTION_OSD                               "osd"
#define W_CFG_DEFAULT_OSD_NUM					        (1)
#define W_CFG_DEFAULT_OSD_ENABLE					    (0)
#define W_CFG_DEFAULT_OSD_FONTSIZE					    (36)
#define W_CFG_DEFAULT_OSD_POSX				            (1400)
#define W_CFG_DEFAULT_OSD_POSY				            (48)
#define W_CFG_DEFAULT_OSD_WIDTH				            (960)
#define W_CFG_DEFAULT_OSD_HEIGHT				        (48)
#define W_CFG_DEFAULT_OSD_CNTTYPE                       "text"
#define W_CFG_DEFAULT_OSD_CONTENT				        ""

#define W_IPCSS_CFG_OSD_POSX_MAX_VAL					(1920)
#define W_IPCSS_CFG_OSD_POSX_MIN_VAL					(0)
#define W_IPCSS_CFG_OSD_POSY_MAX_VAL					(1080)
#define W_IPCSS_CFG_OSD_POSY_MIN_VAL					(0)
#define W_IPCSS_CFG_OSD_FONT_SIZE_MAX_VAL				(48)
#define W_IPCSS_CFG_OSD_FONT_SIZE_MIN_VAL				(12)
#define W_IPCSS_CFG_OSD_TYPE_TIME_VAL					"time"
#define W_IPCSS_CFG_OSD_TYPE_TEXT_VAL					"text"
#define W_IPCSS_CFG_OSD_TYPE_IMAGE_VAL					"image"

W_S32 W_CfgParseOSD(const W_S8 *ps8CfgName, W_ST_OSDCfg *pstOSDCfg)
{
    W_S32 i = 0;
    W_ST_IPCSSOSDRGN *pstOsdRgn = NULL;

    dictionary *tmp = NULL;
    const char *value = NULL;
    char key[256] = {0};

    if (!ps8CfgName || !pstOSDCfg) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        return W_FAIL;
    }

    pstOSDCfg->osdnum = iniparser_getint(tmp, "osd:numOfOSD", W_CFG_DEFAULT_OSD_NUM);
    if (pstOSDCfg->osdnum > W_MAX_OSD_NODE_NUM) {
        pstOSDCfg->osdnum = W_MAX_OSD_NODE_NUM;
    }

    for (i = 0; i < pstOSDCfg->osdnum; i++) {
        pstOsdRgn = &pstOSDCfg->osdRgn[i];
        /* 是否启用 */
        snprintf(key, sizeof(key)-1, "osd_region%d:enable", i);
        pstOsdRgn->enable = iniparser_getint(tmp, key, W_CFG_DEFAULT_OSD_ENABLE);

        /* 字体大小 */
        snprintf(key, sizeof(key)-1, "osd_region%d:fontsize", i);
        pstOsdRgn->fontSize = iniparser_getint(tmp, key, W_CFG_DEFAULT_OSD_FONTSIZE);

        /* 字幕坐标 x */
        snprintf(key, sizeof(key)-1, "osd_region%d:positionx", i);
        pstOsdRgn->positonX = iniparser_getint(tmp, key, W_CFG_DEFAULT_OSD_POSX);

        /* 字幕坐标 y */
        snprintf(key, sizeof(key)-1, "osd_region%d:positiony", i);
        pstOsdRgn->positonY = iniparser_getint(tmp, key, W_CFG_DEFAULT_OSD_POSY);

        /* 字幕宽度 */
        snprintf(key, sizeof(key)-1, "osd_region%d:width", i);
        pstOsdRgn->width = iniparser_getint(tmp, key, W_CFG_DEFAULT_OSD_WIDTH);

        /* 字幕高度 */
        snprintf(key, sizeof(key)-1, "osd_region%d:height", i);
        pstOsdRgn->height = iniparser_getint(tmp, key, W_CFG_DEFAULT_OSD_HEIGHT);

        /* 字幕类型 */
        snprintf(key, sizeof(key)-1, "osd_region%d:contenttype", i);
        value = iniparser_getstring(tmp, key, W_CFG_DEFAULT_OSD_CNTTYPE);
        snprintf((char *)pstOsdRgn->cntType, sizeof(pstOsdRgn->cntType), "%s", value);

        /* 字幕内容 */
        snprintf(key, sizeof(key)-1, "osd_region%d:content", i);
        value = iniparser_getstring(tmp, key, W_CFG_DEFAULT_OSD_CONTENT);
        snprintf((char *)pstOsdRgn->content, sizeof(pstOsdRgn->content), "%s", value);
    }

    iniparser_freedict(tmp);

    return W_SUCC;
}

W_S32 W_CfgDumpOSD(const W_S8 *ps8CfgName, W_ST_OSDCfg *pstOSDCfg)
{
    W_S32 s32Ret = W_FAIL;
    FILE *ini = NULL;

    dictionary *tmp = NULL;
    char val[64] = {0};
    char tmpfile[256] = {0};
    char key[256] = {0};
    W_ST_IPCSSOSDRGN *pstOsdRgn = NULL;
    W_S32 i = 0;

    if (!ps8CfgName || !pstOSDCfg) {
        W_LOGE("input param invalid\n");
        return W_FAIL;
    }

    tmp = iniparser_load(ps8CfgName);
    if (!tmp) {
        W_LOGE("iniparser_load %s failed\n", ps8CfgName);
        return W_FAIL;
    }

    if (!iniparser_find_entry(tmp, (const char *)W_CFG_SECTION_OSD)) {
        s32Ret = iniparser_set(tmp, W_CFG_SECTION_OSD, NULL);
        if (s32Ret) {
            goto EXIT;
        }
    }

    s32Ret = iniparser_set(tmp, W_CFG_SECTION_OSD":numOfOSD", w_itoa(pstOSDCfg->osdnum, val, sizeof(val), 10));
    if (s32Ret) {
        goto EXIT;
    }

    for (i = 0; i < pstOSDCfg->osdnum; i++) {
        pstOsdRgn = &pstOSDCfg->osdRgn[i];

        snprintf(key, sizeof(key)-1, "osd_region%d", i);
        if (!iniparser_find_entry(tmp, (const char *)key)) {
            s32Ret = iniparser_set(tmp, key, NULL);
            if (s32Ret) {
                goto EXIT;
            }
        }

        /* 是否启用 */
        snprintf(key, sizeof(key)-1, "osd_region%d:enable", i);
        s32Ret = iniparser_set(tmp, key, w_itoa((int)pstOsdRgn->enable, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        /* 字体大小 */
        snprintf(key, sizeof(key)-1, "osd_region%d:fontsize", i);
        s32Ret = iniparser_set(tmp, key, w_itoa((int)pstOsdRgn->fontSize, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        /* 字幕坐标 x */
        snprintf(key, sizeof(key)-1, "osd_region%d:positionx", i);
        s32Ret = iniparser_set(tmp, key, w_itoa((int)pstOsdRgn->positonX, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        /* 字幕坐标 y */
        snprintf(key, sizeof(key)-1, "osd_region%d:positiony", i);
        s32Ret = iniparser_set(tmp, key, w_itoa((int)pstOsdRgn->positonY, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        /* 字幕宽度 */
        snprintf(key, sizeof(key)-1, "osd_region%d:width", i);
        s32Ret = iniparser_set(tmp, key, w_itoa((int)pstOsdRgn->width, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        /* 字幕高度 */
        snprintf(key, sizeof(key)-1, "osd_region%d:height", i);
        s32Ret = iniparser_set(tmp, key, w_itoa((int)pstOsdRgn->height, val, sizeof(val), 10));
        if (s32Ret) {
            goto EXIT;
        }

        /* 字幕类型 */
        snprintf(key, sizeof(key)-1, "osd_region%d:contenttype", i);
        s32Ret = iniparser_set(tmp, key, (char *)pstOsdRgn->cntType);
        if (s32Ret) {
            goto EXIT;
        }

        /* 字幕宽度 */
        snprintf(key, sizeof(key)-1, "osd_region%d:content", i);
        s32Ret = iniparser_set(tmp, key, (char *)pstOsdRgn->content);
        if (s32Ret) {
            goto EXIT;
        }
    }

    snprintf(tmpfile, sizeof(tmpfile), "/tmp/ss_%010u.ini", W_SysGetMsec());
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

    return s32Ret;
}
