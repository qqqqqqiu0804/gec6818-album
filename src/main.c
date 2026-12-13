/*
 * gec6818-album —— 电子相册（GEC6818 / 800x480 / fb0 / gslX680）
 *
 * 功能：
 *   - 目录扫描 *.bmp，按文件名排序，环形翻页（最后一张的下一张是第一张）
 *   - 四方向滑动切图：上滑/左滑=下一张，下滑/右滑=上一张
 *   - 点击：左 1/3 上一张，其余下一张
 *   - 串口键盘：n/空格=下一张，p=上一张，+/-=缩放，q=退出
 *   - 底部进度条
 *
 * 架构：父进程负责显示与交互；fork 出的子进程负责解码，通过
 *       共享内存 + 信号量把整帧交给父进程（对应课程"共享内存与信号量"）。
 *
 * 编译：make            （arm-linux-gcc 交叉编译）
 * 上板：./album /hxt
 *
 * 运行前先 Ctrl+C 打断板子前台 Qt 程序，否则触摸事件被它抢走。
 */

#include "config.h"
#include "album.h"
#include "bmp.h"
#include "ipc.h"
#include "lcd.h"
#include "touch.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/wait.h>

static void on_signal(int sig)
{
    (void)sig;
    tty_restore();
    printf("\nbye\n");
    _exit(0);
}

int main(int argc, char **argv)
{
    const char *dir = (argc > 1) ? argv[1] : ".";

    static char imgs[MAX_IMGS][MAX_PATH];
    int n = album_scan(dir, imgs, MAX_IMGS);
    if (n <= 0) {
        fprintf(stderr, "no bmp found in %s\n", dir);
        return 1;
    }
    printf("found %d image(s) in %s\n", n, dir);

    if (lcd_init() != 0)
        return 1;

    int shmid = -1, semid = -1;
    struct shmbuf *shm = NULL;
    if (ipc_create(&shmid, &semid, &shm) != 0) {
        lcd_uninit();
        return 1;
    }

    int cmd[2];
    if (pipe(cmd) != 0) {
        perror("pipe");
        ipc_destroy(shmid, semid, shm);
        lcd_uninit();
        return 1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        ipc_destroy(shmid, semid, shm);
        lcd_uninit();
        return 1;
    }
    if (pid == 0) {
        close(cmd[1]);
        decoder_loop(cmd[0], semid, shm, imgs, n);
        _exit(0);
    }
    close(cmd[0]);
    printf("parent=%d  decoder child=%d\n", (int)getpid(), (int)pid);

    int touch_fd = touch_open();
    tty_begin();
    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);

    struct bmp_image cur;
    cur.w = cur.h = 0;
    cur.px = NULL;

    int idx = 0;
    float zoom = ZOOM_INIT;
    int reload = 1, redraw = 0;

    printf("\n操作：左滑/上滑=下一张  右滑/下滑=上一张  点击左1/3=上一张  其余=下一张\n");
    printf("      串口 n/空格=下一张  p=上一张  +/-=缩放  q=退出\n\n");

    while (1) {
        if (reload || redraw) {
            if (reload) {
                int req = idx;
                if (write_full(cmd[1], &req, sizeof(int)) == (ssize_t)sizeof(int)) {
                    ipc_P(semid, SEM_FULL);
                    ipc_P(semid, SEM_MUTEX);

                    bmp_free(&cur);
                    if (shm->ok && shm->w > 0 && shm->h > 0) {
                        cur.w = shm->w;
                        cur.h = shm->h;
                        cur.px = (unsigned int *)malloc((size_t)cur.w * cur.h * sizeof(unsigned int));
                        if (cur.px)
                            memcpy(cur.px, shm->px, (size_t)cur.w * cur.h * sizeof(unsigned int));
                        else
                            cur.w = cur.h = 0;
                    }

                    ipc_V(semid, SEM_MUTEX);
                    ipc_V(semid, SEM_EMPTY);
                }
                zoom = ZOOM_INIT;
                reload = 0;
            }

            album_blit_zoom(&cur, zoom);
            album_draw_progress(idx, n);

            if (cur.px)
                printf("show [%d/%d] %dx%d zoom=%.2f  %s\n",
                       idx + 1, n, cur.w, cur.h, zoom, imgs[idx]);
            else
                printf("show [%d/%d] load fail  %s\n", idx + 1, n, imgs[idx]);

            redraw = 0;
        }

        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(STDIN_FILENO, &rfds);
        int maxfd = STDIN_FILENO;
        if (touch_fd >= 0) {
            FD_SET(touch_fd, &rfds);
            if (touch_fd > maxfd) maxfd = touch_fd;
        }

        int waitms = touch_active() ? 100 : 400;
        struct timeval tv;
        tv.tv_sec  = waitms / 1000;
        tv.tv_usec = (waitms % 1000) * 1000;

        int r = select(maxfd + 1, &rfds, NULL, NULL, &tv);
        int action = ACT_NONE;

        if (r > 0) {
            if (touch_fd >= 0 && FD_ISSET(touch_fd, &rfds)) {
                struct input_event ev;
                while (read(touch_fd, &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {
                    int a = touch_feed(&ev);
                    if (a != ACT_NONE) { action = a; break; }
                }
            }
            if (FD_ISSET(STDIN_FILENO, &rfds)) {
                char c;
                if (read(STDIN_FILENO, &c, 1) == 1) {
                    if (c == 'q' || c == 'Q')                          action = ACT_QUIT;
                    else if (c == 'n' || c == 'N' || c == ' ' || c == '\r' || c == '\n') action = ACT_NEXT;
                    else if (c == 'p' || c == 'P' || c == 'a' || c == 'A') action = ACT_PREV;
                    else if (c == '+' || c == '=')                     action = ACT_ZIN;
                    else if (c == '-' || c == '_')                     action = ACT_ZOUT;
                }
            }
        } else if (r == 0) {
            action = touch_idle_check();
        }

        if (action == ACT_QUIT) {
            break;
        } else if (action == ACT_NEXT) {
            idx = (idx + 1) % n;          /* 环形：最后一张 -> 第一张 */
            reload = 1;
        } else if (action == ACT_PREV) {
            idx = (idx - 1 + n) % n;      /* 环形：第一张 -> 最后一张 */
            reload = 1;
        } else if (action == ACT_ZIN) {
            zoom += ZOOM_STEP;
            if (zoom > ZOOM_MAX) zoom = ZOOM_MAX;
            redraw = 1;
        } else if (action == ACT_ZOUT) {
            zoom -= ZOOM_STEP;
            if (zoom < ZOOM_MIN) zoom = ZOOM_MIN;
            redraw = 1;
        }
    }

    /* 收尾：通知子进程退出并回收 */
    int sentinel = -1;
    write_full(cmd[1], &sentinel, sizeof(int));

    int st = 0;
    waitpid(pid, &st, 0);
    printf("decoder child %d reaped, exit=%d\n", (int)pid, WEXITSTATUS(st));

    bmp_free(&cur);
    close(cmd[1]);
    touch_close(touch_fd);
    ipc_destroy(shmid, semid, shm);
    lcd_uninit();
    tty_restore();
    return 0;
}
