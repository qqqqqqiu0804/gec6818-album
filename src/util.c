#include "util.h"

#include <stdio.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>
#include <termios.h>

static struct termios g_old_tio;
static int g_tio_saved = 0;

long now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000L + ts.tv_nsec / 1000000L;
}

ssize_t write_full(int fd, const void *buf, size_t len)
{
    const char *p = (const char *)buf;
    size_t off = 0;
    while (off < len) {
        ssize_t n = write(fd, p + off, len - off);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (n == 0) return -1;
        off += (size_t)n;
    }
    return (ssize_t)off;
}

ssize_t read_full(int fd, void *buf, size_t len)
{
    char *p = (char *)buf;
    size_t off = 0;
    while (off < len) {
        ssize_t n = read(fd, p + off, len - off);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (n == 0) return (ssize_t)off;
        off += (size_t)n;
    }
    return (ssize_t)off;
}

void tty_begin(void)
{
    if (!isatty(STDIN_FILENO)) return;
    if (tcgetattr(STDIN_FILENO, &g_old_tio) != 0) return;

    struct termios t = g_old_tio;
    t.c_lflag &= ~(ICANON | ECHO);
    t.c_cc[VMIN]  = 0;
    t.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &t) == 0)
        g_tio_saved = 1;
}

void tty_restore(void)
{
    if (!g_tio_saved) return;
    tcsetattr(STDIN_FILENO, TCSANOW, &g_old_tio);
    g_tio_saved = 0;
}
