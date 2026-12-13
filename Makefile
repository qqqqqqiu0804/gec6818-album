# ---------------------------------------------------------------
# gec6818-album —— GEC6818 电子相册
#
# 用法（Ubuntu 虚拟机，工作目录 /mnt/hgfs/share/gec6818-album）：
#   make                # 交叉编译出 ARM 版 album
#   make CC=gcc         # 本机编译（x86，只用来验语法；无 /dev/fb0 时跑不起来）
#   make clean
#   make check          # 看源文件收集结果
#
# 注意 CC 的写法：
#   GNU make 内置了 CC = cc，所以 CC ?= arm-linux-gcc 不会生效
#   （?= 只在变量"未定义"时才赋值，内置变量算已定义）。
#   这里用 origin 判断：只有 CC 来自 make 内置默认值时才替换成交叉编译器，
#   命令行传入的 CC=gcc 优先级更高。
# ---------------------------------------------------------------

ifeq ($(origin CC),default)
CC := arm-linux-gcc
endif

CFLAGS  ?= -Wall -O2 -Iinclude
LDFLAGS ?=
TARGET  := album

SRCDIR  := src
SRCS    := $(wildcard $(SRCDIR)/*.c)
OBJS    := $(SRCS:.c=.o)
DEPS    := $(OBJS:.o=.d)

.PHONY: all clean check info

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)
	@echo "--- built $(TARGET) with $(CC) ---"
	@ls -l $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(DEPS)

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET)

# 编译前自检：编译器与源文件
check: info

info:
	@echo "CC      = $(CC)"
	@echo "CC from = $(origin CC)"
	@echo "SRCS    = $(SRCS)"
	@echo "OBJS    = $(OBJS)"
	@test -n "$(SRCS)" || (echo "ERROR: no source in $(SRCDIR)"; exit 1)
