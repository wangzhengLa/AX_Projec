#ifndef __W_SS_ISP_SSC375_H__
#define __W_SS_ISP_SSC375_H__

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

#define W_SS_ISP_ENABLE_IQ_SERVER       (1)

/* 图像参数 亮度,饱和度,对比度,锐度 四个参数设置接口:
   W_S32 *array, 输入输出参数, 长度需固定为16, 作为输入时, 实际有用数据长度为0/1/16, 具体依赖参数num,
           作为输出时,长度为16, 存放当前对应参数的16个不同SensorGain下的值;
   W_S32 num, 输入参数
         num为0时, 表示图像参数要恢复默认,
         num为1时,取array[0]作为输入,要设置当前SensorGain下的对应值, 需要根据取值范围进行转换;
         num为16时, 设置所有SensorGain下的值, 不需要转换 */
W_BOOL W_SS_ISP_SetSaturation(W_S32 *array, W_S32 num);
W_BOOL W_SS_ISP_SetContrast(W_S32 *array, W_S32 num);
W_BOOL W_SS_ISP_SetBrightness(W_S32 *array, W_S32 num);
W_BOOL W_SS_ISP_SetSharpness(W_S32 *array, W_S32 num);
W_BOOL W_SS_ISP_SetVideoFormat(W_U8 u8VideoFormat);

W_BOOL W_SS_ISP_GetSaturation(W_U32 *pU32Saturation);
W_BOOL W_SS_ISP_GetContrast(W_U32 *pU32Contrast);
W_BOOL W_SS_ISP_GetBrightness(W_U32 *pU32Brightness);
W_BOOL W_SS_ISP_GetSharpness(W_U32 *pU32Sharpness);
W_BOOL W_SS_ISP_SetWhiteBalance(W_ST_ISPCfg *pStIspCfg);
W_BOOL W_SS_ISP_GetWhiteBalance(W_ST_ISPCfg *pStIspCfg);

W_BOOL W_SS_ISP_RefreshDayNightConfig(W_ST_DayNightCfg *pStDNCfg);
W_BOOL W_SS_ISP_RefreshImageConfig(W_ST_ISPCfg *pStIspCfg);
W_BOOL W_SS_ISP_Start(W_ST_ISPCfg *pStIspCfg, W_ST_DayNightCfg *pStDNCfg);
W_VOID W_SS_ISP_Stop(W_VOID);
W_BOOL W_SS_ISP_IsAlive();
W_BOOL W_SS_ISP_SetLdc(W_BOOL bLDC);
W_BOOL W_SS_ISP_SetScene(W_ST_ISPCfg *pStIspCfg);
W_BOOL W_SS_ISP_SetEvComp(W_S32 s32EvComp);


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif //__W_SS_ISP_SSC375_H__
