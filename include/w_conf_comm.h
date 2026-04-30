#ifndef _W_CONF_COMM_H_
#define _W_CONF_COMM_H_

#ifdef __cplusplus
extern "C" {
#endif


/* 网络配置字段 */
#define NETWORKING_CONF_FILE "/conf/app/networking.conf"
#define NETWORK_SEG_ETH  		"[ETH]"
#define NETWORK_SEG_WLAN 		"[WLAN]"
#define NETWORK_KEY_INTERFACE 	"interface"
#define NETWORK_KEY_CONNTYPE  	"conntype"
#define NETWORK_KEY_IPADDR    	"ipaddr"
#define NETWORK_KEY_NETMASK   	"netmask"
#define NETWORK_KEY_GATEWAY   	"gateway"
#define NETWORK_KEY_DNS1   		"dns1"
#define NETWORK_KEY_DNS2   		"dns2"
#define NETWORK_VAL_STRLEN 32

enum {
	NETWORK_IDX_INTERFACE = 0,
	NETWORK_IDX_CONNTYPE,
	NETWORK_IDX_IPADDR,
	NETWORK_IDX_NETMASK,
	NETWORK_IDX_GATEWAY,
	NETWORK_IDX_DNS1,
	NETWORK_IDX_DNS2,
	NETWORK_IDX_MAX,
};

/* 时间配置字段 */
#define TIME_CONF_FILE "/conf/app/time.conf"
#define TIME_SEG  			"[TIME]"
#define TIME_KEY_TZ  		"timezone"
#define TIME_KEY_NTPSRV		"ntpserver"
#define TIME_KET_TIME  		"time"
/* 时间配置默认值 */
#define DEF_TIME_TZ			"CST-8"
#define DEF_TIME_NTPSRV		"cn.ntp.org.cn"
#define DEF_TIME_TIME		"1970-01-01 00:08:00"

/* 视频流配置字段 */

/* 图像配置字段 */

/* 万店掌服务器配置文件 */
#define WDZSVR_CONF_FILE "/conf/app/wdzserver.conf"

/* 万店掌MMS配置文件 */
#define WDZ_MMS_CONF_FILE "/conf/app/wdzmms.conf"
#define WDZ_MMS_SEG					"[MMS]"
#define WDZ_MMS_KEY_MMS_ADDR 		"mms_addr"
#define WDZ_MMS_KEY_MMS_PTOKEN 		"ptoken"
/* 万店掌服务器配置字段 */
#define WDZSVR_SEG_REDIRECT 		"[REDIRECT]"
#define WDZSVR_SEG_REDIRECT_TEST 	"[REDIRECT_TEST]"
#define WDZSVR_KEY_IP 				"ip"
#define WDZSVR_KEY_PORT				"port"
#define WDZSVR_KEY_REGISTURL		"registurl"
#define WDZSVR_SEG_OSS               "[OSS]"
#define WDZSVR_KEY_ALGOSTATUSURL     "algostatusurl"

#define WDZWEB_CONF_FILE         "/conf/app/webserver.conf"
#define WDZWEB_SEG_DEVICE_INFO   "[deviceInfo]"
#define WDZWEB_KEY_DEVICENAME    "deviceName"
#define WDZWEB_KEY_ISAPPLYOSD    "isApplyOSD"
#define WDZWEB_SEG_ACCOUNT       "[account]"
#define WDZWEB_KEY_USER          "userName"
#define WDZWEB_KEY_PASSWORD      "password"

#define STREAM_CONF_FILE  "/conf/app/stream_server.conf"
#define STREAM_SEG_STREAMZ  	"[stream0]"
#define STREAM_SEG_STREAMX 		"[stream2]"	
#define STREAM_SEG_IMG			"[img]"
#define STREAM_SEG_AUDIO		"[audio]"
#define STREAM_SEG_RTSP			"[rtsp]"
#define STREAM_SEG_FLV			"[flv]"
#define STREAM_SEG_FACE			"[face]"
#define STREAM_SEG_FACE_CUSTOM	"[face_custom]"

#define STREAM_KEY_ENCTYPE  	"enctype"
#define STREAM_KEY_WIDTH		"width"
#define STREAM_KEY_HEIGHT		"height"
#define STREAM_KEY_FPS			"fps"
#define STREAM_KEY_GOP			"gop"
#define STREAM_KEY_BITRATE		"bitrate"
#define STREAM_KEY_BITRATECONTROL "bitratecontrol"
#define STREAM_KEY_H264PROFILE	"h264profile"
#define STREAM_KEY_H264MAXQP	"h264maxqp"
#define STREAM_KEY_H264MINQP	"h264minqp"

#define IMG_KEY_BRIGHTNESS		"brightness"
#define IMG_KEY_LUMINCPS		"lumincps"
#define IMG_KEY_CONTRAST		"contrast"	
#define IMG_KEY_SHARPNESS		"sharpness"	
#define IMG_KEY_SATURATION		"saturation"	
#define IMG_KEY_DAYNIGHTMOD		"daynightmode"	
#define IMG_KEY_WDR				"WDR"
#define IMG_KEY_FLIP			"flip"
#define IMG_KEY_MIRROR			"mirror"

#define AUDIO_KEY_ENCTYPE 		"enctype"
#define AUDIO_KEY_SAMPLERATE	"samplerate"
#define AUDIO_KEY_INPUTVOLUME	"inputvolume"
#define AUDIO_KEY_OUTPUTVOLUME 	"outputvolume"
#define AUDIO_KEY_INPUTMUTEON 	"inputmuteon"
#define AUDIO_KEY_OUTPUTMUTEION "outputmuteon"

#define RTSP_KEY_RTSPLISTENPORT "rtsplistenport"
#define RTSP_KEY_RTSPMAXCONN 	"rtspmaxconn"

#define FLV_KEY_FLVLISTENPORT 	"flvlistenport"
#define FLV_KEY_FLVMAXCONN 		"flvmaxconn"

#define FACE_KEY_SENSITIVITY 	"detectsensitivity"
#define FACE_KEY_STRENGTH 		"strength"
#define FACE_KEY_DETECTTYPE 	"detecttype"
#define FACE_KEY_DETECTSIZE 	"detectsize"
#define FACE_KEY_SNAPMODE 		"snapmode"
#define FACE_KEY_SNAPFSPS 		"snapfps"
#define FACE_KEY_DETECTAREAX 	"detectareax"
#define FACE_KEY_DETECTAREAY 	"detectareay"
#define FACE_KEY_DETECTWIDTH 	"detectwidth"
#define FACE_KEY_DETECTHEIGHT 	"detectheight"
#define FACE_KEY_YAWOFFSET 		"yawoffset"
#define FACE_KEY_TILTOFFSET 	"tiltoffset"
#define FACE_KEY_PITCHOFFSET 	"pitchoffset"
#define FACE_KEY_SKIPFRAME 		"skipframe"
#define FACE_KEY_FACEURL 		"facepostbaseurl"

#define FACE_CUSTOM_KEY_ENABLE 		"enbale"
#define FACE_CUSTOM_KEY_PROTOCOL 	"protocol"
#define FACE_CUSTOM_KEY_URL 		"url"

#define STREAM_KEY_RATIO 	    "ratio"
#define STREAM_KEY_TYPE 	    "type"
#define STREAM_KEY_QUALITY	    "quality"
#define STREAM_KEY_FPS 	    	"fps"
#define STREAM_KEY_MAX 		    "max"
#define STREAM_KEY_COMPLEX 	    "complex"
#define STREAM_KEY_INTERVAL     "interval"

#define AUDIO_KEY_SF			"sf"
#define AUDIO_KEY_CODEVOLUME	"codeVolume"
#define AUDIO_KEY_FORMAT		"format"
#define AUDIO_KEY_DECODEVOLUME	"decodeVolume"



#define OVO_CONF_DEVINFO_MTD	"/dev/mtd8"

#ifdef _PLATFORM_ssr931g
	#undef OVO_CONF_DEVINFO_MTD
	#define OVO_CONF_DEVINFO_MTD    "/dev/mtd6"
#else /*_PLATFORM_ssr931g */

#ifdef _PLATFORM_rv1109
	#undef OVO_CONF_DEVINFO_MTD
	#define OVO_CONF_DEVINFO_MTD	"/dev/mtd7"
#else /*_PLATFORM_rv1109*/

#ifdef _PLATFORM_rk356x
	#undef OVO_CONF_DEVINFO_MTD
	#define OVO_CONF_DEVINFO_MTD	"/dev/mmcblk0p7"
#else /*_PLATFORM_rk356x*/

#ifdef _PLATFORM_ssr621q
	#undef OVO_CONF_DEVINFO_MTD
	#define OVO_CONF_DEVINFO_MTD	"/dev/mtd13"
#else /*_PLATFORM_ssr621q*/

#ifdef _PLATFORM_rk3588
	#undef OVO_CONF_DEVINFO_MTD
	#define OVO_CONF_DEVINFO_MTD	"/dev/mmcblk0p7"
#else /*_PLATFORM_rk3588*/

#ifdef _PLATFORM_rk3576
	#undef OVO_CONF_DEVINFO_MTD
	#define OVO_CONF_DEVINFO_MTD	"/dev/mmcblk0p7"
#else /*_PLATFORM_rk3576*/

#ifdef _PLATFORM_ssc375
	#undef OVO_CONF_DEVINFO_MTD
	#define OVO_CONF_DEVINFO_MTD	"/dev/mtd4"
#else /*_PLATFORM_ssc375*/

#ifdef _PLATFORM_bm1688
	#undef OVO_CONF_DEVINFO_MTD
	#define OVO_CONF_DEVINFO_MTD	"/dev/mmcblk0p2"
#else /*_PLATFORM_bm1688*/

#if (defined _MODEL_) && (defined _MODEL_FR5) && (_MODEL_==_MODEL_FR5)
	#undef OVO_CONF_DEVINFO_MTD
	#define OVO_CONF_DEVINFO_MTD	"/dev/mtd9"
#elif (defined _MODEL_) && (defined _MODEL_C1) && (_MODEL_==_MODEL_C1)
	#undef OVO_CONF_DEVINFO_MTD
	#define OVO_CONF_DEVINFO_MTD	"/dev/mtd6"
#endif

#endif /*_PLATFORM_bm1688*/
#endif /*_PLATFORM_ssc375*/
#endif /*_PLATFORM_rk3576*/
#endif /*_PLATFORM_rk3588*/
#endif /*_PLATFORM_ssr621q*/
#endif /*_PLATFORM_rk356x*/
#endif /*_PLATFORM_rv1109*/
#endif /*_PLATFORM_ssr931g*/

#define OVO_MTD_WRSZ_4K (4096)

#define OVO_CONF_DEVINFO_OFFSET_START		0
#define OVO_CONF_DEVINFO_OFFSET_INTERVAL	2048
#define OVO_CONF_DEVINFO_SEG_SIZE			((OVO_CONF_DEVINFO_OFFSET_INTERVAL) - (sizeof(W_U32)))	
#define OVO_CONF_DEVINFO_OFFSET_DEVICE 		OVO_CONF_DEVINFO_OFFSET_START
#define OVO_CONF_DEVINFO_OFFSET_NETWORK		((OVO_CONF_DEVINFO_OFFSET_DEVICE) + (OVO_CONF_DEVINFO_OFFSET_INTERVAL))
#define OVO_CONF_DEVINFO_SEG_DEVICE 		"[DEVICE]"
#define OVO_CONF_DEVINFO_SEG_NETWORK		"[NETWORK]"


#define DEVINFO_DEVICE_MODEL 				"Model"
#define DEVINFO_DEVICE_HWVER 				"HardwareVersion"
#define DEVINFO_DEVICE_MANUC 				"Manufacturer"
#define DEVINFO_DEVICE_SN 					"SN"
#define DEVINFO_DEVICE_PCS 					"PCS"
#define DEVINFO_DEVICE_DTBID 				"DTB_ID"
#define DEVINFO_DEVICE_MDATE 				"DateOfManufacture"
#define DEVINFO_NETWORK_ETH_MAC 			"ETH_MAC"
#define DEVINFO_NETWORK_WLAN_MAC 			"WLAN_MAC"

#define OVO_CONF_MTDBLOCK	"/dev/mtdblock6"
#define OVO_CONF_SYSTEM_PATH	"/system/defconf"
#define OVO_CONF_ROOT_PATH	"/conf"
#define OVO_CONF_APP_PATH	"/conf/app"
#define OVO_CONF_ETC_PATH	"/conf/etc"
#define OVO_CONF_ETC_LOCALTIME	"/conf/etc/localtime"
#define OVO_CONF_ETC_RESOLV		"/conf/etc/resolv.conf"

#define OVO_CONF_CAPABILITY		"/opt/capability.conf"
#define OVO_CONF_CHNMAXNUM      "/conf/app/chnmaxnum.conf"

#ifdef __cplusplus
}
#endif

#endif
