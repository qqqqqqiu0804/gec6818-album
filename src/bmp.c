#include "bmp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

/*
 * BMP 头布局（全部小端）：
 *   0x00 "BM"
 *   0x0A 像素数据偏移
 *   0x12 宽  (int32)
 *   0x16 高  (int32，>0 表示像素自下而上)
 *   0x1C 位深 (int16)
 *   0x1E 压缩方式 (int32，必须 0)
 *   0x22 图像数据大小 (int32)
 */
#define BMP_HDR_SIZE 54

static int read_at(int fd, off_t off, void *buf, size_t n)
{
    if (lseek(fd, off, SEEK_SET) != off) return -1;
    return (read(fd, buf, n) == (ssize_t)n) ? 0 : -1;
}

int bmp_load(const char *path, struct bmp_image *out)
{
    if (!path || !out) return -1;
    out->w = 0;
    out->h = 0;
    out->px = NULL;

    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror(path);
        return -1;
    }

    unsigned char hdr[BMP_HDR_SIZE];
    if (read_at(fd, 0, hdr, sizeof(hdr)) != 0) {
        close(fd);
        return -1;
    }
    if (hdr[0] != 'B' || hdr[1] != 'M') {
        fprintf(stderr, "%s: not a BMP\n", path);
        close(fd);
        return -1;
    }

    unsigned int data_off;
    memcpy(&data_off, hdr + 0x0A, 4);

    int width, height;
    memcpy(&width,  hdr + 0x12, 4);
    memcpy(&height, hdr + 0x16, 4);

    unsigned short depth;
    memcpy(&depth, hdr + 0x1C, 2);

    unsigned int compression;
    memcpy(&compression, hdr + 0x1E, 4);

    if (compression != 0) {
        fprintf(stderr, "%s: compressed BMP unsupported\n", path);
        close(fd);
        return -1;
    }
    if (depth != 24 && depth != 32) {
        fprintf(stderr, "%s: %ubpp unsupported (need 24/32)\n", path, depth);
        close(fd);
        return -1;
    }

    int w  = width  < 0 ? -width  : width;
    int hh = height < 0 ? -height : height;
    if (w <= 0 || hh <= 0) {
        close(fd);
        return -1;
    }

    int bytes_pp = depth / 8;
    int line_raw = w * bytes_pp;
    int pad      = (line_raw % 4 != 0) ? (4 - line_raw % 4) : 0;
    size_t total = (size_t)(line_raw + pad) * hh;

    unsigned char *raw = (unsigned char *)malloc(total);
    if (!raw) {
        close(fd);
        return -1;
    }
    if (read_at(fd, (off_t)data_off, raw, total) != 0) {
        free(raw);
        close(fd);
        return -1;
    }
    close(fd);

    unsigned int *px = (unsigned int *)malloc((size_t)w * hh * sizeof(unsigned int));
    if (!px) {
        free(raw);
        return -1;
    }

    /* BMP 存的是 BGRA（小端），屏要的是 0xAARRGGBB */
    size_t i = 0;
    for (int y = 0; y < hh; y++) {
        for (int x = 0; x < w; x++) {
            unsigned int b = raw[i++];
            unsigned int g = raw[i++];
            unsigned int r = raw[i++];
            unsigned int a = (bytes_pp == 4) ? raw[i++] : 0u;

            /* 24bpp 没有 alpha 通道，补成不透明 */
            if (bytes_pp == 3) a = 0xFFu;

            unsigned int c = (a << 24) | (r << 16) | (g << 8) | b;

            int dx = (width  > 0) ? x : (w  - 1 - x);
            int dy = (height > 0) ? (hh - 1 - y) : y;
            px[(size_t)dy * w + dx] = c;
        }
        i += (size_t)pad;
    }
    free(raw);

    out->w  = w;
    out->h  = hh;
    out->px = px;
    return 0;
}

void bmp_free(struct bmp_image *img)
{
    if (!img) return;
    free(img->px);
    img->px = NULL;
    img->w = 0;
    img->h = 0;
}
