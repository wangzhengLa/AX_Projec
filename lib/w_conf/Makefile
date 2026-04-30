# --- 基础配置 ---
CC = arm-rel-linux-uclibcgnueabihf-gcc
AR = arm-rel-linux-uclibcgnueabihf-ar

# 编译选项
CFLAGS = -Wall -Wextra -g \
         -Iinc \
         -I../../include \
         -pthread \
         -D_GNU_SOURCE \
         -DBUILD_INFO=\"v1.0.0\" \
         -fPIC

ARFLAGS = rcs

# --- 文件定义 ---
LIB_NAME_BASE = libw_conf
SRCS = w_conf.c w_conf_list.c w_conf_comm.c 
OBJS = $(SRCS:.c=.o)

# --- 定义两个目标 ---
STATIC_LIB = $(LIB_NAME_BASE).a
SHARED_LIB = $(LIB_NAME_BASE).so

# --- 编译规则 ---
all: $(STATIC_LIB) $(SHARED_LIB)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# --- 生成静态库 ---
$(STATIC_LIB): $(OBJS)
	$(AR) $(ARFLAGS) $@ $^

# --- 生成动态库 ---
$(SHARED_LIB): $(OBJS)
	$(CC) -shared -o $@ $^

# --- 清理 ---
clean:
	rm -f $(STATIC_LIB) $(SHARED_LIB) $(OBJS)

.PHONY: all clean