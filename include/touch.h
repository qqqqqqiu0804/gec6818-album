#ifndef TOUCH_H
#define TOUCH_H

#include <linux/input.h>

/*
 * 触摸手势识别（适配本板：gslX680 只发 ABS_X/ABS_Y，不发 BTN_TOUCH）
 *
 * 返回动作码 ACT_*，无动作返回 ACT_NONE。
 * 状态保存在本模块内部，调用方只管把事件喂进来。
 */

/* 打开触摸设备并探测量程。成功返回 fd(>=0)，失败返回 -1 */
int  touch_open(void);

/* 读一次 EVIOCGABS，把原始量程映射到屏幕坐标 */
int  touch_scale_x(int raw);
int  touch_scale_y(int raw);

/* 是否上报 BTN_TOUCH（本板为 0） */
int  touch_has_btn(void);

/* 喂一个事件，可能返回 ACT_* */
int  touch_feed(const struct input_event *ev);

/*
 * 空闲超时检查：本板不上报 BTN_TOUCH，靠"静止 SYN_TIMEOUT_MS 视为松手"。
 * 需要在主循环每次 select 超时时调用。
 */
int  touch_idle_check(void);

/* 是否处于按下/拖动中（用来决定 select 超时长短） */
int  touch_active(void);

void touch_close(int fd);

#endif /* TOUCH_H */
