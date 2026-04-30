#ifeq ($(SET_ENV), )
 #    SET_ENV:=../../setenv
  #   include $(SET_ENV)
#endif
LOCAL_PATH        := $(shell pwd)
HOME_PATH         := $(abspath $(LOCAL_PATH)/../..)
include $(HOME_PATH)/w_ipc_stream_server_ssc375/lib/plib.mk
#PLIB_RELEASE_PATH=$(HOME_PATH)/demo/w_ipc_stream_server_ssc375/lib

all:  build_each
clean: clean_each
.PHONY : build_each clean_each

clean_each:
	@for i in `echo $(PLIBS)`; do \
		$(MAKE) -C $$i clean || exit 1; \
	done
	
build_each: clean_each
	@for i in `echo $(PLIBS)`; do \
	$(MAKE) -C $$i all || exit 1; \
	done
