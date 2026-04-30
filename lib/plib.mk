CROSS = arm-rel-linux-uclibcgnueabihf-
ifeq ($(USING_CXX), yes)
CC 				:= $(CROSS)g++
AR 				:= $(CROSS)ar
LD    			:= $(CROSS)g++
CXX    			:= $(CROSS)g++
STRIP			:= $(CROSS)strip
else
CC 				:= $(CROSS)gcc
AR 				:= $(CROSS)ar
LD    			:= $(CROSS)gcc
CXX    			:= $(CROSS)g++
STRIP			:= $(CROSS)strip
endif
INSTALL 		:= install -D
RM				:= rm

PLIB_RELEASE_LIBS_PATH = $(DESTDIR)
PLIB_RELEASE_INC_PATH = $(RELEASE_INC)
PLIB_COMMON_INC_PATH = $(COMMON_INC)
# 修改点 1: 增加判断，防止空路径
ifneq ($(strip $(PLIB_COMMON_INC_PATH)),)
CFLAGS += -I$(PLIB_COMMON_INC_PATH)
endif

# 修改点 2: 增加判断，防止空路径
CFLAGS += $(foreach inc,$(PLIB_INCPATH), -I$(inc))
CFLAGS += $(foreach inc,$(PLIB_EXTERN_INCPATH), -I$(inc))

# 修改点 3: 增加判断，防止空路径
ifneq ($(strip $(PLIB_RELEASE_INC_PATH)),)
CFLAGS += -I$(PLIB_RELEASE_INC_PATH)
endif

CFLAGS += -Wall -O2 -Werror -Wno-format-truncation -Wno-format-overflow -Wno-stringop-truncation -Wno-stringop-overflow
CFLAGS += $(PLIB_CFLAGS)
#CFLAGS += -I$(PLIB_COMMON_INC_PATH)
#CFLAGS += $(foreach inc,$(PLIB_INCPATH),-I$(inc))
#CFLAGS += $(foreach inc,$(PLIB_EXTERN_INCPATH),-I$(inc))
#CFLAGS += -I$(PLIB_RELEASE_INC_PATH)


SRCS = $(foreach src,$(PLIB_SRCPATH), $(wildcard $(src)/*.c))
COBJS := $(SRCS:%.c=%.o)
OBJS := $(SRCS:%.c=%.o)

CPPSRCS = $(foreach src,$(PLIB_SRCPATH), $(wildcard $(src)/*.cpp))
CPPOBJS := $(CPPSRCS:%.cpp=%.o)

OBJS += $(foreach obj,$(CPPOBJS),$(obj))

ARC_TARGET := lib$(PLIB_TARGET).a
SO_TARGET  := lib$(PLIB_TARGET).so

PLIBINSTALL := $(INSTALL) -m 644

ifneq ($(SO_TARGET),)
  LDFLAGS += -shared
  CFLAGS += -fpic
endif

$(COBJS):%o:%c
	$(CC) -c -o $@ $(CFLAGS) $<

$(CPPOBJS):%o:%cpp
	$(CXX) -c -o $@ $(CFLAGS) $<

ifeq ($(TARGET_INC),)
INCFILES = $(foreach inc,$(PLIB_INCPATH), $(wildcard $(inc)/*.h))
else
INCFILES = $(TARGET_INC)
endif

ifneq ($(strip $(ARC_TARGET)),)
  all: $(ARC_TARGET)

  install: install_arc install_inc

  install_arc: $(ARC_TARGET)
	$(PLIBINSTALL) $(ARC_TARGET) $(PLIB_RELEASE_LIBS_PATH)/$(ARC_TARGET)

  $(ARC_TARGET) : $(OBJS)
	test -z $(PLIB_EXTRACT_PATH) || test ! -d $(PLIB_EXTRACT_PATH) || $(RM) -r $(PLIB_EXTRACT_PATH)
	@for extern_lib_name in $(PLIB_EXTERN_STATICLIB); \
	do \
		mkdir -p $(PLIB_EXTRACT_PATH) || exit 1; cd $(PLIB_EXTRACT_PATH); $(AR) -x $$extern_lib_name; cd -;\
	done

	@if [ ! -d "${PLIB_EXTRACT_PATH}" ]; \
	then \
		$(AR) crus $(ARC_TARGET) $(OBJS);\
	else \
		$(AR) crus $(ARC_TARGET) $(PLIB_EXTRACT_PATH)/*.o $(OBJS);\
	fi
	test -z $(PLIB_EXTRACT_PATH) || test ! -d $(PLIB_EXTRACT_PATH) || $(RM) -r $(PLIB_EXTRACT_PATH)

  uninstall: uninstallarc uninstall_inc

  uninstallarc:
	$(RM) $(PLIB_RELEASE_LIBS_PATH)/$(ARC_TARGET)

  clean: cleanarc cleanobjs uninstall

  cleanarc:
	$(RM) $(ARC_TARGET)

endif

ifneq ($(strip $(SO_TARGET)),)

  all: $(SO_TARGET)

  install: install_so install_inc

  install_so: $(SO_TARGET)
	$(PLIBINSTALL) $(SO_TARGET) $(PLIB_RELEASE_LIBS_PATH)/$(SO_TARGET)

  $(SO_TARGET) : $(OBJS)
	$(LD) $(OBJS) -o $(SO_TARGET) $(LDFLAGS)

  uninstall: uninstallso uninstall_inc

  uninstallso:
	$(RM) $(PLIB_RELEASE_LIBS_PATH)/$(SO_TARGET)

  clean: cleanso cleanobjs uninstall

  cleanso:
	$(RM) $(SO_TARGET)
endif

install_inc:
	$(foreach file, $(INCFILES), $(PLIBINSTALL) $(file) $(PLIB_RELEASE_INC_PATH)/$(notdir $(file)) ;)

uninstall_inc:
	$(foreach file, $(INCFILES), $(RM) $(PLIB_RELEASE_INC_PATH)/$(notdir $(file)) ;)

cleanobjs:
	$(RM) $(OBJS)
