TARGET := sc4336p_ipc
LOCAL_PATH        := $(shell pwd)
HOME_PATH         := $(abspath $(LOCAL_PATH)/../..)

#please redefine the source code path if your source is not under current directory
PAPP_SRCROOT := $(realpath $(dir $(firstword $(MAKEFILE_LIST))))
PAPP_SRCPATH := $(PAPP_SRCROOT)
PAPP_SRCPATH += $(PAPP_SRCROOT)/osd
PAPP_SRCPATH += $(PAPP_SRCROOT)/comm
PAPP_SRCPATH += $(PAPP_SRCROOT)/rtsp
#/home/wz/AX/demo/AX615_SDK_V2.0.0_P1_20260210180119_NO19/third-party/live/out/arm/uclibc/include/BasicUsageEnvironment

PAPP_INCPATH := $(PAPP_SRCROOT)
PAPP_INCPATH += $(PAPP_SRCROOT)/include
PAPP_INCPATH += $(HOME_PATH)/../third-party/live/out/arm/uclibc/include/liveMedia
PAPP_INCPATH += $(HOME_PATH)/../third-party/live/out/arm/uclibc/include/UsageEnvironment
PAPP_INCPATH += $(HOME_PATH)/../third-party/live/out/arm/uclibc/include/groupsock
PAPP_INCPATH += $(HOME_PATH)/../third-party/live/out/arm/uclibc/include/BasicUsageEnvironment
PAPP_INCPATH += $(HOME_PATH)/../third-party/openssl/arm/include
PAPP_INCPATH += $(PAPP_SRCROOT)/osd
PAPP_INCPATH += $(PAPP_SRCROOT)/comm
PAPP_INCPATH += $(PAPP_SRCROOT)/rtsp
PAPP_INCPATH += $(PAPP_SRCROOT)/freetype

THIRDPARTY_INC_PATH += $(DEP_INC_PATH)
THIRDPARTY_LIB_PATH += $(DEP_LIB_PATH)


CFLAGS += -std=c++11
LDFLAGS += -Wl,--gc-sections
MY_LIB_DIR := $(HOME_PATH)/demo/sc4336p_ipc/lib


# --- 自研业务库 (改为静态) ---
LDFLAGS += $(MY_LIB_DIR)/libw_msg_ipc.a
LDFLAGS += $(MY_LIB_DIR)/libw_msg.a
LDFLAGS += $(MY_LIB_DIR)/libw_dev.a
LDFLAGS += $(MY_LIB_DIR)/libw_conf.a
LDFLAGS += $(MY_LIB_DIR)/libw_log.a
LDFLAGS += $(MY_LIB_DIR)/libw_thread.a
LDFLAGS += $(MY_LIB_DIR)/libw_net.a
LDFLAGS += $(MY_LIB_DIR)/libw_nand.a
LDFLAGS += $(MY_LIB_DIR)/libw_sys.a
LDFLAGS += $(MY_LIB_DIR)/libw_queue.a
LDFLAGS += $(MY_LIB_DIR)/libiniparser.a
LDFLAGS += $(MY_LIB_DIR)/libw_iniparser.a


# --- Live555 RTSP 库 (改为静态) ---
LDFLAGS += $(MY_LIB_DIR)/libliveMedia.a
LDFLAGS += $(MY_LIB_DIR)/libgroupsock.a
LDFLAGS += $(MY_LIB_DIR)/libBasicUsageEnvironment.a
LDFLAGS += $(MY_LIB_DIR)/libUsageEnvironment.a

# --- 爱芯 SDK 核心库 (改为静态) ---
LDFLAGS += $(MY_LIB_DIR)/libax_nt_ctrl.a
LDFLAGS += $(MY_LIB_DIR)/libax_nt_stream.a
LDFLAGS += $(MY_LIB_DIR)/libax_venc.a
LDFLAGS += $(MY_LIB_DIR)/libax_ivps.a
LDFLAGS += $(MY_LIB_DIR)/libax_ives.a
LDFLAGS += $(MY_LIB_DIR)/libax_mipi.a
LDFLAGS += $(MY_LIB_DIR)/libax_audio.a
LDFLAGS += $(MY_LIB_DIR)/libax_audio_3a.a
LDFLAGS += $(MY_LIB_DIR)/libax_proton.a # 如果没有 .a，这个可能必须是 .so
LDFLAGS += $(MY_LIB_DIR)/libax_engine_tiny.a
LDFLAGS += $(MY_LIB_DIR)/libax_engine.a
LDFLAGS += $(MY_LIB_DIR)/libax_autokit.a
LDFLAGS += $(MY_LIB_DIR)/libax_interpreter.a
LDFLAGS += $(MY_LIB_DIR)/libax_ae.a
LDFLAGS += $(MY_LIB_DIR)/libax_awb.a
LDFLAGS += $(MY_LIB_DIR)/libax_af.a


LDFLAGS += $(MY_LIB_DIR)/libax_sys.a


# --- 第三方库 ---
LDFLAGS += $(MY_LIB_DIR)/libfreetype.a
LDFLAGS += $(MY_LIB_DIR)/libtinyalsa.a
LDFLAGS += $(MY_LIB_DIR)/libsamplerate.a
LDFLAGS += $(MY_LIB_DIR)/libax_gzipd.a

LDFLAGS += $(MY_LIB_DIR)/libsns_sc4336p.a
LDFLAGS += -lpthread -lm -ldl -lrt -lstdc++

#define the build time
BUILD_TIME = "\"Build $(shell date "+%Y-%m-%d %H:%M:%S")\""
CFLAGS += -DBUILD_INFO=$(BUILD_TIME)

include $(HOME_PATH)/demo/sc4336p_ipc/papp.mk