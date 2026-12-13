# gec6818-album

粤嵌 **GEC6818**（S5P6818 / Cortex-A53 / Linux 3.4.39-gec）开发板上的电子相册，
纯 C + framebuffer 直绘，不依赖 Qt / LVGL / SDL。

课程：《操作系统综合项目》—— 基于 ARM 的数字化记忆管理系统。

## 硬件与运行环境

| 项 | 实测值 |
|---|---|
| 开发板 | 粤嵌 GEC6818，`Hardware : s5p6818`，8 核 |
| 内核 | `Linux GEC6818 3.4.39-gec ... armv7l`，`SMP PREEMPT` |
| 屏幕 | `/dev/fb0`，800×480，`bits_per_pixel=32`，`stride=3200` |
| 触摸 | `/dev/input/event0`，`gslX680`，量程 `ABS_X 0..1024` / `ABS_Y 0..600` |
| 工具链 | `arm-linux-gcc`（`/usr/local/arm/5.4.0`） |
| libc | 板上 2.23 |

> **触摸上报方式**：bootargs 里有 `tp=gslx680-linux`，gslX680 走单点上报，
> `capabilities/key` 的最后一个字为 `0x400`（= bit 330 = `BTN_TOUCH`），
> 即本板**确实上报 `BTN_TOUCH`**。
> 程序同时兼容两种情况：有 `BTN_TOUCH` 时按抬起事件判手势；
> 没有时降级为 **SYN 分包 + 静止 120ms 超时** 判松手。
> 实测细节见 [docs/board-facts.md](docs/board-facts.md)。

## 功能

- 目录扫描 `*.bmp`，按文件名排序，**环形翻页**（最后一张 → 第一张，第一张 → 最后一张）
- **四方向滑动切图**：左滑 / 上滑 = 下一张，右滑 / 下滑 = 上一张
- 点击：左 1/3 = 上一张，其余 = 下一张
- 串口键盘兜底：`n`/空格 = 下一张，`p` = 上一张，`+`/`-` = 缩放，`q` = 退出
- 底部进度条
- 大图自动等比缩放至屏内（解码子进程内完成，父进程不再搬大图）

## 架构

```
父进程（显示 / 交互）                子进程（解码）
  ├─ /dev/fb0  mmap 直写  ─────┐
  ├─ /dev/input/event0 手势    │
  ├─ select 多路复用           │
  │                            │
  ├─ pipe  ── 写图片下标 ──────► 读下标
  │                            ├─ bmp_load() 解码
  └─ shmat ◄── 整帧 ARGB ──────┤ 写共享内存
       ▲                       │
       └── semid 三信号量 ─────┘
           SEM_MUTEX 互斥
           SEM_FULL  有图
           SEM_EMPTY 空槽
```

用共享内存而不是管道传像素：一帧 800×480×4 = 1.5 MB，
管道默认缓冲 64 KB，走管道要分片 + 两次拷贝。

## 目录结构

```
gec6818-album/
├── Makefile
├── README.md
├── include/
│   ├── config.h     屏/设备/阈值/动作码
│   ├── lcd.h        framebuffer 封装
│   ├── bmp.h        BMP 解码器接口
│   ├── album.h      目录扫描 / 贴图 / 进度条
│   ├── touch.h      手势识别接口
│   ├── ipc.h        共享内存 + 信号量 + 管道
│   └── util.h       时间 / 完整读写 / tty
└── src/
    ├── main.c       主循环
    ├── lcd.c        mmap /dev/fb0
    ├── bmp.c        24/32bpp BMP 解码
    ├── album.c      扫描 + 缩放贴图 + 进度条
    ├── touch.c      四方向手势判别
    ├── ipc.c        解码子进程
    └── util.c
```

## 编译

Ubuntu 虚拟机内（共享目录 `/mnt/hgfs/share`）：

```sh
cd /mnt/hgfs/share/gec6818-album
make
file album          # ELF 32-bit LSB executable, ARM, EABI5
```

本机编译（无 `/dev/fb0` 时 `lcd_init()` 会失败，属正常）：

```sh
make CC=gcc
```

## 上板运行

```sh
# 1) 串口 115200 连上板子，先 Ctrl+C 打断前台 Qt 程序
# 2) 传文件（板上只有 rx / xmodem）
rx album
rx 1.bmp
rx 2.bmp
rx 3.bmp

chmod +x album
./album /hxt
```

后台跑要重定向 stdin，否则被 SIGTTIN 挂起：

```sh
./album /hxt </dev/null &
ps
```

## 手势判别规则（作业第 3 问）

设 `dx = 抬起X - 按下X`，`dy = 抬起Y - 按下Y`：

| 条件 | 判定 |
|---|---|
| `|dx| + |dy| < 30px` | 点击（左 1/3 上一张，其余下一张） |
| `|dx| >= |dy|` | 横向：`dx>0` 右滑=上一张，`dx<0` 左滑=下一张 |
| `|dy| > |dx|` | 纵向：`dy>0` 下滑=上一张，`dy<0` 上滑=下一张 |

对角线（如「左下 → 右上」）按 `|dx|` 与 `|dy|` 谁大归属对应维度；
恰好 45° 时走 `|dx| >= |dy|` 这一支归横向 —— **任何滑动都有明确结果，不会卡住不动**。

## 已知限制

- 只支持 24/32bpp **未压缩** BMP（与同板开源项目主流一致）
- 触摸只做线性量程映射，未做 Y 轴偏移补偿 / 5 点仿射标定
- 未做双缓冲（`FBIOPAN_DISPLAY`），切图瞬间可能轻微撕裂
- 未做开机自启

## 相关文档

- [docs/board-facts.md](docs/board-facts.md) —— 板上实测事实（内核 / bootargs / 触摸能力 / 输入设备）
- [docs/board-config-3.4.39-gec.txt](docs/board-config-3.4.39-gec.txt) —— 板上 `/proc/config.gz` 原文，编 `.ko` 用这份
- [docs/survey.md](docs/survey.md) —— 同开发板开源项目调研与功能对照
- 3.4.39 内核源码树：[celeron633/linux_kernel_gec6818-old](https://github.com/celeron633/linux_kernel_gec6818-old)

## License

课程作业，教学用途。
