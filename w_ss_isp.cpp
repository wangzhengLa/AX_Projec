#include <string.h>
#include "w_ss_cfg.h"
#include "w_ss_isp.h"
#include "w_log.h"
#include "w_dev.h"

#include "ax_base_type.h"
#include "ax_isp_3a_api.h"
#include "ax_isp_api.h"
#include "ax_vin_api.h"
#include "ax_ivps_api.h"
#include "ax_sensor_struct.h"
#include "ax_vin_api.h" 

#include "ax_sys_api.h"
#include "ax_venc_api.h"       // 如果需要直接调用底层 VENC
#include "ax_isp_api.h"        // 如果需要直接调用底层 ISP
#include "ax_ivps_api.h"
#include "ax_ives_api.h"
#include "ax_nt_ctrl_api.h"

// #include "mi_isp_cus3a_api.h"
// #include "mi_common_datatype.h"
// #include "mi_isp_iq_datatype.h"
// #include "mi_isp_ae_datatype.h"
// #include "mi_isp_datatype.h"
// #include "mi_isp_iq.h"
// #include "mi_isp_ae.h"
// #include "mi_isp_awb.h"
// #include "mi_sensor.h"
// #include "mi_sensor_datatype.h"
// #include "st_common_isp.h"
// #include "mi_iqserver.h"

#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>

#if W_SS_ISP_ENABLE_IQ_SERVER

#endif

#define W_SENSOR_GAIN_THRESHOLD_D2N_HI      (130000)
#define W_SENSOR_GAIN_THRESHOLD_D2N_MI      (93750)
#define W_SENSOR_GAIN_THRESHOLD_D2N_LO      (10018)
#define W_SENSOR_GAIN_THRESHOLD_N2D_HI      (14738)
#define W_SENSOR_GAIN_THRESHOLD_N2D_MI      (10648)
#define W_SENSOR_GAIN_THRESHOLD_N2D_LO      (2897)

#define W_LIGHT_VALUE_THRESHOLD_D2N_HI_AX   (0)
#define W_LIGHT_VALUE_THRESHOLD_D2N_MI_AX   (0)
#define W_LIGHT_VALUE_THRESHOLD_D2N_LO_AX   (21 << 10)
#define W_LIGHT_VALUE_THRESHOLD_N2D_HI_AX   (16 << 10)
#define W_LIGHT_VALUE_THRESHOLD_N2D_MI_AX   (20 << 10)
#define W_LIGHT_VALUE_THRESHOLD_N2D_LO_AX   (42 << 10)

#define W_AWB_SCORE_THRESHOLD_N2D_HI_AX     (-0.10)
#define W_AWB_SCORE_THRESHOLD_N2D_MI_AX     (-0.10)
#define W_AWB_SCORE_THRESHOLD_N2D_LO_AX     (-0.10)

#define DST_IQ_BIN                          "/opt/sc4336p.bin"
#define DST_IQ_BIN_WDR                      "/config/iqfile/sc4336p_wdr.bin"
#define DST_IQ_BIN_VIVID                    "/config/iqfile/sc4336p_vivid.bin"
#define DST_IQ_BIN_CUSTOME                  "/data/iqfile/sc4336p.bin"

typedef struct W_SS_IspTaskInfo_s
{
    W_S32               ispBeatCntPre;
    W_S32               ispBeatCntNow;
    W_ST_ISPCfg         stIspConfig;
    W_ST_DayNightCfg    stDayNightConfig;
    pthread_t           pThread;
    W_BOOL              bThreadExit;
    pthread_mutex_t     taskMutex;
}W_SS_ISP_TASK_INFO_ST;

W_SS_ISP_TASK_INFO_ST       g_ispHandler;
W_S8                        g_defaultImageIQ[64];
AX_U16                      g_ptrDefaultSharpness[16];
AX_U32                      g_ptrDefaultBrightness[16];
AX_U32                      g_ptrDefaultContrast[16];
AX_U8                       g_ptrDefaultSaturation[16];
AX_U16                      g_ptrRuntimeSharpness[16];
AX_U32                      g_ptrRuntimeBrightness[16];
AX_U32                      g_ptrRuntimeContrast[16];
AX_U8                       g_ptrRuntimeSaturation[16];
W_S32                       g_defaultWBRgain=-1;
W_S32                       g_defaultWBBgain=-1;

#define W_ISP_GAIN_STEP_NUM                     (16)
#define W_ISP_AX_AWB_RATIO_SHIFT                (20)


static W_S32 _W_ClampS32(W_S32 s32Val, W_S32 s32Min, W_S32 s32Max)
{
    if (s32Val < s32Min) {
        return s32Min;
    }
    if (s32Val > s32Max) {
        return s32Max;
    }
    return s32Val;
}

static AX_U16 _W_ClampU16FromFloat(float fVal, AX_U16 u16Max)
{
    if (fVal < 0.0f) {
        return 0;
    }

    if (fVal > (float)u16Max) {
        return u16Max;
    }

    return (AX_U16)fVal;
}

static AX_U32 _W_ClampU32FromFloat(float fVal, AX_U32 u32Max)
{
    if (fVal < 0.0f) {
        return 0;
    }

    if (fVal > (float)u32Max) {
        return u32Max;
    }

    return (AX_U32)fVal;
}

static AX_U8 _W_ClampU8FromFloat(float fVal, AX_U8 u8Max)
{
    if (fVal < 0.0f) {
        return 0;
    }

    if (fVal > (float)u8Max) {
        return u8Max;
    }

    return (AX_U8)fVal;
}

static AX_U16 _W_AxBrightnessFromUi(W_S32 s32Brightness)
{
    s32Brightness = _W_ClampS32(s32Brightness, 0, 100);
    return (AX_U16)((s32Brightness * 256 + 25) / 50);
}

static W_U32 _W_UiBrightnessFromAx(AX_U16 u16Brightness)
{
    W_U32 u32Brightness = (u16Brightness * 50 + 128) / 256;
    return u32Brightness > 100 ? 100 : u32Brightness;
}

static AX_S16 _W_AxContrastFromUi(W_S32 s32Contrast)
{
    s32Contrast = _W_ClampS32(s32Contrast, 0, 100);
    return (AX_S16)((s32Contrast * 256 + 25) / 50);
}

static W_U32 _W_UiContrastFromAx(AX_S16 s16Contrast)
{
    W_S32 s32Contrast = ((W_S32)s16Contrast * 50 + 128) / 256;
    if (s32Contrast < 0) {
        s32Contrast = 0;
    }
    W_U32 u32Contrast = (W_U32)s32Contrast;
    return u32Contrast > 100 ? 100 : u32Contrast;
}

static AX_U16 _W_AxSaturationFromLegacy(W_S32 s32Saturation)
{
    s32Saturation = _W_ClampS32(s32Saturation, 0, 127);
    return (AX_U16)(s32Saturation * 128);
}

static W_U32 _W_UiSaturationFromAx(AX_U16 u16Saturation)
{
    W_U32 u32Legacy = u16Saturation / 128;
    W_U32 u32Ui = (u32Legacy * 100) / 127;
    return u32Ui > 100 ? 100 : u32Ui;
}

static W_S32 _W_LegacySaturationFromAx(AX_U16 u16Saturation)
{
    W_S32 s32Legacy = u16Saturation / 128;
    return _W_ClampS32(s32Legacy, 0, 127);
}

static AX_U16 _W_AxSharpnessFromLegacy(W_S32 s32Sharpness)
{
    s32Sharpness = _W_ClampS32(s32Sharpness, 0, 1023);
    return (AX_U16)s32Sharpness;
}

static W_S32 _W_LegacySharpnessFromAx(AX_U8 u8Sharpness)
{
    return _W_ClampS32((W_S32)u8Sharpness * 4, 0, 1023);
}

static AX_U16 _W_AxWbFromUi(W_S32 s32Gain)
{
    s32Gain = _W_ClampS32(s32Gain, 0, 255);
    return (AX_U16)(s32Gain * 4);
}

static W_S32 _W_UiWbFromAx(AX_U16 u16Gain)
{
    return (W_S32)((u16Gain + 2) / 4);
}

static W_BOOL _W_AxAwbNightToDayScore(double *pdScore)
{
    AX_ISP_IQ_AWB_STATUS_T stAwbStatus;
    AX_S32 s32Ret = AX_ISP_IQ_GetAwbStatus(0, &stAwbStatus);

    if (pdScore) {
        *pdScore = 0.0;
    }

    if (s32Ret != AX_SUCCESS) {
        W_LOGE("AX_ISP_IQ_GetAwbStatus fail:0x%x\n", s32Ret);
        return W_FALSE;
    }

    if (pdScore) {
        double dRRatio = (double)stAwbStatus.tAlgoStatus.tFusionPoint.nRg / (double)(1 << W_ISP_AX_AWB_RATIO_SHIFT);
        double dBRatio = (double)stAwbStatus.tAlgoStatus.tFusionPoint.nBg / (double)(1 << W_ISP_AX_AWB_RATIO_SHIFT);
        *pdScore = (dRRatio - 1.0) + (dBRatio - 1.0);
    }

    return W_TRUE;
}


static W_S32 _W_TimeHMSToSec(const char *strHMS)
{
    int hour = 0, min = 0, sec = 0;

    if (3 == sscanf(strHMS, "%d:%d:%d", &hour, &min, &sec)) {
        return hour * 3600 + min * 60 + sec;
    }
    return -1;
}

static W_S32 _W_TimeNowHMSSec()
{
    time_t t_now;
    time(&t_now);
    struct tm *ptm_now = localtime(&t_now);

    return ptm_now->tm_hour * 3600 + ptm_now->tm_min * 60 + ptm_now->tm_sec;
}

static W_BOOL W_ISP_IsNightTime(const W_ST_DayNightCfg *pstDNCfg)
{
    /*
     as8BeginTime: "HH:MM:SS"
     as8EndTime: "HH:MM:SS"
     时间跨度可能跨天"22:00:00"~"08:00:00"，也可能不跨天"00:00:00"~"08:00:00"
     判断当前时间是否在时间段内
    */
    W_S32 s32NowSec = _W_TimeNowHMSSec();
    W_S32 s32BeginSec = _W_TimeHMSToSec(pstDNCfg->as8BeginTime);
    W_S32 s32EndSec = _W_TimeHMSToSec(pstDNCfg->as8EndTime);
    if (s32BeginSec < 0 || s32EndSec < 0) {
        W_LOGE("invalid time format\n");
        return W_FALSE;
    }

    if (s32BeginSec < s32EndSec) {
        if (s32NowSec >= s32BeginSec && s32NowSec < s32EndSec) {
            return W_TRUE;
        }
    } else {
        if (s32NowSec >= s32BeginSec || s32NowSec < s32EndSec) {
            return W_TRUE;
        }
    }

    return W_FALSE;
}

// 控制摄像头的红外截止滤光片（IR-Cut）的切换
static W_BOOL W_SS_ISP_IRCutOnOff(W_BOOL bOn)
{
    int retV1=-1, retV2=-1, retV3=-1;

    if (0 != access("/sys/class/gpio/gpio26", F_OK)) {
        system("echo 26 > /sys/class/gpio/export");
    }
    if (0 != access("/sys/class/gpio/gpio27", F_OK)) {
        system("echo 27 > /sys/class/gpio/export");
    }

    if(bOn)
    {
        retV1 = system("echo high > /sys/class/gpio/gpio26/direction");
        retV2 = system("echo low > /sys/class/gpio/gpio27/direction");
        usleep(200*1000);
        retV3 = system("echo low > /sys/class/gpio/gpio26/direction");
    }
    else
    {
        retV1 = system("echo low > /sys/class/gpio/gpio26/direction");
        retV2 = system("echo high > /sys/class/gpio/gpio27/direction");
        usleep(200*1000);
        retV3 = system("echo low > /sys/class/gpio/gpio27/direction");
    }

    W_LOGI("retV1:%d, retV2:%d, retV3:%d\n", retV1, retV2, retV3);
    return W_TRUE;
}
//控制红外补光灯（IR-LED）的开关
static W_BOOL W_SS_ISP_RLEDOnOff(W_BOOL bOn)
{
    int retV1=-1, rLedGpioNo=25, s32Ret=W_SUCC;

    W_S8 acGpioDir[64]={0}, acSysCmd[64]={0};

    snprintf(acGpioDir, sizeof(acGpioDir)-1, "/sys/class/gpio/gpio%d", rLedGpioNo);

    if (0 != access(acGpioDir, F_OK)) {
        snprintf(acSysCmd, sizeof(acSysCmd)-1, "echo %d > /sys/class/gpio/export", rLedGpioNo);
        system(acSysCmd);
    }

    if(bOn)
    {
        snprintf(acSysCmd, sizeof(acSysCmd), "echo high > /sys/class/gpio/gpio%d/direction", rLedGpioNo);
    }
    else
    {
        snprintf(acSysCmd, sizeof(acSysCmd), "echo low > /sys/class/gpio/gpio%d/direction", rLedGpioNo);
    }
    // 执行系统命令
    if (system(acSysCmd) == 0)
    {
        return W_TRUE;
    }

    W_LOGE("Failed to control RLED GPIO %d\n", rLedGpioNo);
    return W_FALSE;
}
static AX_S32 W_SS_ISP_GetGainIndex()
{
    AX_U32 u32GainTable[16]={1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768};
    AX_S32 s32Ret = AX_FAILURE, s32GainIndex=0;
    AX_ISP_IQ_AE_STATUS_T stExpInfo;
    s32Ret = AX_ISP_IQ_GetAeStatus(0, &stExpInfo);
    if(AX_SUCCESS != s32Ret)
    {
        W_LOGE("MI_ISP_AE_QueryExposureInfo fail:0x%x\n", s32Ret);
        return W_FALSE;
    }
    AX_U32 u32ToalGain= stExpInfo.tExpStatus.nSnsTotalAGain;
    s32GainIndex=u32ToalGain/1024;
    if(s32GainIndex<1)
        s32GainIndex = 0;
    else if(s32GainIndex >= 32768)
        s32GainIndex = 15;
    else
    {
        for(int i=0; i< 16-1; i++)
        {
            if(u32GainTable[i]<=s32GainIndex && u32GainTable[i+1]>s32GainIndex)
            {
                s32GainIndex = i;
                break;
            }
        }
    }

    return s32GainIndex;
}

static W_BOOL W_ISP_RefreshImageCurveByGain(W_ST_ISPCfg *pStIspCfg)
{
    if (!pStIspCfg) {
        return W_FALSE;
    }

    if (W_SS_ISP_SetSharpness(pStIspCfg->s32Sharpness, pStIspCfg->s32Sharpness[0] == -1 ? 0 : W_ISP_GAIN_STEP_NUM) != W_TRUE) {
        return W_FALSE;
    }
    if (W_SS_ISP_SetBrightness(pStIspCfg->s32Brightness, pStIspCfg->s32Brightness[0] == -1 ? 0 : W_ISP_GAIN_STEP_NUM) != W_TRUE) {
        return W_FALSE;
    }
    if (W_SS_ISP_SetContrast(pStIspCfg->s32Contrast, pStIspCfg->s32Contrast[0] == -1 ? 0 : W_ISP_GAIN_STEP_NUM) != W_TRUE) {
        return W_FALSE;
    }
    if (W_SS_ISP_SetSaturation(pStIspCfg->s32Saturation, pStIspCfg->s32Saturation[0] == -1 ? 0 : W_ISP_GAIN_STEP_NUM) != W_TRUE) {
        return W_FALSE;
    }

    return W_TRUE;
}

//手动日夜模式切换控制
static W_BOOL W_ISP_SetDayNightMode(W_U8 u8DayNightMode)
{
    W_BOOL bRet = W_FALSE, bRet1=W_FALSE, bRet2=W_FALSE;
    AX_S32 s32Ret = AX_FAILURE;
    AX_ISP_DAYNIGHT_MODE_E eDayNightMode;
    if(0 == u8DayNightMode){
        eDayNightMode=AX_DAYNIGHT_MODE_DAY;
        s32Ret=AX_ISP_SetDayNightMode(0,eDayNightMode);
        /* Day Mode */
        bRet1=W_SS_ISP_IRCutOnOff(W_FALSE);
        bRet2=W_SS_ISP_RLEDOnOff(W_FALSE);
    }
    else if(1 == u8DayNightMode){
        eDayNightMode=AX_DAYNIGHT_MODE_NIGHT;
        /* Night Mode */
        s32Ret=AX_ISP_SetDayNightMode(0,eDayNightMode);
        bRet1=W_SS_ISP_IRCutOnOff(W_TRUE);
        bRet2=W_SS_ISP_RLEDOnOff(W_TRUE);
    }

    W_LOGI("color2GrayRet:%s, irCutRet:%s, RLedRet:%s\n", s32Ret==AX_SUCCESS?"SUCC":"FAIL", bRet1==W_TRUE?"SUCC":"FAIL", bRet2==W_TRUE?"SUCC:":"FAIL");
    bRet = ((bRet1==W_TRUE)&&(bRet2==W_TRUE) && (s32Ret==AX_SUCCESS)) ? W_TRUE : W_FALSE;
    return bRet;
}


//日夜模式切换控制线程
static W_VOID* W_ISP_SoftDayNightSwitchTaskRoutine(W_VOID *pvArg)
{
    W_SS_ISP_TASK_INFO_ST *pStIspHandler = (W_SS_ISP_TASK_INFO_ST *) pvArg;
    AX_S32 s32LastGainIdx = -1;
    W_BOOL bFirstMode = W_TRUE;
    /* 0: Day, 1: Night */
    W_U8 u8LastMode = 0;
    W_U8 u8CurrMode = 0;
    int count_above_threshold = 0;
    int count_below_threshold = 0;
    W_ST_DayNightCfg    stDNCfg;
    AX_ISP_IQ_AE_STATUS_T stAeInfo;
    W_U32 u32SensorGainD2NThd=0, u32SensorGainN2DThd=0, u32SensorGainCur=0;
    W_U32 u32LightValueD2NThd=0, u32LightValueN2DThd=0, u32LightValueCur=0;
    double dAWBN2DThd = 0.0, dAwbScore = 0.0;


   // W_ISP_SetDayNightMode(1);
    u8LastMode = 0;
    char acThreadName[64]={0};
    snprintf(acThreadName, sizeof(acThreadName)-1, "DayNightSwitch");
    pthread_setname_np(pthread_self(), acThreadName);

    while (pStIspHandler->bThreadExit == W_FALSE)
    {
        pStIspHandler->ispBeatCntNow++;
        usleep(2 * 1000 * 1000);

        pthread_mutex_lock(&pStIspHandler->taskMutex);
        stDNCfg = pStIspHandler->stDayNightConfig;
        pthread_mutex_unlock(&pStIspHandler->taskMutex);

        u8CurrMode = u8LastMode;

        if (stDNCfg.s32SwitchMode == 1)//白天模式
        {
            u8CurrMode = 0;
        }
        else if (stDNCfg.s32SwitchMode == 2) //黑夜模式
        {
            u8CurrMode = 1;
        }
        else if (stDNCfg.s32SwitchMode == 3) // 定时黑夜模式
        {
            if (W_ISP_IsNightTime(&stDNCfg))
            {
                u8CurrMode = 1;
            }
            else
            {
                u8CurrMode = 0;
            }
        }
        else    //自动
        {
            if(stDNCfg.s32Sensitivity==0)
            {
                u32SensorGainD2NThd = W_SENSOR_GAIN_THRESHOLD_D2N_LO;
                u32SensorGainN2DThd = W_SENSOR_GAIN_THRESHOLD_N2D_LO;

                u32LightValueD2NThd = W_LIGHT_VALUE_THRESHOLD_D2N_LO_AX;
                u32LightValueN2DThd = W_LIGHT_VALUE_THRESHOLD_N2D_LO_AX;
                dAWBN2DThd = W_AWB_SCORE_THRESHOLD_N2D_LO_AX;

            }
            else if(stDNCfg.s32Sensitivity==1)
            {
                u32SensorGainD2NThd = W_SENSOR_GAIN_THRESHOLD_D2N_MI;
                u32SensorGainN2DThd = W_SENSOR_GAIN_THRESHOLD_N2D_MI;

                u32LightValueD2NThd = W_LIGHT_VALUE_THRESHOLD_D2N_MI_AX;
                u32LightValueN2DThd = W_LIGHT_VALUE_THRESHOLD_N2D_MI_AX;
                dAWBN2DThd = W_AWB_SCORE_THRESHOLD_N2D_MI_AX;

            }
            else
            {
                u32SensorGainD2NThd = W_SENSOR_GAIN_THRESHOLD_D2N_HI;
                u32SensorGainN2DThd = W_SENSOR_GAIN_THRESHOLD_N2D_HI;

                u32LightValueD2NThd = W_LIGHT_VALUE_THRESHOLD_D2N_HI_AX;
                u32LightValueN2DThd = W_LIGHT_VALUE_THRESHOLD_N2D_HI_AX;
                dAWBN2DThd = W_AWB_SCORE_THRESHOLD_N2D_HI_AX;

            }
            if(AX_SUCCESS == AX_ISP_IQ_GetAeStatus(0, &stAeInfo))
            {
                u32SensorGainCur = stAeInfo.tExpStatus.nSnsTotalAGain;
                u32LightValueCur = stAeInfo.tAlgStatus.nLux;
                if (u8CurrMode == 0) /* 日转夜评估 */
                {
                    if ((u32SensorGainCur >= u32SensorGainD2NThd) && (u32LightValueCur <= u32LightValueD2NThd)) {
                        count_above_threshold++;
                        count_below_threshold = 0;
                    } else {
                        count_above_threshold = 0;
                    }
                }
                else if( u8CurrMode == 1) /* 夜转日评估 */
                {
                     if ((u32SensorGainCur <= u32SensorGainN2DThd) &&
                         (u32LightValueCur >= u32LightValueN2DThd) &&
                         (_W_AxAwbNightToDayScore(&dAwbScore) == W_TRUE) &&
                         (dAwbScore <= dAWBN2DThd)) {
                        count_below_threshold++;
                        count_above_threshold = 0;
                    } else {
                        count_below_threshold = 0;
                    }
                }
                 /* 判定最终模式 (连续 3 次检测生效) */
                if (count_above_threshold >= 3) u8CurrMode = 1;
                if (count_below_threshold >= 3) u8CurrMode = 0;
            }
            else
            {
                W_LOGE("AX_ISP_IQ_GetAeStatus fail.\n");
            }
        }

        if (bFirstMode)
        {
            W_ISP_SetDayNightMode(u8CurrMode);
            u8LastMode = u8CurrMode;
            bFirstMode = W_FALSE;
        }
        else if(u8CurrMode != u8LastMode)
        {
             W_LOGI("Switch to %s: GainCur %u (Thd %u), LuxCur %u (Thd %u), AwbScore %.4f (Thd %.4f)\n",
                    u8CurrMode ? "Night" : "Day", 
                    u32SensorGainCur, u8CurrMode ? u32SensorGainD2NThd : u32SensorGainN2DThd,
                    u32LightValueCur, u8CurrMode ? u32LightValueD2NThd : u32LightValueN2DThd,
                    dAwbScore, dAWBN2DThd);

            if(W_TRUE == W_ISP_SetDayNightMode(u8CurrMode))
            {
                u8LastMode = u8CurrMode;
            }
            count_above_threshold = 0;
            count_below_threshold = 0;
        }

        AX_S32 s32CurGainIdx = W_SS_ISP_GetGainIndex();
        if (s32CurGainIdx >= 0 && s32CurGainIdx != s32LastGainIdx)
        {
            W_LOGI("Gain Index Changed: %d -> %d. Updating IQ parameters.\n", s32LastGainIdx, s32CurGainIdx);

            pthread_mutex_lock(&pStIspHandler->taskMutex);
            W_ISP_RefreshImageCurveByGain(&pStIspHandler->stIspConfig);
            pthread_mutex_unlock(&pStIspHandler->taskMutex);

            s32LastGainIdx = s32CurGainIdx;
        }
    }

    W_LOGI("exit.\n");
    pthread_exit(NULL);
}
//获取当前图像亮度的“增益等级”（Gain Index）

//动态调整摄像头的锐度 根据当前环境的增益档位（Gain Index），按比例缩放整条锐度曲线。

W_BOOL W_SS_ISP_SetSharpness(W_S32 *pS32Sharpness, W_S32 num)
{
    AX_ISP_IQ_SHARPEN_PARAM_T stSharpness;
    AX_S32 s32Ret = AX_FAILURE;
    AX_S32 s32GainIndex = 0;
    float fRatio = 0.0f, fSharpness = 0.0f, fSharpnessDef = 0.0f;

    if (!pS32Sharpness) {
        W_LOGE("null input pointer.\n");
        return W_FALSE;
    }

    s32Ret = AX_ISP_IQ_GetSharpenParam(0, &stSharpness);
    if (AX_SUCCESS != s32Ret)
    {
        W_LOGE("MI_ISP_IQ_GetSharpness fail:0x%x\n", s32Ret);
        return W_FALSE;
    }

    if (num == 0)
    {
        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++)
        {
            g_ptrRuntimeSharpness[i] = g_ptrDefaultSharpness[i];
        }
    }
    else if (num == 1)
    {
        s32GainIndex = W_SS_ISP_GetGainIndex();
        if (s32GainIndex < 0 || s32GainIndex >= W_ISP_GAIN_STEP_NUM) {
            W_LOGE("invalid gain index: %d\n", s32GainIndex);
            return W_FALSE;
        }

        fSharpness = (float)pS32Sharpness[0] * 1023.0f / 100.0f;
        if (fSharpness <= 0.0f) {
            fSharpness = 1.0f;
        }

        fSharpnessDef = (float)g_ptrDefaultSharpness[s32GainIndex];
        fRatio = fSharpnessDef / fSharpness;

        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++)
        {
            fSharpnessDef = (float)g_ptrDefaultSharpness[i];
            g_ptrRuntimeSharpness[i] = _W_ClampU16FromFloat(fSharpnessDef / fRatio, 1023);
        }
    }
    else if (num == W_ISP_GAIN_STEP_NUM)
    {
        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++)
        {
            g_ptrRuntimeSharpness[i] = (AX_U16)_W_ClampS32(pS32Sharpness[i], 0, 1023);
        }
    }
    else
    {
        W_LOGE("invalid input num.\n");
        return W_FALSE;
    }

    s32GainIndex = W_SS_ISP_GetGainIndex();
    if (s32GainIndex < 0 || s32GainIndex >= W_ISP_GAIN_STEP_NUM) {
        W_LOGE("invalid gain index: %d\n", s32GainIndex);
        return W_FALSE;
    }

    stSharpness.tManualParam.nShpExtraGain = (AX_U8)(g_ptrRuntimeSharpness[s32GainIndex] / 4);
    s32Ret = AX_ISP_IQ_SetSharpenParam(0, &stSharpness);
    if (s32Ret == AX_SUCCESS)
    {
        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++)
        {
            pS32Sharpness[i] = g_ptrRuntimeSharpness[i];
        }
        return W_TRUE;
    }

    return W_FALSE;
}

W_BOOL W_SS_ISP_GetSharpness(W_U32 *pU32Sharpness)
{
    AX_S32 s32GainIndex = W_SS_ISP_GetGainIndex();

    if (!pU32Sharpness) {
        W_LOGE("null output pointer.\n");
        return W_FALSE;
    }

    if (s32GainIndex < 0 || s32GainIndex >= W_ISP_GAIN_STEP_NUM) {
        W_LOGE("invalid gain index: %d\n", s32GainIndex);
        return W_FALSE;
    }

    *pU32Sharpness = (g_ptrRuntimeSharpness[s32GainIndex] * 100) / 1023;
    if (*pU32Sharpness > 100) {
        *pU32Sharpness = 100;
    }

    return W_TRUE;
}

W_BOOL W_SS_ISP_SetBrightness(W_S32 *pS32Brightness, W_S32 num)
{
    AX_ISP_IQ_YCPROC_PARAM_T stYcProc;
    AX_S32 s32Ret = AX_FAILURE;
    AX_S32 s32GainIndex = 0;
    float fRatio = 0.0f, fBrightness = 0.0f, fBrightnessDef = 0.0f;

    if (!pS32Brightness) {
        W_LOGE("null input pointer.\n");
        return W_FALSE;
    }

    s32Ret = AX_ISP_IQ_GetYcprocParam(0, &stYcProc);
    if (AX_SUCCESS != s32Ret)
    {
        W_LOGE("MI_ISP_IQ_GetBrightness fail:0x%x\n", s32Ret);
        return W_FALSE;
    }

    if (num == 0)
    {
        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++)
        {
            g_ptrRuntimeBrightness[i] = g_ptrDefaultBrightness[i];
        }
    }
    else if (num == 1)
    {
        s32GainIndex = W_SS_ISP_GetGainIndex();
        if (s32GainIndex < 0 || s32GainIndex >= W_ISP_GAIN_STEP_NUM) {
            W_LOGE("invalid gain index: %d\n", s32GainIndex);
            return W_FALSE;
        }

        fBrightness = (float)pS32Brightness[0];
        if (fBrightness <= 0.0f) {
            fBrightness = 1.0f;
        }

        fBrightnessDef = (float)g_ptrDefaultBrightness[s32GainIndex];
        fRatio = fBrightnessDef / fBrightness;

        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++)
        {
            fBrightnessDef = (float)g_ptrDefaultBrightness[i];
            g_ptrRuntimeBrightness[i] = _W_ClampU32FromFloat(fBrightnessDef / fRatio, 100);
        }
    }
    else if (num == W_ISP_GAIN_STEP_NUM)
    {
        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++)
        {
            g_ptrRuntimeBrightness[i] = (AX_U32)_W_ClampS32(pS32Brightness[i], 0, 100);
        }
    }
    else
    {
        W_LOGE("invalid input num.\n");
        return W_FALSE;
    }

    s32GainIndex = W_SS_ISP_GetGainIndex();
    if (s32GainIndex < 0 || s32GainIndex >= W_ISP_GAIN_STEP_NUM) {
        W_LOGE("invalid gain index: %d\n", s32GainIndex);
        return W_FALSE;
    }

    stYcProc.tManualParam.nYcprocBrightness = (AX_U16)(g_ptrRuntimeBrightness[s32GainIndex] * 5.12f);
    s32Ret = AX_ISP_IQ_SetYcprocParam(0, &stYcProc);
    if (s32Ret == AX_SUCCESS)
    {
        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++) {
            pS32Brightness[i] = (W_S32)g_ptrRuntimeBrightness[i];
        }
        return W_TRUE;
    }

    return W_FALSE;
}

W_BOOL W_SS_ISP_GetBrightness(W_U32 *pU32Brightness)
{
    AX_S32 s32GainIndex = W_SS_ISP_GetGainIndex();

    if (!pU32Brightness) {
        W_LOGE("null output pointer.\n");
        return W_FALSE;
    }

    if (s32GainIndex < 0 || s32GainIndex >= W_ISP_GAIN_STEP_NUM) {
        W_LOGE("invalid gain index: %d\n", s32GainIndex);
        return W_FALSE;
    }

    *pU32Brightness = g_ptrRuntimeBrightness[s32GainIndex];
    return W_TRUE;
}

W_BOOL W_SS_ISP_SetContrast(W_S32 *pS32Contrast, W_S32 num)
{
    AX_ISP_IQ_YCPROC_PARAM_T stYcProc;
    AX_S32 s32Ret = AX_FAILURE;
    AX_S32 s32GainIndex = 0;
    float fRatio = 0.0f, fContrast = 0.0f, fContrastDef = 0.0f;

    if (!pS32Contrast) {
        W_LOGE("null input pointer.\n");
        return W_FALSE;
    }

    s32Ret = AX_ISP_IQ_GetYcprocParam(0, &stYcProc);
    if (AX_SUCCESS != s32Ret)
    {
        W_LOGE("MI_ISP_IQ_GetContrast fail:0x%x\n", s32Ret);
        return W_FALSE;
    }

    if (num == 0)
    {
        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++)
        {
            g_ptrRuntimeContrast[i] = g_ptrDefaultContrast[i];
        }
    }
    else if (num == 1)
    {
        s32GainIndex = W_SS_ISP_GetGainIndex();
        if (s32GainIndex < 0 || s32GainIndex >= W_ISP_GAIN_STEP_NUM) {
            W_LOGE("invalid gain index: %d\n", s32GainIndex);
            return W_FALSE;
        }

        fContrast = (float)pS32Contrast[0];
        if (fContrast <= 0.0f) {
            fContrast = 1.0f;
        }

        fContrastDef = (float)g_ptrDefaultContrast[s32GainIndex];
        fRatio = fContrastDef / fContrast;

        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++)
        {
            fContrastDef = (float)g_ptrDefaultContrast[i];
            g_ptrRuntimeContrast[i] = _W_ClampU32FromFloat(fContrastDef / fRatio, 100);
        }
    }
    else if (num == W_ISP_GAIN_STEP_NUM)
    {
        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++)
        {
            g_ptrRuntimeContrast[i] = (AX_U32)_W_ClampS32(pS32Contrast[i], 0, 100);
        }
    }
    else
    {
        W_LOGE("invalid input num.\n");
        return W_FALSE;
    }

    s32GainIndex = W_SS_ISP_GetGainIndex();
    if (s32GainIndex < 0 || s32GainIndex >= W_ISP_GAIN_STEP_NUM) {
        W_LOGE("invalid gain index: %d\n", s32GainIndex);
        return W_FALSE;
    }

    stYcProc.tManualParam.nYcprocContrast = (AX_S16)(g_ptrRuntimeContrast[s32GainIndex] * 5.12f);
    s32Ret = AX_ISP_IQ_SetYcprocParam(0, &stYcProc);
    if (s32Ret == AX_SUCCESS)
    {
        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++) {
            pS32Contrast[i] = (W_S32)g_ptrRuntimeContrast[i];
        }
        return W_TRUE;
    }

    return W_FALSE;
}

W_BOOL W_SS_ISP_GetContrast(W_U32 *pU32Contrast)
{
    AX_S32 s32GainIndex = W_SS_ISP_GetGainIndex();

    if (!pU32Contrast) {
        W_LOGE("null output pointer.\n");
        return W_FALSE;
    }

    if (s32GainIndex < 0 || s32GainIndex >= W_ISP_GAIN_STEP_NUM) {
        W_LOGE("invalid gain index: %d\n", s32GainIndex);
        return W_FALSE;
    }

    *pU32Contrast = g_ptrRuntimeContrast[s32GainIndex];
    return W_TRUE;
}

W_BOOL W_SS_ISP_SetSaturation(W_S32 *pS32Saturation, W_S32 num)
{
    AX_ISP_IQ_YCPROC_PARAM_T stYcProc;
    AX_S32 s32Ret = AX_FAILURE;
    AX_S32 s32GainIndex = 0;
    AX_U8 nPipeId = 0;
    float fRatio = 0.0f, fSaturation = 0.0f, fSaturationDef = 0.0f;

    if (!pS32Saturation) {
        W_LOGE("null input pointer.\n");
        return W_FALSE;
    }

    s32Ret = AX_ISP_IQ_GetYcprocParam(nPipeId, &stYcProc);
    if (AX_SUCCESS != s32Ret)
    {
        W_LOGE("AX_ISP_IQ_GetYcprocParam fail: 0x%x\n", s32Ret);
        return W_FALSE;
    }

    if (num == 0)
    {
        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++)
        {
            g_ptrRuntimeSaturation[i] = g_ptrDefaultSaturation[i];
        }
    }
    else if (num == 1)
    {
        s32GainIndex = W_SS_ISP_GetGainIndex();
        if (s32GainIndex < 0 || s32GainIndex >= W_ISP_GAIN_STEP_NUM) {
            W_LOGE("invalid gain index: %d\n", s32GainIndex);
            return W_FALSE;
        }

        fSaturation = (float)pS32Saturation[0] * 127.0f / 100.0f;
        if (fSaturation <= 0.0f) {
            fSaturation = 1.0f;
        }

        fSaturationDef = (float)g_ptrDefaultSaturation[s32GainIndex];
        fRatio = fSaturationDef / fSaturation;

        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++)
        {
            fSaturationDef = (float)g_ptrDefaultSaturation[i];
            g_ptrRuntimeSaturation[i] = _W_ClampU8FromFloat(fSaturationDef / fRatio, 127);
        }
    }
    else if (num == W_ISP_GAIN_STEP_NUM)
    {
        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++)
        {
            g_ptrRuntimeSaturation[i] = (AX_U8)_W_ClampS32(pS32Saturation[i], 0, 127);
        }
    }
    else
    {
        W_LOGE("invalid input num.\n");
        return W_FALSE;
    }

    s32GainIndex = W_SS_ISP_GetGainIndex();
    if (s32GainIndex < 0 || s32GainIndex >= W_ISP_GAIN_STEP_NUM) {
        W_LOGE("invalid gain index: %d\n", s32GainIndex);
        return W_FALSE;
    }

    stYcProc.tManualParam.nYcprocSat = (AX_U16)(g_ptrRuntimeSaturation[s32GainIndex] * 128);
    if (AX_ISP_IQ_SetYcprocParam(nPipeId, &stYcProc) == AX_SUCCESS) {
        for (int i = 0; i < W_ISP_GAIN_STEP_NUM; i++) {
            pS32Saturation[i] = g_ptrRuntimeSaturation[i];
        }
        return W_TRUE;
    }
    return W_FALSE;
}

W_BOOL W_SS_ISP_GetSaturation(W_U32 *pU32Saturaion)
{
    AX_S32 s32GainIndex = W_SS_ISP_GetGainIndex();

    if (!pU32Saturaion) {
        W_LOGE("null output pointer.\n");
        return W_FALSE;
    }

    if (s32GainIndex < 0 || s32GainIndex >= W_ISP_GAIN_STEP_NUM) {
        W_LOGE("invalid gain index: %d\n", s32GainIndex);
        return W_FALSE;
    }

    *pU32Saturaion = (g_ptrRuntimeSaturation[s32GainIndex] * 100) / 127;
    if (*pU32Saturaion > 100) {
        *pU32Saturaion = 100;
    }

    return W_TRUE;
}

//曝光补偿
W_BOOL W_SS_ISP_SetEvComp(W_S32 s32EvComp)
{
    static AX_BOOL s_bAeTargetBackedUp = AX_FALSE;
    static AX_U8 s_u8AeTargetModeDefault = 0;
    static AX_U32 s_u32AeTargetDefault = 0;
    static const W_S32 s_s32EvCompDefault = 30;

    AX_S32 s32Ret = AX_FAILURE;
    AX_ISP_IQ_AE_PARAM_T stAeParam;
    AX_U8 nPipeId = 0;

    s32Ret = AX_ISP_IQ_GetAeParam(nPipeId, &stAeParam);
    if (s32Ret != AX_SUCCESS)
    {
        W_LOGE("AX_ISP_IQ_GetAeParam fail: 0x%x\n", s32Ret);
        return W_FALSE;
    }

    if (!s_bAeTargetBackedUp) {
        s_u8AeTargetModeDefault = stAeParam.tAeAlgAuto.tTargetParam.nTargetMode;
        s_u32AeTargetDefault = stAeParam.tAeAlgAuto.tTargetParam.nTarget;
        s_bAeTargetBackedUp = AX_TRUE;
    }

    /*
     * SigmaStar 原逻辑只是更新 EV 补偿值，不会改 AE 工作模式。
     * Axera 无直接等价接口，因此这里按“默认 target + 相对偏移”实现：
     * 默认配置值 30 视为零补偿点，EV 调整只影响 target，不覆盖原始 mode。
     */
    W_S32 s32Target = (W_S32)s_u32AeTargetDefault + ((s32EvComp - s_s32EvCompDefault) << 10);
    if (s32Target < 0) {
        s32Target = 0;
    }
    if (s32Target > 0x3FC00) {
        s32Target = 0x3FC00;
    }

    stAeParam.tAeAlgAuto.tTargetParam.nTargetMode = 0;
    stAeParam.tAeAlgAuto.tTargetParam.nTarget = (AX_U32)s32Target;

    s32Ret = AX_ISP_IQ_SetAeParam(nPipeId, &stAeParam);
    if (s32Ret == AX_SUCCESS)
    {
        W_LOGI("SetEvComp ui=%d, baseTarget=%u, target=%u, mode=%u\n",
               s32EvComp,
               s_u32AeTargetDefault,
               stAeParam.tAeAlgAuto.tTargetParam.nTarget,
               stAeParam.tAeAlgAuto.tTargetParam.nTargetMode);
        return W_TRUE;
    }

    W_LOGE("AX_ISP_IQ_SetAeParam fail: 0x%x\n", s32Ret);
    return W_FALSE;
}
//场景切换 核心是加载不同的 ISP 二进制文件
W_BOOL W_SS_ISP_SetScene(W_ST_ISPCfg *pStIspCfg)
{
    char acIqPath[64]={0};
    AX_S32 s32Ret = AX_FAILURE;
    AX_U8 nPipeId=0;

    if(pStIspCfg->s32Scene==0)
    {
        strncpy(acIqPath, DST_IQ_BIN, sizeof(acIqPath)-1);
    }
    else if(pStIspCfg->s32Scene==1)
    {
        strncpy(acIqPath, DST_IQ_BIN_WDR, sizeof(acIqPath)-1);
    }
    else if(pStIspCfg->s32Scene == 2)
    {
        strncpy(acIqPath, DST_IQ_BIN_VIVID, sizeof(acIqPath)-1);
    }
    else
    {
        W_LOGE("Unsupported scene.\n");
        return W_FALSE;
    }

    if(access(DST_IQ_BIN_CUSTOME, F_OK)==0)
    {
        strncpy(acIqPath, DST_IQ_BIN_CUSTOME, sizeof(acIqPath)-1);
    }

    if(strlen(g_defaultImageIQ)==0 || strcmp(acIqPath, g_defaultImageIQ) != 0)
    {
        W_LOGI("Loading new ISP Bin: %s\n", acIqPath);
         // 调用 Axera 加载 Bin 文件的接口
        s32Ret = AX_ISP_LoadBinParams(nPipeId, acIqPath);
        if (s32Ret != AX_SUCCESS) {
            W_LOGE("AX_ISP_LoadBinParams fail: 0x%x\n", s32Ret);
            return W_FALSE;
        }

        // 记录当前加载的 Bin 路径
        strncpy(g_defaultImageIQ, acIqPath, sizeof(g_defaultImageIQ) - 1);

        /* 
         * 由于无法从 Axera 硬件读回 16 点数组，我们手动将影子表设为“中性基准值”。
         * 这样后续的比例缩放函数 (num=1) 就会以这个新 Bin 为 1.0 倍基准。
         */
        for (int i = 0; i < 16; i++)
        {
            g_ptrDefaultSharpness[i]   = 1024; // 10bit 基准
            g_ptrDefaultBrightness[i]  = 50;   // 0-100 基准
            g_ptrDefaultContrast[i]    = 50;   // 0-100 基准
            g_ptrDefaultSaturation[i]  = 32;   // 按照你之前的 32=1.0x 逻辑
            g_ptrRuntimeSharpness[i]   = g_ptrDefaultSharpness[i];
            g_ptrRuntimeBrightness[i]  = g_ptrDefaultBrightness[i];
            g_ptrRuntimeContrast[i]    = g_ptrDefaultContrast[i];
            g_ptrRuntimeSaturation[i]  = g_ptrDefaultSaturation[i];
            // 切换 Bin 后，运行配置恢复为“使用默认”(-1)
            pStIspCfg->s32Brightness[i] = -1;
            pStIspCfg->s32Contrast[i]   = -1;
            pStIspCfg->s32Saturation[i] = -1;
            pStIspCfg->s32Sharpness[i]  = -1;
        }
        //pStIspCfg->s32EvComp = 0; // AE 补偿归零
    }
    else {
        // 如果 Bin 没变，为了保险也可以重新加载一次
        AX_ISP_LoadBinParams(nPipeId, acIqPath);
    }

    return W_TRUE;
}
//来切换 PAL (50Hz) 和 NTSC (60Hz) 制式
W_BOOL W_SS_ISP_SetVideoFormat(W_U8 u8VideoFormat)
{
    AX_S32 s32Ret = AX_FAILURE;
    AX_ISP_IQ_AE_PARAM_T stAeParam;
    AX_U8 nPipeId = 0;
    AX_U8 u8TargetFlickerPeriod = 0;

    if (u8VideoFormat == 50) {
        u8TargetFlickerPeriod = 0;
    } else if (u8VideoFormat == 60) {
        u8TargetFlickerPeriod = 1;
    } else {
        W_LOGE("invalid video format:%d\n", u8VideoFormat);
        return W_FALSE;
    }

    s32Ret = AX_ISP_IQ_GetAeParam(nPipeId, &stAeParam);
    if (s32Ret != AX_SUCCESS)
    {
        W_LOGE("AX_ISP_IQ_GetAeParam fail:0x%x\n", s32Ret);
        return W_FALSE;
    }

    if ((stAeParam.tAeAlgAuto.tIqAFDParams.nAntiFlickerMode == 1) &&
        (stAeParam.tAeAlgAuto.tIqAFDParams.nFlickerPeriod == u8TargetFlickerPeriod)) {
        return W_TRUE;
    }

    stAeParam.tAeAlgAuto.tIqAFDParams.nAntiFlickerMode = 1;
    stAeParam.tAeAlgAuto.tIqAFDParams.nFlickerPeriod = u8TargetFlickerPeriod;

    s32Ret = AX_ISP_IQ_SetAeParam(nPipeId, &stAeParam);
    if (s32Ret == AX_SUCCESS)
    {
        return W_TRUE;
    }

    W_LOGE("AX_ISP_IQ_SetAeParam fail:0x%x\n", s32Ret);
    return W_FALSE;
}

static W_BOOL W_SS_ISP_SetOrien(W_BOOL bMirror, W_BOOL bFlip)
{
    AX_S32 s32Ret=0;
    AX_U8 nPipeId=0;
    AX_VIN_CHN_ID_E eChnId = AX_VIN_CHN_ID_MAIN; 
    s32Ret=AX_VIN_SetPipeMirror(nPipeId,bMirror == W_TRUE?AX_TRUE:AX_FALSE);
    if(s32Ret!=0){
        W_LOGE("AX_VIN_SetPipeMirror failed,ret=0x%x",s32Ret);
        return W_FALSE;
    }
    s32Ret=AX_VIN_SetChnFlip(nPipeId,eChnId,bFlip == W_TRUE?AX_TRUE:AX_FALSE);
    if(s32Ret!=0){
        W_LOGE("AX_VIN_SetChnFlip failed,ret=0x%x",s32Ret);
        return W_FALSE;
    }
    return W_TRUE;
}

W_BOOL W_SS_ISP_RefreshDayNightConfig(W_ST_DayNightCfg *pStDNCfg)
{
    pthread_mutex_lock(&g_ispHandler.taskMutex);
    g_ispHandler.stDayNightConfig = *pStDNCfg;
    pthread_mutex_unlock(&g_ispHandler.taskMutex);

    return W_TRUE;
}

W_BOOL W_SS_ISP_SetWhiteBalance(W_ST_ISPCfg *pStIspCfg)
{
    static AX_BOOL s_bAwbDefaultGainBackedUp = AX_FALSE;
    static AX_U16 s_u16DefaultAwbRGain = 256;
    static AX_U16 s_u16DefaultAwbBGain = 256;
    AX_S32 s32Ret = AX_FAILURE;
    AX_ISP_IQ_AWB_PARAM_T stAwbParam;
    AX_ISP_IQ_AWB_STATUS_T stAwbStatus;
    AX_U8 nPipeId = 0;
    AX_U32 u32TargetRGain = 0;
    AX_U32 u32TargetBGain = 0;

    if (!pStIspCfg)
    {
        W_LOGE("null input pointer.\n");
        return W_FALSE;
    }

    s32Ret = AX_ISP_IQ_GetAwbParam(nPipeId, &stAwbParam);
    if (s32Ret != AX_SUCCESS) {
        W_LOGE("AX_ISP_IQ_GetAwbParam fail:0x%x\n", s32Ret);
        return W_FALSE;
    }

    s32Ret = AX_ISP_IQ_GetAwbStatus(nPipeId, &stAwbStatus);
    if (s32Ret != AX_SUCCESS) {
        W_LOGE("AX_ISP_IQ_GetAwbStatus fail:0x%x\n", s32Ret);
        return W_FALSE;
    }

    if (!s_bAwbDefaultGainBackedUp) {
        s_u16DefaultAwbRGain = stAwbStatus.tGainStatus.nGainR < 256 ? 256 : stAwbStatus.tGainStatus.nGainR;
        s_u16DefaultAwbBGain = stAwbStatus.tGainStatus.nGainB < 256 ? 256 : stAwbStatus.tGainStatus.nGainB;
        s_bAwbDefaultGainBackedUp = AX_TRUE;
        W_LOGI("backup awb default gain, R=%u, B=%u\n", s_u16DefaultAwbRGain, s_u16DefaultAwbBGain);
    }

    if (g_defaultWBRgain == -1) {
        g_defaultWBRgain = 128;
    }
    if (g_defaultWBBgain == -1) {
        g_defaultWBBgain = 128;
    }

    if (pStIspCfg->s32WBMode == 0) {
        stAwbParam.nEnable = AX_TRUE;
    } else {
        AX_U32 u32BaseUiR = (AX_U32)((g_defaultWBRgain <= 0) ? 128 : g_defaultWBRgain);
        AX_U32 u32BaseUiB = (AX_U32)((g_defaultWBBgain <= 0) ? 128 : g_defaultWBBgain);

        stAwbParam.nEnable = AX_FALSE;
        stAwbParam.tManualParam.nManualMode = 0;

        u32TargetRGain = ((AX_U32)s_u16DefaultAwbRGain * (AX_U32)_W_ClampS32(pStIspCfg->s32WBRgain, 0, 255)) / u32BaseUiR;
        u32TargetBGain = ((AX_U32)s_u16DefaultAwbBGain * (AX_U32)_W_ClampS32(pStIspCfg->s32WBBgain, 0, 255)) / u32BaseUiB;

        stAwbParam.tManualParam.tGain.nGainR = (AX_U16)_W_ClampS32((W_S32)u32TargetRGain, 256, 4095);
        stAwbParam.tManualParam.tGain.nGainGr = 256;
        stAwbParam.tManualParam.tGain.nGainGb = 256;
        stAwbParam.tManualParam.tGain.nGainB = (AX_U16)_W_ClampS32((W_S32)u32TargetBGain, 256, 4095);
    }

    s32Ret = AX_ISP_IQ_SetAwbParam(nPipeId, &stAwbParam);
    if (s32Ret != AX_SUCCESS) {
        W_LOGE("AX_ISP_IQ_SetAwbParam fail:0x%x\n", s32Ret);
        return W_FALSE;
    }

    return W_TRUE;
}

W_BOOL W_SS_ISP_GetWhiteBalance(W_ST_ISPCfg *pStIspCfg)
{
    static AX_BOOL s_bAwbDefaultGainBackedUp = AX_FALSE;
    static AX_U16 s_u16DefaultAwbRGain = 256;
    static AX_U16 s_u16DefaultAwbBGain = 256;
    AX_S32 s32Ret = AX_FAILURE;
    AX_ISP_IQ_AWB_PARAM_T stAwbParam;
    AX_ISP_IQ_AWB_STATUS_T stAwbStatus;
    AX_U8 nPipeId = 0;

    if (!pStIspCfg)
    {
        W_LOGE("null input pointer.\n");
        return W_FALSE;
    }

    s32Ret = AX_ISP_IQ_GetAwbParam(nPipeId, &stAwbParam);
    if (s32Ret != AX_SUCCESS) {
        W_LOGE("AX_ISP_IQ_GetAwbParam fail:0x%x\n", s32Ret);
        return W_FALSE;
    }

    s32Ret = AX_ISP_IQ_GetAwbStatus(nPipeId, &stAwbStatus);
    if (s32Ret != AX_SUCCESS) {
        W_LOGE("AX_ISP_IQ_GetAwbStatus fail:0x%x\n", s32Ret);
        return W_FALSE;
    }

    if (!s_bAwbDefaultGainBackedUp) {
        s_u16DefaultAwbRGain = stAwbStatus.tGainStatus.nGainR < 256 ? 256 : stAwbStatus.tGainStatus.nGainR;
        s_u16DefaultAwbBGain = stAwbStatus.tGainStatus.nGainB < 256 ? 256 : stAwbStatus.tGainStatus.nGainB;
        s_bAwbDefaultGainBackedUp = AX_TRUE;
        W_LOGI("backup awb default gain, R=%u, B=%u\n", s_u16DefaultAwbRGain, s_u16DefaultAwbBGain);
    }

    if (g_defaultWBRgain == -1) {
        g_defaultWBRgain = 128;
    }
    if (g_defaultWBBgain == -1) {
        g_defaultWBBgain = 128;
    }

    pStIspCfg->s32WBMode = stAwbParam.nEnable ? 0 : 1;
    if (stAwbParam.nEnable) {
        pStIspCfg->s32WBRgain = g_defaultWBRgain;
        pStIspCfg->s32WBBgain = g_defaultWBBgain;
    } else {
        pStIspCfg->s32WBRgain = _W_ClampS32((W_S32)(((AX_U32)stAwbParam.tManualParam.tGain.nGainR * (AX_U32)g_defaultWBRgain) / s_u16DefaultAwbRGain), 0, 255);
        pStIspCfg->s32WBBgain = _W_ClampS32((W_S32)(((AX_U32)stAwbParam.tManualParam.tGain.nGainB * (AX_U32)g_defaultWBBgain) / s_u16DefaultAwbBGain), 0, 255);
    }

    return W_TRUE;
}

W_BOOL W_SS_ISP_RefreshImageConfig(W_ST_ISPCfg *pStIspCfg)
{
    W_LOGE("isp___pstISPCfg->s32EvComp: %d \n", pStIspCfg->s32EvComp);
    if( (W_SS_ISP_SetScene(pStIspCfg) == W_TRUE) &&
        (W_SS_ISP_SetBrightness(pStIspCfg->s32Brightness, pStIspCfg->s32Brightness[0] == -1 ? 0 : 16)==W_TRUE) &&
        (W_SS_ISP_SetContrast(pStIspCfg->s32Contrast, pStIspCfg->s32Contrast[0] == -1 ? 0 :16)) &&
        (W_SS_ISP_SetSaturation(pStIspCfg->s32Saturation, pStIspCfg->s32Saturation[0] == -1 ? 0 :16)) &&
         (W_SS_ISP_SetSharpness(pStIspCfg->s32Sharpness,pStIspCfg->s32Sharpness[0]==-1 ? 0 : 16) == W_TRUE)&&
        (W_SS_ISP_SetVideoFormat(pStIspCfg->u8VideoFormat) == W_TRUE) &&
        (W_SS_ISP_SetOrien(pStIspCfg->bMirror, pStIspCfg->bFlip) == W_TRUE) &&
        (W_SS_ISP_SetEvComp(pStIspCfg->s32EvComp) == W_TRUE) &&
        (W_SS_ISP_SetWhiteBalance(pStIspCfg) == W_TRUE))
    {
        return W_TRUE;
    }

    return W_FALSE;
}

W_BOOL W_SS_ISP_Start(W_ST_ISPCfg *pStIspCfg, W_ST_DayNightCfg *pStDNCfg)
{
    W_BOOL bRet = W_FALSE;

    g_ispHandler.stIspConfig        = *pStIspCfg;
    g_ispHandler.stDayNightConfig   = *pStDNCfg;
    g_ispHandler.ispBeatCntNow      = 0;
    g_ispHandler.ispBeatCntPre      = 0;

    bRet = W_SS_ISP_RefreshImageConfig(pStIspCfg);
    if (W_TRUE != bRet)
    {
        W_LOGE("fail at W_ISP_Init\n");
        return W_FALSE;
    }

    g_ispHandler.bThreadExit        = W_FALSE;
    pthread_mutex_init(&g_ispHandler.taskMutex, NULL);
    if(pthread_create(&g_ispHandler.pThread, 0, W_ISP_SoftDayNightSwitchTaskRoutine, (void *)&g_ispHandler) == 0)
    {
        W_LOGI("create day night switch task succ.\n");
        bRet = W_TRUE;
        #if W_SS_ISP_ENABLE_IQ_SERVER
            AX_S32 s32Ret = AX_NT_CtrlInit(8082); // 对应你 JSON 里的端口
            if (s32Ret == 0) {
                W_LOGI("Axera Tuning Server (Ctrl) started on port 8082.\n");
            }
        #endif
    }
    else
    {
        W_LOGI("create day night switch task fail.\n");
        bRet = W_FALSE;
    }

    return bRet;
}

W_VOID W_SS_ISP_Stop(W_VOID)
{
#if W_SS_ISP_ENABLE_IQ_SERVER
    AX_NT_CtrlDeInit();
#endif
    //stop thread
    g_ispHandler.bThreadExit = W_TRUE;
    pthread_join(g_ispHandler.pThread, NULL);
    pthread_mutex_destroy(&g_ispHandler.taskMutex);

    return;
}

W_BOOL W_SS_ISP_IsAlive()
{
    if(g_ispHandler.ispBeatCntNow==g_ispHandler.ispBeatCntPre)
        return W_FALSE;

    g_ispHandler.ispBeatCntPre = g_ispHandler.ispBeatCntNow;

    return W_TRUE;
}

W_BOOL W_SS_ISP_SetLdc(W_BOOL bLDC)
{
    static const AX_ISP_IQ_LDC_PARAM_T s_stDefaultLdcParam = {
        1,
        AX_ISP_IQ_LDC_TYPE_V1,
        {
            AX_TRUE,
            0,
            0,
            0,
            0,
            0,
            0,
            0,
        },
        {
            {
                {100, 0, 0},
                {0, 100, 0},
                {0, 0, 100},
            },
            {0, 0, 0, 0, 0, 0, 0, 0},
        },
    };
    AX_S32 s32Ret = AX_FAILURE;
    AX_ISP_IQ_LDC_PARAM_T stLdcParam = s_stDefaultLdcParam;
    AX_U8 nPipeId = 0;
    const char *pszLdcType = "V1";

    if (bLDC == W_TRUE)
    {
        stLdcParam.nLdcEnable = AX_TRUE;
    }
    else
    {
        stLdcParam.nLdcEnable = AX_FALSE;
    }

    W_LOGI("set ldc %s, type=%s(%u), aspect=%d, xRatio=%d, yRatio=%d, xyRatio=%d, centerX=%d, centerY=%d, distortion=%d, spread=%d, v2diag=(%u,%u,%u)\n",
           bLDC == W_TRUE ? "enable" : "disable",
           pszLdcType,
           stLdcParam.nType,
           stLdcParam.tLdcV1Param.bAspect,
           stLdcParam.tLdcV1Param.nXRatio,
           stLdcParam.tLdcV1Param.nYRatio,
           stLdcParam.tLdcV1Param.nXYRatio,
           stLdcParam.tLdcV1Param.nCenterXOffset,
           stLdcParam.tLdcV1Param.nCenterYOffset,
           stLdcParam.tLdcV1Param.nDistortionRatio,
           stLdcParam.tLdcV1Param.nSpreadCoef,
           stLdcParam.tLdcV2Param.nMatrix[0][0],
           stLdcParam.tLdcV2Param.nMatrix[1][1],
           stLdcParam.tLdcV2Param.nMatrix[2][2]);

    s32Ret = AX_ISP_IQ_SetLdcParam(nPipeId, &stLdcParam);
    if (s32Ret == AX_SUCCESS)
    {
        return W_TRUE;
    }

    W_LOGE("AX_ISP_IQ_SetLdcParam fail:0x%x\n", s32Ret);
    return W_FALSE;
}