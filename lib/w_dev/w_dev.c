/**
* @file			w_dev.c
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


#include "w_dev.h"
#include "w_conf.h"
#include "w_conf_comm.h"

#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>

#define DEF_DEVINFO_DEVICE_MODEL			"FR3"
#define DEF_DEVINFO_DEVICE_HWVER			"HW_Release_V1.0"
#define DEF_DEVINFO_DEVICE_MANUC			"WanDianZhang"
#define DEF_DEVINFO_DEVICE_SN				"183500100001"
#define DEF_DEVINFO_DEVICE_PCS				"EMPTY_FIELD"
#define DEF_DEVINFO_DEVICE_DTBID			"EMPTY_FIELD"
#define DEF_DEVINFO_DEVICE_MDATE			"2018-07-15"
#define DEF_DEVINFO_NETWORK_ETH_MAC			"D4:7C:44:90:00:00"
#define DEF_DEVINFO_NETWORK_WLAN_MAC		"D4:7C:44:90:00:01"

W_S32 W_DevReadManufactureInfo(W_ST_DevManufactureInfo *pstDevManufactureInfo)
{
	W_S32 s32Ret = W_FAIL;
	char ori_buffer[OVO_MTD_WRSZ_4K] = {0};
	char buffer[OVO_MTD_WRSZ_4K] = {0};

	if(NULL == pstDevManufactureInfo){
		return W_FAIL;
	}

	s32Ret = OVOConfReadMtd(OVO_CONF_DEVINFO_MTD, ori_buffer, OVO_MTD_WRSZ_4K);
	if (s32Ret != 0) {
		return W_FAIL;
	}

	memcpy(buffer, ori_buffer, OVO_MTD_WRSZ_4K);
    s32Ret = OVOConfParseDevinfo(buffer, OVO_CONF_DEVINFO_OFFSET_DEVICE, OVO_CONF_DEVINFO_SEG_DEVICE, DEVINFO_DEVICE_MODEL, pstDevManufactureInfo->cModelNum, sizeof(pstDevManufactureInfo->cModelNum));
	if (s32Ret != 0) {
		return W_FAIL;
	}

	memcpy(buffer, ori_buffer, OVO_MTD_WRSZ_4K);
	s32Ret = OVOConfParseDevinfo(buffer, OVO_CONF_DEVINFO_OFFSET_DEVICE, OVO_CONF_DEVINFO_SEG_DEVICE, DEVINFO_DEVICE_MANUC, pstDevManufactureInfo->cManufacturer, sizeof(pstDevManufactureInfo->cManufacturer));
	if (s32Ret != 0) {
		return W_FAIL;
	}
	
	memcpy(buffer, ori_buffer, OVO_MTD_WRSZ_4K);
    s32Ret = OVOConfParseDevinfo(buffer, OVO_CONF_DEVINFO_OFFSET_DEVICE, OVO_CONF_DEVINFO_SEG_DEVICE, DEVINFO_DEVICE_HWVER, pstDevManufactureInfo->cHardVersion, sizeof(pstDevManufactureInfo->cHardVersion));
	if (s32Ret != 0) {
		return W_FAIL;
	}

	memcpy(buffer, ori_buffer, OVO_MTD_WRSZ_4K);
	s32Ret = OVOConfParseDevinfo(buffer, OVO_CONF_DEVINFO_OFFSET_DEVICE, OVO_CONF_DEVINFO_SEG_DEVICE, DEVINFO_DEVICE_MDATE, pstDevManufactureInfo->cDataOfManufacture, sizeof(pstDevManufactureInfo->cDataOfManufacture));
	if (s32Ret != 0) {
		return W_FAIL;
	}

	memcpy(buffer, ori_buffer, OVO_MTD_WRSZ_4K);
	s32Ret = OVOConfParseDevinfo(buffer, OVO_CONF_DEVINFO_OFFSET_DEVICE, OVO_CONF_DEVINFO_SEG_DEVICE, DEVINFO_DEVICE_SN, pstDevManufactureInfo->cSN, sizeof(pstDevManufactureInfo->cSN));
	if (s32Ret != 0) {
		return W_FAIL;
	}

	/* 扩展 20210324 by huangzuhong */
	memcpy(buffer, ori_buffer, OVO_MTD_WRSZ_4K);
	s32Ret = OVOConfParseDevinfo(buffer, OVO_CONF_DEVINFO_OFFSET_DEVICE, OVO_CONF_DEVINFO_SEG_DEVICE, DEVINFO_DEVICE_PCS, pstDevManufactureInfo->cPCS, sizeof(pstDevManufactureInfo->cPCS));
	if (s32Ret != 0) {
		snprintf(pstDevManufactureInfo->cPCS, sizeof(pstDevManufactureInfo->cPCS) - 1, "%s", DEF_DEVINFO_DEVICE_PCS);
	}

	/* 扩展 20240619 by huangzuhong */
	memcpy(buffer, ori_buffer, OVO_MTD_WRSZ_4K);
	s32Ret = OVOConfParseDevinfo(buffer, OVO_CONF_DEVINFO_OFFSET_DEVICE, OVO_CONF_DEVINFO_SEG_DEVICE, DEVINFO_DEVICE_DTBID, pstDevManufactureInfo->cDTBID, sizeof(pstDevManufactureInfo->cDTBID));
	if (s32Ret != 0) {
		snprintf(pstDevManufactureInfo->cDTBID, sizeof(pstDevManufactureInfo->cDTBID) - 1, "%s", DEF_DEVINFO_DEVICE_DTBID);
	}

	memcpy(buffer, ori_buffer, OVO_MTD_WRSZ_4K);
	s32Ret = OVOConfParseDevinfo(buffer, OVO_CONF_DEVINFO_OFFSET_NETWORK, OVO_CONF_DEVINFO_SEG_NETWORK, DEVINFO_NETWORK_ETH_MAC, pstDevManufactureInfo->cEthMac, sizeof(pstDevManufactureInfo->cEthMac));
	if (s32Ret != 0) {
		return W_FAIL;
	}


	memcpy(buffer, ori_buffer, OVO_MTD_WRSZ_4K);
	s32Ret = OVOConfParseDevinfo(buffer, OVO_CONF_DEVINFO_OFFSET_NETWORK, OVO_CONF_DEVINFO_SEG_NETWORK, DEVINFO_NETWORK_WLAN_MAC, pstDevManufactureInfo->cWlanMac, sizeof(pstDevManufactureInfo->cWlanMac));
	if (s32Ret != 0) {
		return W_FAIL;
	}

	return W_SUCC;
}

W_S32 W_DevSetDefManufactureInfo(W_ST_DevManufactureInfo *pstDevManufactureInfo)
{
	if (NULL == pstDevManufactureInfo) {
		return W_FAIL;
	}

	memset(pstDevManufactureInfo->cModelNum, 0, sizeof(pstDevManufactureInfo->cModelNum));
	memset(pstDevManufactureInfo->cManufacturer, 0, sizeof(pstDevManufactureInfo->cManufacturer));
	memset(pstDevManufactureInfo->cHardVersion, 0, sizeof(pstDevManufactureInfo->cHardVersion));
	memset(pstDevManufactureInfo->cDataOfManufacture, 0, sizeof(pstDevManufactureInfo->cDataOfManufacture));
	memset(pstDevManufactureInfo->cSN, 0, sizeof(pstDevManufactureInfo->cSN));
	memset(pstDevManufactureInfo->cPCS, 0, sizeof(pstDevManufactureInfo->cPCS));
	memset(pstDevManufactureInfo->cDTBID, 0, sizeof(pstDevManufactureInfo->cDTBID));
	memset(pstDevManufactureInfo->cEthMac, 0, sizeof(pstDevManufactureInfo->cEthMac));
	memset(pstDevManufactureInfo->cWlanMac, 0, sizeof(pstDevManufactureInfo->cWlanMac));

	snprintf(pstDevManufactureInfo->cModelNum, sizeof(pstDevManufactureInfo->cModelNum) - 1, "%s", DEF_DEVINFO_DEVICE_MODEL);
	snprintf(pstDevManufactureInfo->cManufacturer, sizeof(pstDevManufactureInfo->cManufacturer) - 1, "%s", DEF_DEVINFO_DEVICE_MANUC);
	snprintf(pstDevManufactureInfo->cHardVersion, sizeof(pstDevManufactureInfo->cHardVersion) - 1, "%s", DEF_DEVINFO_DEVICE_HWVER);
	snprintf(pstDevManufactureInfo->cDataOfManufacture, sizeof(pstDevManufactureInfo->cDataOfManufacture) - 1, "%s", DEF_DEVINFO_DEVICE_MDATE);
	snprintf(pstDevManufactureInfo->cSN, sizeof(pstDevManufactureInfo->cSN) - 1, "%s", DEF_DEVINFO_DEVICE_SN);
	snprintf(pstDevManufactureInfo->cPCS, sizeof(pstDevManufactureInfo->cPCS) - 1, "%s", DEF_DEVINFO_DEVICE_PCS);
	snprintf(pstDevManufactureInfo->cDTBID, sizeof(pstDevManufactureInfo->cDTBID) - 1, "%s", DEF_DEVINFO_DEVICE_DTBID);
	snprintf(pstDevManufactureInfo->cEthMac, sizeof(pstDevManufactureInfo->cEthMac) - 1, "%s", DEF_DEVINFO_NETWORK_ETH_MAC);
	snprintf(pstDevManufactureInfo->cWlanMac, sizeof(pstDevManufactureInfo->cWlanMac) - 1, "%s", DEF_DEVINFO_NETWORK_WLAN_MAC);

	return W_SUCC;
}