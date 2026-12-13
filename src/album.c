#include "album.h"
#include "lcd.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>

int album_is_bmp(const char *n)
{
    size_t l = strlen(n);
    if (l < 4) return 0;
    const char *e = n + l - 4;
    return e[0] == '.' &&
           (e[1] == 'b' || e[1] == 'B') &&
           (e[2] == 'm' || e[2] == 'M') &&
           (e[3] == 'p' || e[3] == 'P');
}

static int cmp_name(const void *a, const void *b)
{
    return strcmp((const char *)a, (const char *)b);
}

int album_scan(const char *dir, char list[][512], int maxn)
{
    DIR *d = opendir(dir);
    if (!d) {
        perror(dir);
        return -1;
    }

    struct dirent *de;
    int n = 0;
    while ((de = readdir(d)) != NULL && n < maxn) {
        if (de->d_name[0] == '.') continue;
        if (!album_is_bmp(de->d_name)) continue;

        snprintf(list[n], MAX_PATH, "%s/%s", dir, de->d_name);
        struct stat st;
        if (stat(list[n], &st) == 0 && S_ISREG(st.st_mode))
            n++;
    }
    closedir(d);

    qsort(list, (size_t)n, MAX_PATH, cmp_name);
    return n;
}

void album_clear(unsigned int color)
{
    lcd_clear(color);
}

void album_blit_zoom(struct bmp_image *src, float zoom)
{
    unsigned int *fb = lcd_mem();
    if (!fb) return;

    if (zoom < ZOOM_MIN) zoom = ZOOM_MIN;
    if (zoom > ZOOM_MAX) zoom = ZOOM_MAX;

    lcd_clear(0);

    if (!src || !src->px || src->w <= 0 || src->h <= 0) return;

    int w = src->w, h = src->h;
    int sw = (int)(w * zoom);
    int sh = (int)(h * zoom);
    if (sw <= 0 || sh <= 0) return;

    int ox = (LCD_W - sw) / 2;
    int oy = (LCD_H - sh) / 2;

    /* 只遍历屏幕范围，屏幕外的不算 */
    int x_begin = ox < 0 ? 0 : ox;
    int x_end   = (ox + sw) > LCD_W ? LCD_W : (ox + sw);
    int y_begin = oy < 0 ? 0 : oy;
    int y_end   = (oy + sh) > LCD_H ? LCD_H : (oy + sh);

    for (int sy = y_begin; sy < y_end; sy++) {
        int src_y = (int)((sy - oy) / zoom);
        if (src_y < 0) src_y = 0;
        if (src_y >= h) src_y = h - 1;

        const unsigned int *srow = src->px + (size_t)src_y * w;
        unsigned int *drow = fb + (size_t)sy * LCD_W;

        for (int sx = x_begin; sx < x_end; sx++) {
            int src_x = (int)((sx - ox) / zoom);
            if (src_x < 0) src_x = 0;
            if (src_x >= w) src_x = w - 1;
            drow[sx] = srow[src_x];
        }
    }
}

void album_draw_progress(int idx, int total)
{
    if (total <= 1) return;

    int x0 = 20, x1 = LCD_W - 20;
    int y0 = LCD_H - 12, y1 = LCD_H - 6;

    lcd_fill_rect(x0, y0, x1, y1, 0xFF303030u);

    int prog = (idx + 1) * (x1 - x0) / total;
    if (prog < 2) prog = 2;
    lcd_fill_rect(x0, y0, x0 + prog, y1, 0xFFFFFFFFu);
}
