/* SigmaStar trade secret */
/* Copyright (c) [2019~2020] SigmaStar Technology.
All rights reserved.

Unless otherwise stipulated in writing, any and all information contained
herein regardless in any format shall remain the sole proprietary of
SigmaStar and be kept in strict confidence
(SigmaStar Confidential Information) by the recipient.
Any unauthorized act including without limitation unauthorized disclosure,
copying, use, reproduction, sale, distribution, modification, disassembling,
reverse engineering and compiling of the contents of SigmaStar Confidential
Information is unlawful and strictly prohibited. SigmaStar hereby reserves the
rights to any and all damages, losses, costs and expenses resulting therefrom.
*/

#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <time.h>
#include <fcntl.h>
#include "w_ss_main.h"
/*****************************/
/* WDZ include file */
#include "w_type.h"

#include "w_log.h"
#include "w_conf.h"
#include "w_dev.h"
#include "w_sys.h"

#include "w_ss.h"
#include "w_ss_cfg.h"
#include "w_ss_video.h"
#include "w_ss_audio.h"
#include "w_ss_msg.h"
#include "w_ss_isp.h"
#include "w_ss_media.h"
#include "w_iniparser.h"

/* WDZ globle variable */
W_ST_FRHandler g_stFRHandler;
W_ST_HWCapability g_stHWCap;          /* <硬件能力集 全局句柄 */
/*****************************/
static int g_exit = 0;



static const char * W_VideoEncTypeStr(W_S32 s32EncType)
{
    switch (s32EncType) {
        case W_PT_H264:
            return "H264";
        case W_PT_H265:
            return "H265";
        case W_PT_H265_PLUS:
            return "SmartH265";
        case W_PT_MJPEG:
            return "MJPEG";
        case W_PT_JPEG:
            return "JPEG";
        default:
            return "Unknown";
    }
}

static const char * W_AudioEncTypeStr(W_S32 s32EncType)
{
    switch (s32EncType) {
        case W_PT_AAC:
            return "AAC";
        case W_PT_AACLC:
            return "AACLC";
        case W_PT_G711A:
            return "G711A";
        case W_PT_G711U:
            return "G711U";
        case W_PT_G726:
            return "G726";
        default:
            return "Unknown";
    }
}
//配置信息打印
static W_VOID W_FRCfgDump(const W_ST_FRCfg *pstFRCfg)
{
    const W_ST_VidEncCfg *pstVidCfg = NULL;
    const W_ST_AudEncCfg *pstAudCfg = &pstFRCfg->stAudEncCfg;
    const W_ST_ISPCfg *pstISPCfg = &pstFRCfg->stISPCfg;
    const W_ST_OSDCfg *pstOSDCfg = &pstFRCfg->stOSDCfg;
    const W_ST_IPCSSOSDRGN *pstOsdRgn = NULL;
    W_S32 i = 0;

    for (i = 0; i < pstFRCfg->s32VidCnt; i++) {
        pstVidCfg = &pstFRCfg->stVidEncCfg[i];
        if (pstVidCfg) {
            W_LOGI(">>> Configure Video[%d]: %p\n\
                    EncType: %s\n\
                    Resolution: (%d x %d)\n\
                    FPS: %d\n\
                    GOP: %d\n\
                    Bitrate: %d\n\
                    BitrateControl: %d\n\
                    H264Profile: %d\n\
                    H264MaxQP: %d\n\
                    H264MinQP: %d\n",
                    i, pstVidCfg,
                    W_VideoEncTypeStr(pstVidCfg->s32EncType),
                    pstVidCfg->s32Width, pstVidCfg->s32Height,
                    pstVidCfg->s32FPS,
                    pstVidCfg->s32Gop,
                    pstVidCfg->s32Bitrate,
                    pstVidCfg->s32BitrateControl,
                    pstVidCfg->s32H264Profile,
                    pstVidCfg->s32H264MaxQP,
                    pstVidCfg->s32H264MinQP);
            W_S32 k = 0;
            for (k = 0; k < pstVidCfg->s32ResolutionNum; k++) {
                W_LOGI("Support Resolution[%d]: (%d x %d)\n", k,
                    pstVidCfg->a2s32Resolution[k][0], pstVidCfg->a2s32Resolution[k][1]);
            }
            W_LOGI("\n");
        }
    }

    if (pstAudCfg) {
        W_LOGI(">>> Configure Audio:\n\
                EncType: %s\n\
                SampleRate: %d\n\
                Input  Volume: %d\n\
                Output Volume: %d\n\
                Input  MuteOn: %s\n\
                OutPut MuteOn: %s\n\n",
                W_AudioEncTypeStr(pstAudCfg->s32EncType),
                pstAudCfg->s32SampleRate,
                pstAudCfg->s32InputVolume,
                pstAudCfg->s32OutputVolume,
                pstAudCfg->bInputMuteOn ? "YES" : "NO",
                pstAudCfg->bOutPutMuteOn ? "YES" : "NO");
    }

    if (pstISPCfg) {
        W_LOGI(">>> Configure ISP:\n\
                WDR: %d\n\
                Video Format: %d HZ\n\n",
                pstISPCfg->s32WDRMode, pstISPCfg->u8VideoFormat);
        for (i = 0; i < pstISPCfg->s32SnsCnt; i++) {
            W_LOGI("[%d]: sns = %d, lens = %d\n", i, pstISPCfg->s32SnsType[i], pstISPCfg->s32LensType[i]);
        }
        W_LOGI("\n");
    }

    if (pstOSDCfg) {
        W_LOGI(">>> Configure OSD:\n\
                num: %d\n",
                pstOSDCfg->osdnum);
        for (i = 0; i < pstOSDCfg->osdnum; i++) {
            pstOsdRgn = &pstOSDCfg->osdRgn[i];
            W_LOGI(">>> OSD[%d]:\n\
                    enable: %d\n\
                    fontsize: %d\n\
                    posX: %d\n\
                    posY: %d\n\
                    width: %d\n\
                    height: %d\n\
                    contenttype: %s\n\
                    content: %s\n\n",
                    i,
                    pstOsdRgn->enable,
                    pstOsdRgn->fontSize,
                    pstOsdRgn->positonX,
                    pstOsdRgn->positonY,
                    pstOsdRgn->width,
                    pstOsdRgn->height,
                    pstOsdRgn->cntType,
                    pstOsdRgn->content);
        }
    }
}
//基于硬件信息的配置修正  根据物理设备的“出厂信息”动态修正 ISP（图像信号处理）参数
static W_S32 W_RecfgFromDevinfo(W_ST_FRCfg *pstFRCfg)
{
    W_S32 i = 0;
    W_S32 s32Ret = W_FAIL;
    W_ST_DevManufactureInfo stDevInfo = {0};
    W_S8 *ps8PCS = NULL;
    W_S8 as8Code[8] = {0};

    /* 读取设备信息PCS */
    s32Ret = W_DevReadManufactureInfo(&stDevInfo);
    if (s32Ret != W_SUCC) {
        W_LOGE("fail at: W_ConfReadHWCap, errno=%d\n",s32Ret);
        W_DevSetDefManufactureInfo(&stDevInfo);
    }
    W_LOGI("Model: %s, PCS: %s\n", stDevInfo.cModelNum, stDevInfo.cPCS);

    if (0 == strcmp(stDevInfo.cPCS, "EMPTY_FIELD")) {
        if (0 == pstFRCfg->stISPCfg.s32SelectCfg) {
            pstFRCfg->stISPCfg.s32SnsType[0] = 1;   //IMX327_MIPI_2L
            pstFRCfg->stISPCfg.s32LensType[0] = (W_S32) ((char) *(stDevInfo.cSN + 6) - '0');    //  SN 第六位
        }

        return W_SUCC;
    }

    ps8PCS = (W_S8 *) stDevInfo.cPCS;
    if (0 == pstFRCfg->stISPCfg.s32SelectCfg) {
        for (i = 0; i < 4; i++) {
            if (ps8PCS[i] < '0' || ps8PCS[i] > '9') {
                W_LOGE("Invalid PCS\n");
                return W_FAIL;
            }
        }
        pstFRCfg->stISPCfg.s32SnsCnt = 1;

        strncpy(as8Code, ps8PCS, 2);
        as8Code[2] = '\0';
        pstFRCfg->stISPCfg.s32SnsType[0] = atoi(as8Code);

        strncpy(as8Code, ps8PCS+2, 2);
        as8Code[2] = '\0';
        pstFRCfg->stISPCfg.s32LensType[0] = atoi(as8Code);
    }


    return W_SUCC;
}
//通过调用各种解析器来填充 pstFRCfg 结构体
static W_S32 W_FRInit(W_ST_FRCfg *pstFRCfg)
{
    W_S32 s32Ret = W_FAIL;
    W_ST_VidEncCfg *pstVidCfgs = NULL;
    W_S32 s32CfgCount = 0;
    W_ST_HWCapability *pstHWCap = NULL;
    W_S32 i = 0;
    char acCfg[512] = {0};
    //调用 W_CfgParseVideo 解析视频编码参数（分辨率、码率等），并将其拷贝到全局配置中。
    s32Ret = W_CfgParseVideo(SS_CFG_INI, &pstVidCfgs, &s32CfgCount);
    if(s32Ret != W_SUCC){
        W_LOGE("fail at: W_CfgParseVideo, errno=%d\n",s32Ret);
        goto ERR;
    }
    if(!pstVidCfgs || s32CfgCount <= 0){
        W_LOGE("pstVidCfgs is NULL or s32CfgCount <= 0\n");
        goto ERR;
    }
    pstFRCfg->s32VidCnt = s32CfgCount;
    for (i = 0; i < s32CfgCount; i++) {
        memcpy(&pstFRCfg->stVidEncCfg[i], &pstVidCfgs[i], sizeof(pstFRCfg->stVidEncCfg[i]));
    }
    free(pstVidCfgs);
    pstVidCfgs = NULL;

    /* 告警配置 */
    s32Ret = W_Video_ReadJosnFile(ALARM_MD_CFG_JSON, acCfg, sizeof(acCfg));
    if(s32Ret != W_SUCC){
        W_LOGE("fail at: W_Video_ReadJosnFile, errno=%d\n",s32Ret);
        goto ERR;
    }
    W_LOGI("AlarmCfg: %s\n", acCfg);
    pstFRCfg->stAlarmCfg.bEnable = W_TRUE;
    pstFRCfg->stAlarmCfg.bEnableOSD = W_FALSE;
    s32Ret = W_Video_JsonToMDCfg(acCfg, &pstFRCfg->stAlarmCfg.stMdCfg);
    if(s32Ret != W_SUCC){
        W_LOGE("fail at: W_Video_JsonToMDCfg, errno=%d\n",s32Ret);
        goto ERR;
    }
    /* 告警配置 end */

    /* 日夜转换配置 */
    /*
        业务逻辑加载 (从 JSON 文件读取)
        移动侦测 (Alarm/MD)：读取 ALARM_MD_CFG_JSON，解析并开启报警使能。

        日夜切换 (DayNight)：读取 DAYNIGHT_CFG_JSON。如果读取失败，会有一套硬编码的默认值（如：模式 0，亮度模式 1）。
    */
    s32Ret = W_Video_ReadJosnFile(DAYNIGHT_CFG_JSON, acCfg, sizeof(acCfg));
    if(s32Ret != W_SUCC){
        W_LOGE("fail at: W_Video_ReadJosnFile, errno=%d\n",s32Ret);
        goto ERR;
    }
    W_LOGI("DayNightCfg: %s\n", acCfg);
    s32Ret = W_Video_JsonToDNCfg(acCfg, &pstFRCfg->stDNCfg);
    if(s32Ret != W_SUCC){
        W_LOGW("fail at: W_Video_JsonToDNCfg, use default config\n");
        pstFRCfg->stDNCfg.s32SwitchMode = 0;
        pstFRCfg->stDNCfg.s32LightMode = 1;
        pstFRCfg->stDNCfg.s32Sensitivity = 1;
        pstFRCfg->stDNCfg.as8BeginTime[0] = '\0';
        pstFRCfg->stDNCfg.as8EndTime[0] = '\0';
    }
    /* 日夜转换配置 end */
    //调用 W_CfgParseAudio 加载音频采样率、音量等信息。
    s32Ret = W_CfgParseAudio(SS_CFG_INI, &pstFRCfg->stAudEncCfg);
    if(s32Ret != W_SUCC){
        W_LOGE("fail at: W_CfgParseAudio, errno=%d\n",s32Ret);
        goto ERR;
    }
    //解析图像信号处理和屏幕叠加文字的相关设置
    s32Ret = W_CfgParseISP(SS_CFG_INI, &pstFRCfg->stISPCfg);
    if(s32Ret != W_SUCC){
        W_LOGE("fail at: W_CfgParseISP, errno=%d\n",s32Ret);
        goto ERR;
    }

    s32Ret = W_CfgParseOSD(SS_CFG_INI, &pstFRCfg->stOSDCfg);
    if(s32Ret != W_SUCC){
        W_LOGE("fail at: W_CfgParseOSD, errno=%d\n",s32Ret);
        goto ERR;
    }

    /* isp、face 配置选择来自设备信息 */
    if (0 == pstFRCfg->stISPCfg.s32SelectCfg) {
        s32Ret = W_RecfgFromDevinfo(pstFRCfg);
        if(s32Ret != W_SUCC){
            W_LOGE("fail at: W_RecfgFromDevinfo, errno=%d\n",s32Ret);
            goto ERR;
        }
    }
    //将所有加载好的配置打印到日志中
    W_FRCfgDump(pstFRCfg);
    //调用 W_ConfReadHWCap 获取当前硬件实体具备的能力
    s32Ret = W_ConfReadHWCap(&g_stHWCap);
    if(s32Ret != W_SUCC){
        W_LOGE("fail at: W_ConfReadHWCap, errno=%d\n",s32Ret);
        goto ERR;
    }
    pstHWCap = &g_stHWCap;
    W_LOGI(">>> Capability:\n\
                len type: %s\n\
                have speaker: %s\n\
                have mic: %s\n\
                have wifi: %s\n\
                have ir: %s\n\
                have photosensitive: %s\n\
                have led: %s\n\
                have ircut: %s\n\
                have t01: %s\n\
                have powerkey: %s\n\n",
                pstHWCap->s32LenType ? "AF Len" : "Fixed Len",
                pstHWCap->s32HaveSpeaker ? "Y" : "N",
                pstHWCap->s32HaveMic ? "Y" : "N",
                pstHWCap->s32HaveWiFi ? "Y" : "N",
                pstHWCap->s32HaveIR ? "Y" : "N",
                pstHWCap->s32HavePS ? "Y" : "N",
                pstHWCap->s32HaveLED ? "Y" : "N",
                pstHWCap->s32HaveIRCUT ? "Y" : "N",
                pstHWCap->s32HaveT01 ? "Y" : "N",
                pstHWCap->s32HaveKeyPower ? "Y" : "N");

ERR:
    return s32Ret;
}

static void W_SSSignalHandler(int s32Signal)
{
    switch(s32Signal){
        case SIGTERM:
        case SIGINT:
        case SIGKILL:
            g_exit = 1;
            break;
        default:
            break;
    }
    return;
}

static void W_SSRegSignal()
{
    signal(SIGTERM, W_SSSignalHandler);
    signal(SIGINT, W_SSSignalHandler);
    signal(SIGKILL, W_SSSignalHandler);
    signal(SIGPIPE, SIG_IGN);
}

// 指示新的rtsp uri格式, w_onvif用
static void W_NewRtspUrlFlag()
{
    if (!W_SysIsFileExist("/tmp/rtsp.new")) {
        int fd = creat("/tmp/rtsp.new", 0644);
        if (fd > 0) {
            close(fd);
        } else {
            system("touch /tmp/rtsp.new");
        }
    }
    return;
}

int main(int argc, char **argv)
{
    int ret = 0;
    W_S32 s32Timeout = 15000;
    W_ST_AppProc stAppProc = {0};
    W_ST_AudEncCfg *pStACfg=NULL;
    W_S32 s32IdleCntVideo=0, s32IdleCntIsp=0, s32IdleCntOsd=0, s32IdleCntMedia=0;
#if W_SS_ENABLE_AUDIO
    W_S32 s32IdleCntAudio=0;
#endif

    W_LOG_RegLocalLog("/data/log/w_ipc_stream_server.log", 500 * 1024);
    W_LOG_Level(LOG_INFO);
    //W_CfgParseOneApp 从配置文件中读取当前进程（w_ipc_stream_server）的特定运行参数。
    ret = W_CfgParseOneApp((W_S8 *)W_APPLDR_CFG, (W_S8 *)"w_ipc_stream_server", &stAppProc);
    if (!ret) {
        W_LOG_LogSize(stAppProc.u32LogSize * 1024);
    }

    W_LOGI("start ...\n");
    W_LOGI("Ver: %s %s\n", __TIME__, __DATE__);

    /* 注册信号处理函数 */
    W_SSRegSignal();

    /* 初始化 */
    //调用 W_FRInit，加载视频、音频、ISP 等详细参数。
    ret = W_FRInit(&g_stFRHandler.stFRConf);
    if (ret) {
        W_LOGE("W_FRInit error ret = %d\n", ret);
        goto MAIN_EXIT_CONFIG_INIT_FAIL;
    }

    pStACfg = &g_stFRHandler.stFRConf.stAudEncCfg;

    /* 系统初始化 */
    if(W_TRUE != W_SS_SysInit())
    {
        W_LOGE("W_SS_SysInit fail.\n");
        goto MAIN_EXIT_SYS_INIT_FAIL;
    }

    W_NewRtspUrlFlag();
    /* 开启 VIDEO */
    if(W_TRUE != W_SS_Video_Start(&g_stFRHandler.stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_MAIN], &g_stFRHandler.stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_SUB],
                    &g_stFRHandler.stFRConf.stAlarmCfg, &g_stFRHandler.stFRConf.stISPCfg))
    {
        W_LOGE("W_SS_Video_Start fail.\n");
        goto MAIN_EXIT_START_VIDEO_FAIL;
    }

#if W_SS_ENABLE_AUDIO
    if(W_SUCC != W_SS_Audio_Start(pStACfg->s32EncType, pStACfg->s32SampleRate, pStACfg->s32InputVolume))
    {
        W_LOGE("W_SS_StartAudio fail.\n");
        goto MAIN_EXIT_START_AUDIO_FAIL;
    }
#endif
    if(W_TRUE != W_SS_ISP_Start(&g_stFRHandler.stFRConf.stISPCfg, &g_stFRHandler.stFRConf.stDNCfg))
    {
        W_LOGE("W_SS_ISP_Start fail.\n");
        goto MAIN_EXIT_START_ISP_FAIL;
    }
    W_SS_ISP_SetLdc(W_TRUE);
    if(AX_SUCCESS != W_SS_OSD_Start(&g_stFRHandler.stFRConf.stOSDCfg))
    {
        W_LOGE("W_SS_OSD_Start fail.\n");
        goto MAIN_EXIT_START_OSD_FAIL;
    }
    if(W_TRUE != W_SS_Media_Start(&g_stFRHandler.stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_MAIN], &g_stFRHandler.stFRConf.stVidEncCfg[W_VIDEO_CHN_ID_SUB], pStACfg))
    {
        W_LOGE();
        goto MAIN_EXIT_START_MEDIA_SRV_FAIL;
    }
    //抓拍测试 ->输出图片
    // W_SS_Video_Snapshot((W_S8*)"/tmp/test.jpg");
    // usleep(1000 * 1000);
    // W_SS_Video_Snapshot((W_S8*)"/tmp/test1.jpg");
    W_SS_Video_SetOrien(W_FALSE, W_FALSE);
    /* 启动进程间通讯服务 */
    ret = W_IPCSSMsgServerSetup(&g_stFRHandler);
    if(W_SUCC != ret)
    {
        W_LOGE("W_IPCSSMsgServerSetup error: ret=%d !!!\n", ret);
        goto MAIN_EXIT_START_MSG_SRV_FAIL;
    }
    W_LOGI("######## %s %d #######\n", __func__, __LINE__);


    while (!g_exit) {
        usleep(1 * 1000 * 1000);

        W_SS_Video_IsAlive()==W_TRUE ? s32IdleCntVideo=0 : s32IdleCntVideo++;
#if W_SS_ENABLE_AUDIO
        W_SS_Audio_IsAlive()==W_TRUE ? s32IdleCntAudio=0 : s32IdleCntAudio++;
#endif
        W_SS_ISP_IsAlive()==W_TRUE ? s32IdleCntIsp=0 : s32IdleCntIsp++;
        W_SS_OSD_IsAlive()==W_TRUE ? s32IdleCntOsd=0 : s32IdleCntOsd++;
        W_SS_Media_IsAlive()==W_TRUE ? s32IdleCntMedia=0 : s32IdleCntMedia++;

        if( s32IdleCntVideo>=30 ||
#if W_SS_ENABLE_AUDIO
            s32IdleCntAudio>=30 ||
#endif
            s32IdleCntIsp>=30 ||
             s32IdleCntOsd>=30 ||
            s32IdleCntMedia>=30 )

        {
            W_LOGI("thread task not work, exit:v:%d, a:%d, isp:%d,osd:%d, media:%d.\n",s32IdleCntVideo, s32IdleCntAudio,s32IdleCntIsp,s32IdleCntOsd, s32IdleCntMedia);
            break;
        }
    }

MAIN_EXIT_START_MSG_SRV_FAIL:
    W_SS_Media_Stop();

MAIN_EXIT_START_MEDIA_SRV_FAIL:
    W_SS_OSD_Stop();

MAIN_EXIT_START_OSD_FAIL:
    W_SS_ISP_Stop();

MAIN_EXIT_START_ISP_FAIL:
#if W_SS_ENABLE_AUDIO
    W_SS_Audio_Stop();

MAIN_EXIT_START_AUDIO_FAIL:
#endif
    W_SS_Video_Stop();

MAIN_EXIT_START_VIDEO_FAIL:
    W_SS_SysExit();

MAIN_EXIT_SYS_INIT_FAIL:

MAIN_EXIT_CONFIG_INIT_FAIL:
    W_LOG_CloseLog();

    return 0;
}

