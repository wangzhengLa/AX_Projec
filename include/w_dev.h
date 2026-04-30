/**
* @file			w_dev.h
* @brief		设备信息头文件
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


#ifndef _W_DEV_H_
#define _W_DEV_H_

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

#include "w_type.h"


#define W_DEV_MAX_STR_LEN		256
#define W_DEV_MAC_STR_LEN		20
typedef struct W_DevManufactureInfo_ST{
	W_CHAR cModelNum[W_DEV_MAX_STR_LEN + 1];
	W_CHAR cHardVersion[W_DEV_MAX_STR_LEN + 1];
	W_CHAR cManufacturer[W_DEV_MAX_STR_LEN + 1];
	W_CHAR cSN[W_DEV_MAX_STR_LEN + 1];
	W_CHAR cPCS[W_DEV_MAX_STR_LEN + 1];
	W_CHAR cDTBID[W_DEV_MAX_STR_LEN + 1];
	W_CHAR cDataOfManufacture[W_DEV_MAX_STR_LEN + 1];
	W_CHAR cEthMac[W_DEV_MAC_STR_LEN + 1];
	W_CHAR cWlanMac[W_DEV_MAC_STR_LEN + 1];
}W_ST_DevManufactureInfo;


W_S32 W_DevReadManufactureInfo(W_ST_DevManufactureInfo *pstDevManufactureInfo);
W_S32 W_DevSetDefManufactureInfo(W_ST_DevManufactureInfo *pstDevManufactureInfo);



	
#ifdef __cplusplus
#if __cplusplus
	}
#endif
#endif /* __cplusplus */
	
#endif /* _W_DEV_H_ */

