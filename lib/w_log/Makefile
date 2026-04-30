# --- 基础配置 ---
CC = arm-rel-linux-uclibcgnueabihf-gcc
# 注意：这里需要指定 C++ 编译器，否则可能会用系统的 g++
CXX = arm-rel-linux-uclibcgnueabihf-g++

# 编译选项 (C 和 C++ 共用)
# 确保这里包含了 -I../../include
CFLAGS = -Wall -Wextra -g -I../../include -pthread -D_GNU_SOURCE -fPIC
# C++ 编译选项，继承 CFLAGS
CXXFLAGS = $(CFLAGS)

AR = arm-rel-linux-uclibcgnueabihf-ar
ARFLAGS = rcs

# --- 文件定义 ---
LIB_NAME_BASE = libw_log
# 源文件列表
SRCS_C = w_log.c
SRCS_CXX = w_log_extra.cpp
OBJS = $(SRCS_C:.c=.o) $(SRCS_CXX:.cpp=.o)

# --- 定义目标 ---
STATIC_LIB = $(LIB_NAME_BASE).a
SHARED_LIB = $(LIB_NAME_BASE).so

# --- 编译规则 ---
all: $(STATIC_LIB) $(SHARED_LIB)

# 编译 .c 文件
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# 编译 .cpp 文件 (新增规则)
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# 生成静态库
$(STATIC_LIB): $(OBJS)
	$(AR) $(ARFLAGS) $@ $^

# 生成动态库
$(SHARED_LIB): $(OBJS)
	$(CXX) -shared -o $@ $^

# --- 清理 ---
clean:
	rm -f $(STATIC_LIB) $(SHARED_LIB) $(OBJS)

.PHONY: all clean