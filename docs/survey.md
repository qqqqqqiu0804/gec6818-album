# 同开发板开源项目调研

调研时间：2026-12-13。所有仓库均用 GitHub API / raw 实际抓取过目录树或源码，
不是凭印象列的。用于对照本仓库的功能取舍。

## 一、电子相册类（最直接可比）

| 仓库 | ★ | 定位 | 与本仓库的差异 |
|---|---|---|---|
| [zyk007/GEC6818](https://github.com/zyk007/GEC6818) | 17 | 相册 + 音视频 + 五子棋 | **11 种切图转场特效**（圆形扩散/收缩、四向飞入、横竖百叶窗、左右相合、中间展开、斜方块）；相册用固定 5 张数组，到头不环形 |
| [lhy112233/GEC6818](https://github.com/lhy112233/GEC6818) | 19 | 相册 + 音乐 + 视频 + 锁屏 + 弹球 | 给编译好的二进制；用 `-lpthread` |
| [SoulMriese/GEC-6818](https://github.com/SoulMriese/GEC-6818) | 14 | 动感相册 / 监控 / 音乐 | **libjpeg 解码 JPG**（`jpg.c`）；触摸不做量程校准；靠点击四象限区分操作 |
| [XiaChuerwu/GEC6818-Media-Player](https://github.com/XiaChuerwu/GEC6818-Media-Player) | 7 | 相册 + 音乐 | **最完整的交叉编译 Makefile 模板**（wildcard/patsubst + 编完自动推 tftp）；`inc/` 里塞整套 `jpeglib.h`；有缩略图与链表目录扫描 |
| [LL-530/GEC6818-multifunction-terminal](https://github.com/LL-530/GEC6818-multifunction-terminal) | 3 | 相册 + V4L2 摄像头 + WiFi 图传 | **`-static` 静态链接绕开板上老 glibc**；`setup.sh` 一键部署；触摸独立线程 + `O_NONBLOCK` + `EVIOCGABS` 自适应量程 |
| [kaer45/gec6818-project](https://github.com/kaer45/gec6818-project) | 1 | 相册/音乐/视频 + PAJ7620 手势 | `ioctl(FBIOGET_VSCREENINFO)` 读分辨率**不写死 800×480**；`fork+execl` + SIGTERM→SIGKILL→waitpid 两段式回收 |
| [YLP11/gec6818-car-pad](https://github.com/YLP11/gec6818-car-pad) | — | 车载小平板（登录+相册+音乐+视频+游戏） | **缩略图网格 + 大图切换 + 设为壁纸 + 删除二次确认**；`truetype.c` 矢量字库；触摸"先报坐标后报按下"的时序处理注释 |
| [ChenYouYuan0413/mini_desktop_GEC6818](https://github.com/ChenYouYuan0413/mini_desktop_GEC6818) | — | 迷你桌面 | **硬件参数与本板完全一致**（`3.4.39-gec` / 800×480 / gslX680 1024×600）；完整 HAL：`FBIOPAN_DISPLAY` 双缓冲 + `fb_reset()`、`TS_Y_OFF=95` 偏移补偿、启动时全量预加载图片 |
| [fuyue521/gec6818-lvgl-smart-screen](https://github.com/fuyue521/gec6818-lvgl-smart-screen) | — | LVGL 8.3 智能屏 | **开机自启三件套** `S20data`/`S30net`/`S90app`；**5 点仿射标定**（`TOUCH_A~F`，纵向误差 15px→9px）；配置临时文件 + rename 防掉电 |
| [Kenshin2438/GEC6818](https://github.com/Kenshin2438/GEC6818) | — | 相册 + 2048 + 点餐 | 唯一用 **CMake + toolchain.cmake** 的工程化方案 |
| [gzhuuser/DigitalMemories](https://github.com/gzhuuser/DigitalMemories) | 1 | 同名课程「数字化记忆」 | 内核双向链表 + 语音识别 + CLIP 语义检索服务端 |
| [dayshorts/GEC6818](https://github.com/dayshorts/GEC6818) | — | 相册 + 讯飞语音 | 双向链表 + 管道 + Socket |

## 二、驱动 / 内核

| 仓库 | 用途 |
|---|---|
| [celeron633/linux_kernel_gec6818-old](https://github.com/celeron633/linux_kernel_gec6818-old) | **3.4.39 完整内核树**，`VERSION=3 PATCHLEVEL=4 SUBLEVEL=39`、`CONFIG_LOCALVERSION="-gec"`、含 `arch/arm/configs/GEC6818_defconfig` 与 `drivers/input/touchscreen/gslX680.c`。编自定义 `.ko` 的前置条件 |
| [lyh-96/Linux-driver](https://github.com/lyh-96/Linux-driver) | obj-m 模板 + 已编译 `.ko`（LED / KEY / ADC / framebuffer / gpio_keys） |
| [celeron633/linux_kernel_gec6818](https://github.com/celeron633/linux_kernel_gec6818) | 4.4.172 **arm64** 移植（vermagic 与本板不兼容，仅参考） |
| [YBZX/s5p6818_linux-xiaoY_gec6818](https://github.com/YBZX/s5p6818_linux-xiaoY_gec6818) | 4.4 **arm64** 移植，配套 CSDN 教程 |
| [GEC6818-Development/docs_gec6818](https://github.com/GEC6818-Development/docs_gec6818) | S5P6818 User Manual、核心板/底板原理图、刷机教程、prebuilt 镜像 |

> ⚠️ **`linux_kernel_gec6818-old` 的 `GEC6818_defconfig` 与本板实际配置不一致**：
> 仓库里是 `CONFIG_TOUCHSCREEN_FT5X0X=y` + `# CONFIG_TOUCHSCREEN_GSLX680 is not set`，
> 而板上 `/proc/config.gz` 恰好相反（`GSLX680=y` / `FT5X0X` 未设）。
> 编 `.ko` 请用 [docs/board-config-3.4.39-gec.txt](board-config-3.4.39-gec.txt)，别用仓库 defconfig。

## 三、功能对照

| 功能项 | 开源常见做法 | 本仓库 |
|---|---|---|
| 目录遍历 | `opendir/readdir` 或 `popen("find ...")`；少数写死数组 | ✅ `opendir` + `qsort` |
| 图片格式 | 绝大多数只 BMP 24bit；3 个用 libjpeg；无 libpng | ✅ BMP 24/32bit |
| 滑动切图 | BTN_TOUCH 起止 + 阈值 30/50/60px，`ax>ay*2` 判向 | ✅ 四方向，且无 BTN_TOUCH 时降级 |
| 环形翻页 | `(idx+1)%N` / `(idx-1+N)%N` | ✅ |
| 进度条 | 纯 fb 相册项目基本没有 | ✅ |
| 多进程 | `fork+execl` 起子程序；`popen` 起播放器 | ✅ fork 解码子进程 + 管道下发指令 |
| 多线程 | 触摸独立线程 / 时钟线程 | — （用 select 单线程多路复用） |
| **共享内存 + 信号量** | **开源里没找到** | ✅ 三信号量 + 整帧共享内存 |
| 大图缩放 | 多数不支持非 800×480 图片 | ✅ 解码子进程内等比缩放 |
| 双缓冲防撕裂 | `FBIOPAN_DISPLAY` + `fb_reset()` | ❌ |
| 图片预加载 | mini_desktop 启动全量进内存 | ❌ |
| 转场特效 | zyk007 11 种 | ❌ |
| 缩略图网格 | YLP11 / XiaChuerwu | ❌ |
| libjpeg / PNG | SoulMriese / XiaChuerwu / LL-530 / LVGL(lodepng) | ❌ |
| 触摸标定 | 固定比例 / +Y偏移 95 / 5 点仿射 / 不校准 | ⚠️ 只做线性比例 |
| EVIOCGABS 自适应 | LL-530 | ✅ 读 `EVIOCGABS` 不写死量程 |
| 开机自启 | S20data/S30net/S90app | ❌ |
| 一键部署 | LL-530 `setup.sh` | ❌ |
| 自定义 `.ko` | 相册项目都没有 | ❌（内核树已定位，待编） |
