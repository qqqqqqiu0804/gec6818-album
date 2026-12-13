#ifndef ALBUM_H
#define ALBUM_H

#include "config.h"
#include "bmp.h"

/* 扫描目录下所有 *.bmp，按名字排序。返回数量，失败返回 -1 */
int  album_scan(const char *dir, char list[][MAX_PATH], int maxn);

/* 文件名是否以 .bmp/.BMP 结尾 */
int  album_is_bmp(const char *name);

/* 把 src(w×h) 按 zoom 倍居中贴到 framebuffer，其余区域填黑 */
void album_blit_zoom(struct bmp_image *src, float zoom);

/* 底部进度条：第 idx 张 / 共 total 张 */
void album_draw_progress(int idx, int total);

/* 整屏填充（转发到 lcd） */
void album_clear(unsigned int color);

#endif /* ALBUM_H */
