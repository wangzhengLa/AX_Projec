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

PAPP_RELEASE_PATH = $(DESTDIR)
PLIB_RELEASE_LIBS_PATH = $(RELEASE_LIB)
PLIB_RELEASE_INC_PATH = $(RELEASE_INC)
PLIB_COMMON_INC_PATH = $(COMMON_INC)

#关闭一些编译警告（不会报错，只是不提示）
COMMFLAGS += -Wno-format-truncation -Wno-format-overflow -Wno-stringop-truncation -Wno-stringop-overflow
#去这个目录找 .h 头文件
COMMFLAGS += -I$(PLIB_RELEASE_INC_PATH)
# 公共工具、基础组件的头文件
COMMFLAGS += -I$(PLIB_COMMON_INC_PATH)
#循环把 PAPP_INCPATH 里的所有路径，都加到头文件搜索目录
COMMFLAGS += $(foreach inc,$(PAPP_INCPATH),-I$(inc))
ifneq ($(THIRDPARTY_INC_PATH),)
COMMFLAGS  += $(foreach inc,$(THIRDPARTY_INC_PATH),-I$(inc))
endif

CFLAGS += $(COMMFLAGS)
CXXFLAGS += $(CFLAGS)

ifneq ($(PAPP_FILTER_CXXFLAGS), )
TMP_CXXFLAGS = $(filter-out $(PAPP_FILTER_CXXFLAGS),$(CXXFLAGS))
CXXFLAGS := $(TMP_CXXFLAGS)
endif

SRCS = $(foreach src,$(PAPP_SRCPATH), $(wildcard $(src)/*.c))
ifneq ($(PAPP_FILTER_SRC), )
TMP_SRCS = $(filter-out $(PAPP_FILTER_SRC),$(SRCS))
SRCS := $(TMP_SRCS)
endif

COBJS := $(SRCS:%.c=%.o)
OBJS := $(COBJS)

CPPSRCS = $(foreach src,$(PAPP_SRCPATH), $(wildcard $(src)/*.cpp))
ifneq ($(PAPP_FILTER_SRC), )
TMP_CPPSRCS = $(filter-out $(PAPP_FILTER_SRC),$(CPPSRCS))
CPPSRCS := $(TMP_CPPSRCS)
endif
CPPOBJS := $(CPPSRCS:%.cpp=%.o)

OBJS += $(foreach obj,$(CPPOBJS),$(obj))

LDFLAGS += $(foreach lib,$(PLIBS),-l$(lib))
LDFLAGS += $(foreach lib,$(PLIB_RELEASE_LIBS_PATH),-L$(lib))
ifneq ($(THIRDPARTY_LIB_PATH),)
LDFLAGS += $(foreach lib,$(THIRDPARTY_LIB_PATH),-L$(lib))
endif

PAPP_TARGET := $(TARGET)

PAPPINSTALL := $(INSTALL) -m 775

$(PAPP_TARGET) : $(OBJS)
ifneq ($(CPPOBJS), )
	$(CXX) $(OBJS) -o $(PAPP_TARGET) $(LDFLAGS) $(CXXFLAGS)
else ifneq ($(COBJS), )
	$(CC) $(OBJS) -o $(PAPP_TARGET) $(LDFLAGS) $(CFLAGS)
endif
	$(STRIP) $(PAPP_TARGET)


all: $(PAPP_TARGET)
	
install:
	$(PAPPINSTALL) $(PAPP_TARGET) $(PAPP_RELEASE_PATH)/$(PAPP_TARGET)


$(COBJS):%o:%c
	$(CC) -c -o $@ $(CFLAGS) $<

$(CPPOBJS):%o:%cpp
	$(CXX) -c -o $@ $(CXXFLAGS) $<

  
uninstall:
	$(RM) $(PAPP_RELEASE_PATH)/$(PAPP_TARGET)

clean: cleanobjs cleanapp uninstall
  
cleanapp:
	$(RM) $(PAPP_TARGET)

cleanobjs:
	$(RM) $(OBJS)
