#ifndef __COMMON_HW_H__
#define __COMMON_HW_H__
#ifdef __cplusplus
extern "C" {
#endif
#ifndef COMM_HW_PRT
#define COMM_HW_PRT(fmt...)   \
do {\
    printf("[COMM_FW][%s][%5d] ", __FUNCTION__, __LINE__);\
    printf(fmt);\
}while(0)
#endif


AX_S8 COMMON_ISP_GetI2cDevNode(AX_U8 nDevId);
#ifdef __cplusplus
}
#endif
#endif //__COMMON_HW_H__