#include "lcd.h"
#include "config.h"

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

static int g_fd = -1;
static unsigned int *g_mem = NULL;

int lcd_init(void)
{
    g_fd = open(FB_DEV, O_RDWR);
    if (g_fd < 0) {
        perror("open " FB_DEV);
        return -1;
    }

    g_mem = (unsigned int *)mmap(NULL, (size_t)LCD_W * LCD_H * 4,
                                 PROT_READ | PROT_WRITE,
                                 MAP_SHARED, g_fd, 0);
    if (g_mem == MAP_FAILED) {
        perror("mmap " FB_DEV);
        g_mem = NULL;
        close(g_fd);
        g_fd = -1;
        return -1;
    }
    return 0;
}

void lcd_uninit(void)
{
    if (g_mem) {
        munmap(g_mem, (size_t)LCD_W * LCD_H * 4);
        g_mem = NULL;
    }
    if (g_fd >= 0) {
        close(g_fd);
        g_fd = -1;
    }
}

unsigned int *lcd_mem(void)
{
    return g_mem;
}

void lcd_fill_rect(int x0, int y0, int x1, int y1, unsigned int color)
{
    if (!g_mem) return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > LCD_W) x1 = LCD_W;
    if (y1 > LCD_H) y1 = LCD_H;
    for (int y = y0; y < y1; y++) {
        unsigned int *row = g_mem + (size_t)y * LCD_W;
        for (int x = x0; x < x1; x++)
            row[x] = color;
    }
}

void lcd_clear(unsigned int color)
{
    lcd_fill_rect(0, 0, LCD_W, LCD_H, color);
}

unsigned int lcd_rgb(unsigned char r, unsigned char g, unsigned char b)
{
    return (0xFFu << 24) | ((unsigned int)r << 16)
                         | ((unsigned int)g << 8)
                         |  (unsigned int)b;
}
