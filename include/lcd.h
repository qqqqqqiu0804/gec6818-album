#ifndef LCD_DRV_H
#define LCD_DRV_H

/* framebuffer 映射。成功返回 0，失败返回 -1 */
int  lcd_init(void);
void lcd_uninit(void);

/* 返回映射首地址（800x480 个 0xAARRGGBB），未初始化返回 NULL */
unsigned int *lcd_mem(void);

/* 把 [x0,x1) x [y0,y1) 填成 color，自动裁剪到屏内 */
void lcd_fill_rect(int x0, int y0, int x1, int y1, unsigned int color);

/* 整屏填充 */
void lcd_clear(unsigned int color);

/* 0xAARRGGBB */
unsigned int lcd_rgb(unsigned char r, unsigned char g, unsigned char b);

#endif /* LCD_DRV_H */
