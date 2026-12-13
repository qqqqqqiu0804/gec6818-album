#include "touch.h"
#include "config.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>

static int abs_min_x = 0, abs_max_x = LCD_W - 1;
static int abs_min_y = 0, abs_max_y = LCD_H - 1;

static int g_btn_support = 0;
static int g_active = 0;
static int g_sx = 0, g_sy = 0;
static int g_ex = 0, g_ey = 0;
static int g_rawx = -1, g_rawy = -1;
static long g_last_ms = 0;

int touch_scale_x(int raw)
{
    int span = abs_max_x - abs_min_x;
    if (span <= 0) return raw;
    return (raw - abs_min_x) * (LCD_W - 1) / span;
}

int touch_scale_y(int raw)
{
    int span = abs_max_y - abs_min_y;
    if (span <= 0) return raw;
    return (raw - abs_min_y) * (LCD_H - 1) / span;
}

int touch_has_btn(void) { return g_btn_support; }
int touch_active(void)  { return g_active; }

/*
 * 四方向手势判别（本作业第 3 问的答案）
 *
 *   dx = 抬起X - 按下X , dy = 抬起Y - 按下Y
 *   |dx| + |dy| < SWIPE_MIN        -> 点击（左 1/3 上一张，其余下一张）
 *   |dx| >= |dy|                   -> 横向：dx>0 右滑=上一张，dx<0 左滑=下一张
 *   |dy| >  |dx|                   -> 纵向：dy>0 下滑=上一张，dy<0 上滑=下一张
 *
 * 对角线（如"左下->右上"）由 |dx| 与 |dy| 谁大决定归属，
 * 恰好 45° 时走 |dx| >= |dy| 这一支归横向 —— 任何滑动都有明确结果。
 */
static int classify(int sx, int sy, int ex, int ey)
{
    int dx = ex - sx, dy = ey - sy;
    int adx = abs(dx), ady = abs(dy);

    if (adx + ady < SWIPE_MIN) {
        if (sx < CLICK_LEFT_W) return ACT_PREV;
        return ACT_NEXT;
    }
    if (adx >= ady)
        return (dx > 0) ? ACT_PREV : ACT_NEXT;
    return (dy > 0) ? ACT_PREV : ACT_NEXT;
}

int touch_open(void)
{
    int fd = open(TOUCH_DEV, O_RDONLY | O_NONBLOCK);
    if (fd < 0) {
        perror("open " TOUCH_DEV);
        return -1;
    }

    unsigned long kb[8] = {0};
    if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(kb)), kb) >= 0)
        g_btn_support = (kb[BTN_TOUCH / 64] & (1UL << (BTN_TOUCH % 64))) ? 1 : 0;

    struct input_absinfo ai;
    if (ioctl(fd, EVIOCGABS(ABS_X), &ai) == 0) {
        abs_min_x = ai.minimum;
        abs_max_x = ai.maximum;
    }
    if (ioctl(fd, EVIOCGABS(ABS_Y), &ai) == 0) {
        abs_min_y = ai.minimum;
        abs_max_y = ai.maximum;
    }

    printf("touch: BTN_TOUCH=%s  ABS_X %d..%d  ABS_Y %d..%d\n",
           g_btn_support ? "yes" : "no (SYN split)",
           abs_min_x, abs_max_x, abs_min_y, abs_max_y);
    if (!g_btn_support)
        printf("touch: 不上报 BTN_TOUCH，靠静止 %dms 判松手\n", SYN_TIMEOUT_MS);
    return fd;
}

void touch_close(int fd)
{
    if (fd >= 0) close(fd);
}

int touch_feed(const struct input_event *ev)
{
    long ms = now_ms();

    if (ev->type == EV_ABS) {
        if (ev->code == ABS_X)      g_rawx = ev->value;
        else if (ev->code == ABS_Y) g_rawy = ev->value;

        if (g_active && g_rawx >= 0 && g_rawy >= 0) {
            g_ex = touch_scale_x(g_rawx);
            g_ey = touch_scale_y(g_rawy);
        }
        g_last_ms = ms;
        return ACT_NONE;
    }

    if (ev->type == EV_KEY && ev->code == BTN_TOUCH) {
        g_btn_support = 1;
        if (ev->value == 1) {
            g_active = 1;
            g_sx = touch_scale_x(g_rawx);
            g_sy = touch_scale_y(g_rawy);
            g_ex = g_sx;
            g_ey = g_sy;
        } else {
            int a = classify(g_sx, g_sy, g_ex, g_ey);
            g_active = 0;
            g_last_ms = ms;
            return a;
        }
        g_last_ms = ms;
        return ACT_NONE;
    }

    if (ev->type == EV_SYN && ev->code == SYN_REPORT) {
        /* 没有 BTN_TOUCH 的固件：每个 SYN 包就是一次坐标更新 */
        if (!g_btn_support && g_rawx >= 0 && g_rawy >= 0) {
            if (!g_active) {
                g_active = 1;
                g_sx = touch_scale_x(g_rawx);
                g_sy = touch_scale_y(g_rawy);
                g_ex = g_sx;
                g_ey = g_sy;
            } else {
                g_ex = touch_scale_x(g_rawx);
                g_ey = touch_scale_y(g_rawy);
            }
        }
        g_last_ms = ms;
    }
    return ACT_NONE;
}

int touch_idle_check(void)
{
    if (!g_active || g_btn_support) return ACT_NONE;
    if (now_ms() - g_last_ms <= SYN_TIMEOUT_MS) return ACT_NONE;

    int a = classify(g_sx, g_sy, g_ex, g_ey);
    g_active = 0;
    return a;
}
