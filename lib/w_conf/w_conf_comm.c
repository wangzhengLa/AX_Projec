#include "w_conf_comm.h"
#include "w_conf.h"
#include "w_log.h"
#include "w_type.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>


/******************************************/
/* 来自w_nwm.h */
#define DEF_IF_ETH  "eth0"
#if defined(_PLATFORM_rk356x) || defined(_PLATFORM_ssr621q) || defined(_PLATFORM_rk3576) || defined(_PLATFORM_bm1688) || defined(_PLATFORM_ssr931g)
#undef DEF_IF_ETH
#define DEF_IF_ETH  "br-lan"
#endif
#define DEF_IF_WLAN "wlan0"

/* 以太网默认的网络设置 */
#define DEF_EHT_CONNTYPE	"dhcp"
#define DEF_EHT_IP 			"172.30.16.254"
#define DEF_EHT_SUBNET 		"255.255.255.0"
#define DEF_EHT_GATEWAY 	"172.30.16.1"
#define DEF_EHT_DNS1 		"114.114.114.114"
#define DEF_EHT_DNS2 		"8.8.8.8"

/* 无线网口默认的静态IP */
#define DEF_WLAN_CONNTYPE	"dhcp"
#define DEF_WLAN_IP			"172.30.16.253"
#define DEF_WLAN_SUBNET		"255.255.255.0"
#define DEF_WLAN_GATEWAY 	"172.30.16.1"
#define DEF_WLAN_DNS1 		"114.114.114.114"
#define DEF_WLAN_DNS2 		"8.8.8.8"
/******************************************/

W_S32 W_NetConfInit(const W_S8 *seg, OVOConfItem **ppNetConfTable)
{
	int i;


	*ppNetConfTable = (OVOConfItem *) malloc(sizeof(OVOConfItem) * NETWORK_IDX_MAX);
	OVOConfItem *netConfTable = *ppNetConfTable;
	if (!netConfTable) {
		return -1;
	}

	if (!strcmp(seg, NETWORK_SEG_ETH)) {
		for (i = 0; i < NETWORK_IDX_MAX; i++) {
			netConfTable[i].seg = NETWORK_SEG_ETH;
			netConfTable[i].valType = OVO_CONF_VAL_TYPE_STR;
			netConfTable[i].hasDefault = 1;
			netConfTable[i].valStr = (char *)malloc(NETWORK_VAL_STRLEN);
			if (!netConfTable[i].valStr) {
				goto EXIT;
			}
			netConfTable[i].valLen = NETWORK_VAL_STRLEN;
			memset(netConfTable[i].valStr, 0, NETWORK_VAL_STRLEN);
			
			switch (i) {
				case NETWORK_IDX_INTERFACE:
					netConfTable[i].key = NETWORK_KEY_INTERFACE;
					netConfTable[i].defaultStr = DEF_IF_ETH;
					break;
				case NETWORK_IDX_CONNTYPE:
					netConfTable[i].key = NETWORK_KEY_CONNTYPE;
					netConfTable[i].defaultStr = DEF_EHT_CONNTYPE;
					break;
				case NETWORK_IDX_IPADDR:
					netConfTable[i].key = NETWORK_KEY_IPADDR;
					netConfTable[i].defaultStr = DEF_EHT_IP;
					break;
				case NETWORK_IDX_NETMASK:
					netConfTable[i].key = NETWORK_KEY_NETMASK;
					netConfTable[i].defaultStr = DEF_EHT_SUBNET;
					break;
				case NETWORK_IDX_GATEWAY:
					netConfTable[i].key = NETWORK_KEY_GATEWAY;
					netConfTable[i].defaultStr = DEF_EHT_GATEWAY;
					break;
				case NETWORK_IDX_DNS1:
					netConfTable[i].key = NETWORK_KEY_DNS1;
					netConfTable[i].defaultStr = DEF_EHT_DNS1;
					break;
				case NETWORK_IDX_DNS2:
					netConfTable[i].key = NETWORK_KEY_DNS2;
					netConfTable[i].defaultStr = DEF_EHT_DNS2;
					break;
				default:
					W_LOGE("unknow netwoking config type\n");
					goto EXIT;
			}
		}
	} else if (!strcmp(seg, NETWORK_SEG_WLAN)) {
		for (i = 0; i < NETWORK_IDX_MAX; i++) {
			netConfTable[i].seg = NETWORK_SEG_WLAN;
			netConfTable[i].valType = OVO_CONF_VAL_TYPE_STR;
			netConfTable[i].hasDefault = 1;
			netConfTable[i].valStr = (char *)malloc(NETWORK_VAL_STRLEN);
			if (!netConfTable[i].valStr) {
				goto EXIT;
			}
			netConfTable[i].valLen = NETWORK_VAL_STRLEN;
			memset(netConfTable[i].valStr, 0, NETWORK_VAL_STRLEN);
			
			switch (i) {
				case NETWORK_IDX_INTERFACE:
					netConfTable[i].key = NETWORK_KEY_INTERFACE;
					netConfTable[i].defaultStr = DEF_IF_WLAN;
					break;
				case NETWORK_IDX_CONNTYPE:
					netConfTable[i].key = NETWORK_KEY_CONNTYPE;
					netConfTable[i].defaultStr = DEF_WLAN_CONNTYPE;
					break;
				case NETWORK_IDX_IPADDR:
					netConfTable[i].key = NETWORK_KEY_IPADDR;
					netConfTable[i].defaultStr = DEF_WLAN_IP;
					break;
				case NETWORK_IDX_NETMASK:
					netConfTable[i].key = NETWORK_KEY_NETMASK;
					netConfTable[i].defaultStr = DEF_WLAN_SUBNET;
					break;
				case NETWORK_IDX_GATEWAY:
					netConfTable[i].key = NETWORK_KEY_GATEWAY;
					netConfTable[i].defaultStr = DEF_WLAN_GATEWAY;
					break;
				case NETWORK_IDX_DNS1:
					netConfTable[i].key = NETWORK_KEY_DNS1;
					netConfTable[i].defaultStr = DEF_WLAN_DNS1;
					break;
				case NETWORK_IDX_DNS2:
					netConfTable[i].key = NETWORK_KEY_DNS2;
					netConfTable[i].defaultStr = DEF_WLAN_DNS2;
					break;
				default:
					W_LOGE("unknow netwoking config type\n");
					goto EXIT;
			}
		}
	} else {
		return -1;
	}

	return 0;

EXIT:
	for (i = 0; i < NETWORK_IDX_MAX; i++) {
		if (netConfTable[i].valStr) {
			W_LOGD("free netConfTable[%d].valStr\n", i);
			free(netConfTable[i].valStr);
			netConfTable[i].valStr = NULL;
		}
	}
	if (netConfTable) {
		free(netConfTable);
		netConfTable = NULL;
	}
	
	return -1;
}

W_S32 W_NetConfRelease(OVOConfItem *netConfTable)
{
	int i;

	if (!netConfTable)
		return -1;

	for (i = 0; i < NETWORK_IDX_MAX; i++) {
		if (netConfTable[i].valStr) {
			W_LOGD("free netConfTable[%d].valStr\n", i);
			free(netConfTable[i].valStr);
			netConfTable[i].valStr = NULL;
		}
	}
	if (netConfTable) {
		free(netConfTable);
		netConfTable = NULL;
	}

	return 0;
}

/*
 * 镜头类型	喇叭 拾音器 wifi 红外灯 光敏 指示灯 IR-CUT T01 按键(Power/Reset) HeadPhone 以太网 PTZ wifi驱动
 */
static W_ST_HWCapability g_stDefHWCap = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, ""};

static W_ST_HWModelCapability g_stHWCapSet[] = {
	{"FR3", 		.stHWCap = {0, 1, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 0, "/system/drv/8188eu.ko"}},
	{"FR3-T", 		.stHWCap = {0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, ""}},
	{"FR3-AF",		.stHWCap = {1, 1, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 0, "/system/drv/8188eu.ko"}},
	{"FR3-L0922",	.stHWCap = {0, 0, 0, 1, 0, 0, 0, 0, 1, 1, 0, 1, 0, "/system/drv/8188eu.ko"}},
	{"P1",			.stHWCap = {0, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, "/system/drv/8188eu.ko"}},
	{"P1-AF",		.stHWCap = {1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, "/system/drv/8188eu.ko"}},
	{"C1",			.stHWCap = {0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, ""}},
	{"C1(v0)",		.stHWCap = {0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, ""}},
	{"C1(v1)",		.stHWCap = {0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, ""}},
	{"C1-FD",		.stHWCap = {0, 0, 1, 0, 0, 0, 0, 0, 1, 1, 0, 1, 0, ""}},
	{"FR3-C",		.stHWCap = {0, 0, 1, 0, 0, 0, 0, 0, 1, 1, 0, 1, 0, ""}},
	{"FR5",			.stHWCap = {0, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, "/system/drv/rtl8821cu.ko"}},
	{"FR3Pro",		.stHWCap = {0, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, "/system/drv/rtl8821cu.ko"}},
	{"PC8-A",		.stHWCap = {0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, ""}},
	{"D6P-A",		.stHWCap = {0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0, ""}},
	{"D6P-A Ver.B",	.stHWCap = {0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, "/system/drv/atbm603x_wifi_usb.ko"}},
	{"D6W",			.stHWCap = {0, 0, 1, 1, 0, 1, 0, 1, 0, 0, 0, 1, 0, "/system/drv/rtl8821cu.ko"}},
	{"PC8-B",		.stHWCap = {0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, ""}},
	{"PC8-C",		.stHWCap = {0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, ""}},
	{"PC8-C Plus",	.stHWCap = {0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, ""}},
	{"PC8-C Plus(W)",	 .stHWCap = {0, 0, 1, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, "/system/drv/rtl8821cu.ko"}},
	{"PC8-C Plus Ver.B", .stHWCap = {0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, ""}},
	{"PC8-C Plus Ver.B 4G", .stHWCap = {0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, ""}},
	{"PC8-C Plus Ver.C", .stHWCap = {0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, ""}},
	{"PC4i",		.stHWCap = {0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, ""}},
	{"PC4i-W",		.stHWCap = {0, 0, 1, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, "/system/drv/rtl8821cu.ko"}},
	{"PC4i-W Ver.B",.stHWCap = {0, 0, 1, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, "/system/drv/atbm603x_wifi_usb.ko"}},
	{"A1",			.stHWCap = {0, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 0, ""}},
	{"A1-W",		.stHWCap = {0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, "/system/drv/atbm603x_wifi_usb.ko"}},
	{"A1-C",		.stHWCap = {0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, ""}}, // PC4i改A1(imx335,PC4i外形)
	{"A2",			.stHWCap = {0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, ""}},
	{"test001",		.stHWCap = {0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 0, "/system/drv/8188eu.ko"}},
	{"test002",		.stHWCap = {0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 0, "/system/drv/atbm603x_wifi_usb.ko"}},
	{"P2",			.stHWCap = {0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, "/system/drv/8188fu.ko"}},
	{"P2-W",		.stHWCap = {0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 0, "/system/drv/8188fu.ko"}},
	{"P2-S",		.stHWCap = {0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, "/system/drv/8188fu.ko"}},
	{"P2-C",		.stHWCap = {0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, ""}},
	{"D6P-C",		.stHWCap = {0, 1, 1, 0, 1, 1, 1, 1, 0, 0, 1, 1, 0, ""}},
	{"D6P-C Ver.B",	.stHWCap = {0, 1, 1, 0, 1, 1, 1, 1, 0, 0, 1, 1, 0, ""}},
	{"D8P-C",		.stHWCap = {0, 1, 1, 0, 1, 1, 1, 1, 0, 0, 1, 1, 0, ""}},
	{"H1P-C",		.stHWCap = {0, 1, 1, 0, 1, 1, 1, 1, 0, 0, 1, 1, 0, ""}},
	{"robot-dome",	.stHWCap = {0, 1, 1, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, ""}},
	{"SC-8",		.stHWCap = {0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 1, 0, "/system/drv/8188fu.ko"}},
	{"T1",			.stHWCap = {0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, "/lib/modules/RTL8189FU.ko"}},
	{"T3",			.stHWCap = {0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, "/lib/modules/RTL8189FU.ko"}},
	{"N1",			.stHWCap = {0, 0, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, "/system/drv/aic8800_fdrv.ko"}},
	{NULL,			.stHWCap = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ""}},
};

/*
	最大通道数目 PoE输出口数目 PoE设备数量 是否支持AI 硬盘位 HDMI输出口数目 HDMI音频数目 AUX输出口数目 是否支持小发 是否支持小音
	是否支持蜂鸣器 是否支持LED指示灯 最大算力卡数目 出厂默认算力卡数目 支持云值守
*/
static W_ST_SWModelCapability g_stSWCapSet[] = {
	{"Dolphin1-A",				.stSWCap = {8, 8, 1, 1, 2, 2, 1, 1, 1, 1, 1, 1, 2, 1, 0}},
	{"Dolphin1-A Pro",			.stSWCap = {8, 8, 1, 1, 2, 2, 1, 1, 1, 1, 1, 1, 2, 2, 0}},
	{"Dolphin1-A-16CH",			.stSWCap = {16,8, 1, 1, 2, 2, 1, 1, 1, 1, 1, 1, 2, 2, 0}},
	{"Dolphin1-A-32CH",			.stSWCap = {32,8, 1, 1, 2, 2, 1, 1, 1, 1, 1, 1, 2, 2, 0}},
	{"Dolphin8P-A",				.stSWCap = {8, 8, 1, 1, 2, 2, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"Dolphin8P-A pro",			.stSWCap = {8, 8, 1, 1, 2, 2, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"U2S-8CHP-W1",				.stSWCap = {8, 8, 1, 0, 2, 2, 0, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"U2S-16CH-W1",				.stSWCap = {16,0, 0, 0, 2, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"U2S-32CH-W1",				.stSWCap = {32,0, 0, 0, 2, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"U1S-8CHP-W2",				.stSWCap = {8, 8, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"Dolphin1-B-8CH",			.stSWCap = {8, 8, 1, 1, 2, 3, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"Dolphin1-B-U2S-8CHP",		.stSWCap = {8, 8, 1, 1, 2, 3, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"Dolphin1-B-16CH",			.stSWCap = {16,8, 1, 1, 2, 3, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"Dolphin1-B-U2S-8CHP-16",	.stSWCap = {16,8, 1, 1, 2, 3, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"Dolphin1-B-U2S-16CH",		.stSWCap = {16,0, 0, 1, 2, 3, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"Dolphin1-B-16CHP",		.stSWCap = {16,16,2, 1, 4, 3, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"Dolphin1-B-U4S-16CHP",	.stSWCap = {16,16,2, 1, 4, 3, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"U4S-16CHP-W2",	        .stSWCap = {16,16,2, 0, 4, 3, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"Dolphin1-B-32CH",			.stSWCap = {32,8, 1, 1, 2, 3, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"Dolphin1-B-U2S-8CHP-32",	.stSWCap = {32,8, 1, 1, 2, 3, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"Dolphin1-B-U4S-32CH",		.stSWCap = {32,0, 0, 1, 4, 3, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"Dolphin1-C",				.stSWCap = {16,8, 1, 1, 1, 1, 1, 2, 0, 0, 1, 1, 0, 0, 1}},
	{"Dolphin1-C Pro",			.stSWCap = {32,8, 1, 1, 1, 1, 1, 2, 0, 0, 1, 1, 0, 0, 1}},
	{"T1",						.stSWCap = {8, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0}},
	{"T3",						.stSWCap = {8, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0}},
	{"P2",						.stSWCap = {8, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
	{"P2-W",					.stSWCap = {8, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
	{"A1",						.stSWCap = {8, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
	{"A1-W",					.stSWCap = {8, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
	{"D6P-C",					.stSWCap = {4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
	{"D6P-C Ver.B",				.stSWCap = {4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
	{"D8P-C",					.stSWCap = {4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
	{"H1P-C",					.stSWCap = {4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
	{"Dolphin1-D-U4S-16CHP",	.stSWCap = {16,0, 0, 1, 4, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"Dolphin1-D-U4S-16CH",		.stSWCap = {16,0, 0, 1, 4, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"Dolphin1-D-U4S-32CH",		.stSWCap = {32,0, 0, 1, 4, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"U2S-16CH-W1-TH",			.stSWCap = {0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0}},
	{"U2S-16CH-W2",				.stSWCap = {16,0, 0, 0, 2, 2, 2, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"U2S-32CH-W2",				.stSWCap = {32,0, 0, 0, 2, 2, 2, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"U4S-16CHP-W3",			.stSWCap = {16,16,2, 0, 4, 2, 2, 1, 1, 1, 1, 1, 0, 0, 0}},
	{"U4S-32CH-W3",				.stSWCap = {32,0, 0, 0, 4, 2, 2, 1, 1, 1, 1, 1, 0, 0, 0}},
	
	{NULL,						.stSWCap = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}}
};

W_ST_HWModelCapability *g_pstHWCapSet = g_stHWCapSet;
W_ST_SWModelCapability *g_pstSWCapSet = g_stSWCapSet;

W_ST_HWModelCapability *W_ConfGetHWCapSet()
{
	return g_stHWCapSet;
}

W_ST_SWModelCapability *W_ConfGetSWCapSet()
{
	return g_stSWCapSet;
}

W_S32 W_ConfMatchHWCap(W_S8 *ps8Model, W_ST_HWCapability *pstHWCap)
{
	W_ST_HWModelCapability *pstHWModelCap = g_stHWCapSet;
	W_BOOL bFound = W_FALSE;

	if (!ps8Model || !pstHWCap) {
		return W_FAIL;
	}

	while (NULL != pstHWModelCap && NULL != pstHWModelCap->ps8Model) {
		if (0 == strcmp(ps8Model, pstHWModelCap->ps8Model)) {
			memcpy(pstHWCap, &pstHWModelCap->stHWCap, sizeof(W_ST_HWCapability));
			pstHWCap->ps8WlanModule = pstHWModelCap->stHWCap.ps8WlanModule;
			bFound = W_TRUE;
			break;
		}
		pstHWModelCap++;
	}

	if (!bFound) {
		memcpy(pstHWCap, &g_stDefHWCap, sizeof(W_ST_HWCapability));
	}

	return W_SUCC;
}

W_S32 W_ConfMatchSWCap(W_S8 *ps8Model, W_ST_SWCapability *pstSWCap)
{
	W_ST_SWModelCapability *pstSWModelCap = g_stSWCapSet;

	if (!ps8Model || !pstSWCap) {
		return W_FAIL;
	}

	while (NULL != pstSWModelCap && NULL != pstSWModelCap->ps8Model) {
		if (0 == strcmp(ps8Model, pstSWModelCap->ps8Model)) {
			memcpy(pstSWCap, &pstSWModelCap->stSWCap, sizeof(W_ST_SWCapability));
			break;
		}
		pstSWModelCap++;
	}
	if(access(OVO_CONF_CHNMAXNUM, F_OK) == 0)
	{
		FILE *file;
    	char line[256];
		int maxChnNum = 0;
		
		file = fopen(OVO_CONF_CHNMAXNUM, "r");
		if (file != NULL)
		{
			while (fgets(line, sizeof(line), file)) {
				W_LOGI("line: %s", line);

				char *key = strtok(line, "=");
				char *value = strtok(NULL, "=");

				if (key != NULL && value != NULL) {
					// Trim leading and trailing spaces
					while (*key == ' ') key++;
					char *end = key + strlen(key) - 1;
					while (end > key && *end == ' ') end--;
					*(end + 1) = '\0';

					while (*value == ' ') value++;
					end = value + strlen(value) - 1;
					while (end > value && *end == ' ') end--;
					*(end + 1) = '\0';

					if (strcmp(key, "ChnMaxNum") == 0) {
						maxChnNum = atoi(value);
						break;
					}	
				}
			}
		}
		if(maxChnNum > 0)
		{
			pstSWCap->s32ChnMaxNum = maxChnNum;
		}
	}
	return W_SUCC;
}

W_S32 W_ConfReadHWCap(W_ST_HWCapability *pstHWCap)
{
	W_S32 s32Val = 0;
	W_S32 s32Ret = 0;
	static W_S8 as8WlanModule[64] = {0};

	if (NULL == pstHWCap) {
		W_LOGE("null pointer\n");
		return W_FAIL;
	}

	char *pConfFile = OVO_CONF_CAPABILITY;
	if(access(pConfFile, F_OK) != 0) {
		W_LOGE("file %s is not exist\n", pConfFile);
		return W_FAIL;
	}

	memset(pstHWCap, 0, sizeof(*pstHWCap));
	/* lenType */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "HW", "lenType", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstHWCap->s32LenType = s32Val;

	/* haveSpeaker */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "HW", "haveSpeaker", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstHWCap->s32HaveSpeaker = s32Val;

	/* haveMic */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "HW", "haveMic", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstHWCap->s32HaveMic = s32Val;

	/* haveWiFi */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "HW", "haveWiFi", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstHWCap->s32HaveWiFi = s32Val;

	/* haveIR */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "HW", "haveIR", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstHWCap->s32HaveIR = s32Val;

	/* havePS */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "HW", "havePS", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstHWCap->s32HavePS = s32Val;

	/* haveLED */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "HW", "haveLED", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstHWCap->s32HaveLED = s32Val;

	/* haveIRCUT */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "HW", "haveIRCUT", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstHWCap->s32HaveIRCUT = s32Val;

	/* haveT01 */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "HW", "haveT01", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstHWCap->s32HaveT01 = s32Val;

	/* haveKeyPower */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "HW", "haveKeyPower", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstHWCap->s32HaveKeyPower = s32Val;

	/* haveLineout */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "HW", "haveLineout", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstHWCap->s32HaveLineout = s32Val;

	/* haveEth */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "HW", "haveEth", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstHWCap->s32HaveEth = s32Val;

	/* wlanModule */
	s32Ret = OVOConfReadStrFromFile(pConfFile, "HW", "wlanModule", as8WlanModule, sizeof(as8WlanModule));
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstHWCap->ps8WlanModule = as8WlanModule;

	/* havePtz */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "HW", "havePtz", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstHWCap->s32HavePTZ = s32Val;

	return W_SUCC;
}

W_S32 W_ConfWriteHWCap(W_ST_HWCapability *pstHWCap)
{
	W_S32 s32Ret = 0;

	if (!pstHWCap) {
		return W_FAIL;
	}

	W_CHAR confStrp[14][64];
	memset(confStrp, 0, sizeof(confStrp));
	OVOStrConfItem strConfTable[] = {
		{
			.key = "lenType",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[0],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "haveSpeaker",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[1],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "haveMic",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[2],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "haveWiFi",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[3],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "haveIR",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[4],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "havePS",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[5],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "haveLED",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[6],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "haveIRCUT",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[7],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "haveT01",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[8],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "haveKeyPower",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[9],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "haveLineout",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[10],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "haveEth",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[11],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "wlanModule",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[12],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "havePtz",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[13],
			.valInt = NULL,
			.valLen = 0,
		},
	};


	OVOStrConfItem *pstConfItem = strConfTable;
	snprintf(confStrp[0], 64, "%d", pstHWCap->s32LenType);
	pstConfItem->valLen = strlen(confStrp[0]);

	pstConfItem++;
	snprintf(confStrp[1], 64, "%d", pstHWCap->s32HaveSpeaker);
	pstConfItem->valLen = strlen(confStrp[1]);

	pstConfItem++;
	snprintf(confStrp[2], 64, "%d", pstHWCap->s32HaveMic);
	pstConfItem->valLen = strlen(confStrp[2]);

	pstConfItem++;
	snprintf(confStrp[3], 64, "%d", pstHWCap->s32HaveWiFi);
	pstConfItem->valLen = strlen(confStrp[3]);

	pstConfItem++;
	snprintf(confStrp[4], 64, "%d", pstHWCap->s32HaveIR);
	pstConfItem->valLen = strlen(confStrp[4]);

	pstConfItem++;
	snprintf(confStrp[5], 64, "%d", pstHWCap->s32HavePS);
	pstConfItem->valLen = strlen(confStrp[5]);

	pstConfItem++;
	snprintf(confStrp[6], 64, "%d", pstHWCap->s32HaveLED);
	pstConfItem->valLen = strlen(confStrp[6]);

	pstConfItem++;
	snprintf(confStrp[7], 64, "%d", pstHWCap->s32HaveIRCUT);
	pstConfItem->valLen = strlen(confStrp[7]);

	pstConfItem++;
	snprintf(confStrp[8], 64, "%d", pstHWCap->s32HaveT01);
	pstConfItem->valLen = strlen(confStrp[8]);

	pstConfItem++;
	snprintf(confStrp[9], 64, "%d", pstHWCap->s32HaveKeyPower);
	pstConfItem->valLen = strlen(confStrp[9]);

	pstConfItem++;
	snprintf(confStrp[10], 64, "%d", pstHWCap->s32HaveLineout);
	pstConfItem->valLen = strlen(confStrp[10]);

	pstConfItem++;
	snprintf(confStrp[11], 64, "%d", pstHWCap->s32HaveEth);
	pstConfItem->valLen = strlen(confStrp[11]);

	pstConfItem++;
	snprintf(confStrp[12], 64, "%s", pstHWCap->ps8WlanModule);
	pstConfItem->valLen = strlen(confStrp[12]);

	pstConfItem++;
	snprintf(confStrp[13], 64, "%d", pstHWCap->s32HavePTZ);
	pstConfItem->valLen = strlen(confStrp[13]);

	char *capConfFile = OVO_CONF_CAPABILITY;
	if(access(capConfFile, F_OK) != 0) {
		W_LOGE("file %s is not exist\n", capConfFile);
		return W_FAIL;
	}

	s32Ret = OVOConfWriteSetToFile(capConfFile, "HW", strConfTable, sizeof(strConfTable)/sizeof(strConfTable[0]));
	if (0 == s32Ret) {
		s32Ret = W_SUCC;
	} else {
		s32Ret = W_FAIL;
	}

	return s32Ret;
}

W_S32 W_ConfReadSWCap(W_ST_SWCapability *pstSWCap)
{
	W_S32 s32Val = 0;
	W_S32 s32Ret = 0;

	if (NULL == pstSWCap) {
		W_LOGE("null pointer\n");
		return W_FAIL;
	}

	char *pConfFile = OVO_CONF_CAPABILITY;
	if(access(pConfFile, F_OK) != 0) {
		W_LOGE("file %s is not exist\n", pConfFile);
		return W_FAIL;
	}

	memset(pstSWCap, 0, sizeof(*pstSWCap));
	/* chnMaxNum */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "SW", "chnMaxNum", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstSWCap->s32ChnMaxNum = s32Val;

	/* poeOutNum */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "SW", "poeOutNum", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstSWCap->s32PoEOutNum = s32Val;

	/* poeDevNum */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "SW", "poeDevNum", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstSWCap->s32PoEDevNum = s32Val;

	/* supportAI */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "SW", "supportAI", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstSWCap->s32SupportAI = s32Val;

	/* diskCount */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "SW", "diskCount", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstSWCap->s32DiskCount = s32Val;

	/* hdmiOutNum */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "SW", "hdmiOutNum", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstSWCap->s32HdmiOutNum = s32Val;

	/* hdmiAudioNum */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "SW", "hdmiAudioNum", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstSWCap->s32HdmiAudioNum = s32Val;

	/* auxOutNum */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "SW", "auxOutNum", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstSWCap->s32AuxOutNum = s32Val;

	/* supportXiaoFa */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "SW", "supportXiaoFa", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstSWCap->s32SupportXiaoFa = s32Val;

	/* supportXiaoYin */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "SW", "supportXiaoYin", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstSWCap->s32SupportXiaoYin = s32Val;

	/* supportBeep */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "SW", "supportBeep", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstSWCap->s32SupportBeep = s32Val;

	/* supportLed */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "SW", "supportLed", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstSWCap->s32SupportLed = s32Val;

	/* NPUCardMaxNum */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "SW", "NPUCardMaxNum", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstSWCap->s32NPUCardMaxNum = s32Val;

	/* NPUCardDefNum */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "SW", "NPUCardDefNum", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstSWCap->s32NPUCardDefNum = s32Val;

	/* supportYZS */
	s32Ret = OVOConfReadIntFromFile(pConfFile, "SW", "supportYZS", &s32Val);
	if (OVO_CONF_OK != s32Ret) {
		return W_FAIL;
	}
	pstSWCap->s32SupportYZS = s32Val;

	return W_SUCC;
}

W_S32 W_ConfWriteSWCap(W_ST_SWCapability *pstSWCap)
{
	W_S32 s32Ret = 0;

	if (!pstSWCap) {
		return W_FAIL;
	}

	W_CHAR confStrp[15][64];
	memset(confStrp, 0, sizeof(confStrp));
	OVOStrConfItem strConfTable[] = {
		{
			.key = "chnMaxNum",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[0],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "poeOutNum",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[1],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "supportAI",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[2],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "diskCount",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[3],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "hdmiOutNum",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[4],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "hdmiAudioNum",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[5],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "auxOutNum",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[6],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "supportXiaoFa",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[7],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "supportXiaoYin",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[8],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "supportBeep",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[9],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "supportLed",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[10],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "NPUCardMaxNum",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[11],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "NPUCardDefNum",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[12],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "poeDevNum",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[13],
			.valInt = NULL,
			.valLen = 0,
		},
		{
			.key = "supportYZS",
			.split = OVO_CONF_DEF_SPLIT,
			.equ = OVO_CONF_DEF_EQU,
			.valType = OVO_CONF_VAL_TYPE_STR,
			.valStr = confStrp[14],
			.valInt = NULL,
			.valLen = 0,
		},
	};

	OVOStrConfItem *pstConfItem = strConfTable;
	snprintf(confStrp[0], 64, "%d", pstSWCap->s32ChnMaxNum);
	pstConfItem->valLen = strlen(confStrp[0]);

	pstConfItem++;
	snprintf(confStrp[1], 64, "%d", pstSWCap->s32PoEOutNum);
	pstConfItem->valLen = strlen(confStrp[1]);

	pstConfItem++;
	snprintf(confStrp[2], 64, "%d", pstSWCap->s32SupportAI);
	pstConfItem->valLen = strlen(confStrp[2]);

	pstConfItem++;
	snprintf(confStrp[3], 64, "%d", pstSWCap->s32DiskCount);
	pstConfItem->valLen = strlen(confStrp[3]);

	pstConfItem++;
	snprintf(confStrp[4], 64, "%d", pstSWCap->s32HdmiOutNum);
	pstConfItem->valLen = strlen(confStrp[4]);

	pstConfItem++;
	snprintf(confStrp[5], 64, "%d", pstSWCap->s32HdmiAudioNum);
	pstConfItem->valLen = strlen(confStrp[5]);

	pstConfItem++;
	snprintf(confStrp[6], 64, "%d", pstSWCap->s32AuxOutNum);
	pstConfItem->valLen = strlen(confStrp[6]);

	pstConfItem++;
	snprintf(confStrp[7], 64, "%d", pstSWCap->s32SupportXiaoFa);
	pstConfItem->valLen = strlen(confStrp[7]);

	pstConfItem++;
	snprintf(confStrp[8], 64, "%d", pstSWCap->s32SupportXiaoYin);
	pstConfItem->valLen = strlen(confStrp[8]);

	pstConfItem++;
	snprintf(confStrp[9], 64, "%d", pstSWCap->s32SupportBeep);
	pstConfItem->valLen = strlen(confStrp[9]);

	pstConfItem++;
	snprintf(confStrp[10], 64, "%d", pstSWCap->s32SupportLed);
	pstConfItem->valLen = strlen(confStrp[10]);

	pstConfItem++;
	snprintf(confStrp[11], 64, "%d", pstSWCap->s32NPUCardMaxNum);
	pstConfItem->valLen = strlen(confStrp[11]);

	pstConfItem++;
	snprintf(confStrp[12], 64, "%d", pstSWCap->s32NPUCardDefNum);
	pstConfItem->valLen = strlen(confStrp[12]);

	pstConfItem++;
	snprintf(confStrp[13], 64, "%d", pstSWCap->s32PoEDevNum);
	pstConfItem->valLen = strlen(confStrp[13]);

	pstConfItem++;
	snprintf(confStrp[14], 64, "%d", pstSWCap->s32SupportYZS);
	pstConfItem->valLen = strlen(confStrp[14]);


	char *capConfFile = OVO_CONF_CAPABILITY;
	if(access(capConfFile, F_OK) != 0) {
		W_LOGE("file %s is not exist\n", capConfFile);
		return W_FAIL;
	}

	s32Ret = OVOConfWriteSetToFile(capConfFile, "SW", strConfTable, sizeof(strConfTable)/sizeof(strConfTable[0]));
	if (0 == s32Ret) {
		s32Ret = W_SUCC;
	} else {
		s32Ret = W_FAIL;
	}

	return s32Ret;
}
