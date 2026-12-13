#ifndef CONFIG_H
#define CONFIG_H

/* ---------- 屏幕 / 设备节点（GEC6818 实测值） ---------- */
#define LCD_W        800
#define LCD_H        480
#define FB_DEV       "/dev/fb0"
#define TOUCH_DEV    "/dev/input/event0"   /* gslX680，量程 1024x600 */

/* ---------- 相册规模 ---------- */
#define MAX_IMGS     256
#define MAX_PATH     512

/* ---------- 手势阈值 ---------- */
#define SWIPE_MIN      30          /* |dx|+|dy| 小于此值(px) 判为点击 */
#define CLICK_LEFT_W   (LCD_W / 3) /* 点击落在左 1/3 → 上一张，其余 → 下一张 */
#define SYN_TIMEOUT_MS 120         /* 无 BTN_TOUCH 时的兜底：静止 120ms 判松手 */

/* ---------- 缩放 ---------- */
#define ZOOM_INIT    1.00f         /* 启动 / 换图的初始缩放：原尺寸居中 */
#define ZOOM_STEP    0.25f
#define ZOOM_MIN     0.10f         /* 可缩到 1/10 看全图 */
#define ZOOM_MAX     4.00f

/* ---------- 信号量下标 ---------- */
#define SEM_MUTEX    0
#define SEM_FULL     1
#define SEM_EMPTY    2

/* ---------- 动作码 ---------- */
enum {
    ACT_NONE  =  0,
    ACT_PREV  = -1,
    ACT_NEXT  =  1,
    ACT_ZIN   =  2,
    ACT_ZOUT  = -2,
    ACT_QUIT  = 99
};

#endif /* CONFIG_H */
