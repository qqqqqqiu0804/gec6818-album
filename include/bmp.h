#ifndef BMP_H
#define BMP_H

/*
 * 最小 BMP 解码器（只依赖 config.h 的 LCD_W/LCD_H）。
 *
 * 支持：24/32bpp 未压缩 BMP，行对齐癞子，biHeight<0 的自顶向下，
 *       biWidth<0 的右到左。输出统一为 0xAARRGGBB 的 ARGB 像素。
 *
 * 不做缩放：调用方拿到 w/h 后自行决定怎么贴（见 img_blit_zoom）。
 */

struct bmp_image {
    int w;
    int h;
    unsigned int *px;      /* malloc 出来的 w*h 个 ARGB 像素 */
};

/* 成功返回 0，并把 px 填好（调用方负责 bmp_free）；失败返回 -1 */
int  bmp_load(const char *path, struct bmp_image *out);
void bmp_free(struct bmp_image *img);

#endif /* BMP_H */
