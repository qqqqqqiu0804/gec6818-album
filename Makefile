# ---------------------------------------------------------------
# gec6818-album —— GEC6818 电子相册
#
# 用法（Ubuntu 虚拟机，工作目录 /mnt/hgfs/share/gec6818-album）：
#   make                # 交叉编译出 album
#   make clean
#   make CC=gcc         # 本机编译（没有 fb0 时会在 lcd_init 处报错，属正常）
# ---------------------------------------------------------------

CC      ?= arm-linux-gcc
CFLAGS  ?= -Wall -O2 -Iinclude
LDFLAGS ?=
TARGET  := album

SRCDIR  := src
SRCS    := $(wildcard $(SRCDIR)/*.c)
OBJS    := $(SRCS:.c=.o)
DEPS    := $(OBJS:.o=.d)

.PHONY: all clean check

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)
	@echo "--- built $(TARGET) ---"
	@ls -l $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(DEPS)

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET)

# 编译前自检：源文件齐全、头文件齐全
check:
	@echo "SRCS = $(SRCS)"
	@echo "OBJS = $(OBJS)"
	@test -n "$(SRCS)" || (echo "ERROR: no source in $(SRCDIR)"; exit 1)
