#ifndef UTIL_H
#define UTIL_H

#include <sys/types.h>

/* 单调毫秒时钟，用于手势超时判定 */
long now_ms(void);

/* 处理 EINTR 的完整读写 */
ssize_t write_full(int fd, const void *buf, size_t len);
ssize_t read_full(int fd, void *buf, size_t len);

/* 串口键盘：关掉行缓冲与回显，退出时恢复 */
void tty_begin(void);
void tty_restore(void);

#endif /* UTIL_H */
