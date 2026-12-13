# 板子实测事实（2026-12-13）

所有值来自 COM3 串口实跑，非文档转述。

## 内核

```
$ uname -a
Linux GEC6818 3.4.39-gec #3 SMP PREEMPT Tue Jun 4 15:57:34 CST 2019 armv7l GNU/Linux
```

vermagic 推断：`3.4.39-gec SMP preempt mod_unload ARMv7 p2v8`

## bootargs

```
$ cat /proc/cmdline
console=ttySAC0,115200n8 androidboot.hardware=GEC6818 androidboot.console=ttySAC0
androidboot.serialno=0123456789abcdef initrd=0x49000000,0x1000000
lcd=at070tn92 tp=gslx680-linux root=/dev/mmcblk0p2 rw rootfstype=ext4
```

**关键：`tp=gslx680-linux`** —— 这正对应 gslX680.c 里
`strcasecmp(tp_name, "gslx680-linux") == 0` 分支：

```c
REPORT_DATA_ANDROID_4_0 = 0;
is_linux = 1;
MAX_FINGERS = 1;
MAX_CONTACTS = 1;
```

`is_linux > 0` 时才走 `input_report_abs(ABS_X/ABS_Y)` +
`input_report_key(BTN_TOUCH, ...)` 的单点上报路径。
这就是为什么板上 `ABS` 量程是 1024×600 而不是多点协议。

## /proc/config.gz 存在

```
$ ls -l /proc/config.gz
-r--r--r-- 1 root root 20292 Oct 12 05:13 /proc/config.gz
$ zcat /proc/config.gz | wc -l
3428
```

完整内容见 [board-config-3.4.39-gec.txt](board-config-3.4.39-gec.txt)。

关键项：

| 配置 | 值 | 对编 .ko 的意义 |
|---|---|---|
| `CONFIG_LOCALVERSION` | `"-gec"` | 内核版本串后缀，vermagic 必须一致 |
| `CONFIG_MODVERSIONS` | `is not set` | **不需要符号 CRC**，只要 vermagic 对就能 insmod |
| `CONFIG_SMP` | `y` | vermagic 含 `SMP` |
| `CONFIG_PREEMPT` | `y` | vermagic 含 `preempt` |
| `CONFIG_MODULES` | `y` | 支持模块 |
| `CONFIG_TOUCHSCREEN_GSLX680` | `y` | 触摸驱动编进内核（非模块） |
| `CONFIG_TOUCHSCREEN_FT5X0X` | `is not set` | 与 GitHub 上 `GEC6818_defconfig` **不一致** |
| `CONFIG_IKCONFIG` / `_PROC` | `y` / `y` | 所以有 `/proc/config.gz` |
| `CONFIG_THUMB2_KERNEL` | `is not set` | ARM 指令集，非 Thumb2 |
| `CONFIG_CC_OPTIMIZE_FOR_SIZE` | `is not set` | 用 `-O2` 编的内核 |

> ⚠️ **GitHub 上 `celeron633/linux_kernel_gec6818-old` 的
> `arch/arm/configs/GEC6818_defconfig` 里是 `CONFIG_TOUCHSCREEN_FT5X0X=y`
> + `# CONFIG_TOUCHSCREEN_GSLX680 is not set`，与本板实际配置相反。**
> 编 .ko 必须用本目录这份 `/proc/config.gz`，不能用仓库 defconfig。

## 触摸设备

```
$ cat /proc/bus/input/devices   (节选)
I: Bus=0018 Vendor=0000 Product=0000 Version=0000
N: Name="gslX680"
S: Sysfs=/devices/platform/s3c2440-i2c.1/i2c-1/1-0040/input/input0
H: Handlers=mouse0 event0
B: PROP=0
B: EV=b
B: KEY=400 0 0 0 0 0 0 0 0 0 0
B: ABS=3
```

```
$ cat /sys/class/input/input0/capabilities/key
400 0 0 0 0 0 0 0 0 0 0
$ cat /sys/class/input/input0/capabilities/abs
3
```

`capabilities/key` 是 11 个 32 位字，最后一个字（下标 10）= `0x400` = bit 10，
对应全局键码 `10*32 + 10 = 330 = BTN_TOUCH`。

**结论：本板确实上报 `BTN_TOUCH`。**

> ⚠️ 早前 HANDOFF 记的「本板不上报 BTN_TOUCH」是**误判**。
> 根因：探测代码只开了 `unsigned long kb[8]`（覆盖 bit 0..255），
> `EVIOCGBIT` 会把 330 所在的第 10 个字静默截断，于是读出来全是 0。
> 本仓库 `src/touch.c` 已改为按 `KEY_MAX` 开足缓冲区，两种路径都兼容。

## 其它输入设备

| event | 名字 | 用途 |
|---|---|---|
| event0 | gslX680 | 触摸 |
| event1 | nxp_ir_recv | 红外接收 |
| event2 | MCE IR Keyboard/Mouse (nxp-ppm) | 红外键鼠模拟 |
| event3 | mma8653 | 三轴加速度计 |
| event4 | I2S-alc5623 Headphone Jack | 耳机插拔 |
