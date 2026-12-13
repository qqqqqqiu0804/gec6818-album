#include "ipc.h"
#include "bmp.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>

union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
    struct seminfo *__buf;
};

static int sem_op(int semid, int which, int delta)
{
    struct sembuf sb;
    sb.sem_num = (unsigned short)which;
    sb.sem_op  = (short)delta;
    sb.sem_flg = 0;
    while (semop(semid, &sb, 1) == -1) {
        if (errno == EINTR) continue;
        perror("semop");
        return -1;
    }
    return 0;
}

void ipc_P(int semid, int which) { sem_op(semid, which, -1); }
void ipc_V(int semid, int which) { sem_op(semid, which, +1); }

int ipc_create(int *shmid_out, int *semid_out, struct shmbuf **shm_out)
{
    int shmid = shmget(IPC_PRIVATE, sizeof(struct shmbuf), IPC_CREAT | 0666);
    if (shmid < 0) {
        perror("shmget");
        return -1;
    }

    struct shmbuf *shm = (struct shmbuf *)shmat(shmid, NULL, 0);
    if (shm == (void *)-1) {
        perror("shmat");
        shmctl(shmid, IPC_RMID, NULL);
        return -1;
    }
    shm->ok = 0;
    shm->idx = -1;

    int semid = semget(IPC_PRIVATE, 3, IPC_CREAT | 0666);
    if (semid < 0) {
        perror("semget");
        shmdt(shm);
        shmctl(shmid, IPC_RMID, NULL);
        return -1;
    }

    union semun su;
    su.val = 1; semctl(semid, SEM_MUTEX, SETVAL, su);
    su.val = 0; semctl(semid, SEM_FULL,  SETVAL, su);
    su.val = 1; semctl(semid, SEM_EMPTY, SETVAL, su);

    *shmid_out = shmid;
    *semid_out = semid;
    *shm_out   = shm;
    return 0;
}

void ipc_destroy(int shmid, int semid, struct shmbuf *shm)
{
    if (shm && shm != (void *)-1)
        shmdt(shm);
    if (shmid >= 0)
        shmctl(shmid, IPC_RMID, NULL);
    if (semid >= 0)
        semctl(semid, 0, IPC_RMID);
}

/*
 * 解码子进程。
 *
 * 为什么不直接在共享内存里按原图尺寸存：
 * 大图（如 4000x3000）一帧要 48MB，板上内存吃不住。这里统一缩放到
 * 不超过 LCD 的等比尺寸后存进固定槽 —— 缩放用最近邻，够用且无依赖。
 */
void decoder_loop(int cmdfd, int semid, struct shmbuf *shm,
                  char list[][MAX_PATH], int n)
{
    int idx;

    while (read_full(cmdfd, &idx, sizeof(int)) == (ssize_t)sizeof(int)) {
        if (idx < 0) break;
        if (idx >= n) idx = 0;

        ipc_P(semid, SEM_EMPTY);
        ipc_P(semid, SEM_MUTEX);

        shm->idx = idx;
        shm->w = shm->h = 0;
        shm->orig_w = shm->orig_h = 0;
        shm->ok = 0;

        struct bmp_image img;
        if (bmp_load(list[idx], &img) == 0) {
            shm->orig_w = img.w;
            shm->orig_h = img.h;

            /* 等比缩到屏内（最近邻），保持长宽比 */
            int w = img.w, h = img.h;
            int dw = w, dh = h;
            if (w > LCD_W || h > LCD_H) {
                /* 取较小的缩放因子，保证两边都不超 */
                int fx = (int)((long long)w * 1000 / LCD_W);
                int fy = (int)((long long)h * 1000 / LCD_H);
                int f  = fx > fy ? fx : fy;
                if (f < 1) f = 1;
                dw = (int)((long long)w * 1000 / f);
                dh = (int)((long long)h * 1000 / f);
                if (dw < 1) dw = 1;
                if (dh < 1) dh = 1;
            }

            for (int y = 0; y < dh; y++) {
                int sy = (int)((long long)y * h / dh);
                if (sy >= h) sy = h - 1;
                const unsigned int *srow = img.px + (size_t)sy * w;
                for (int x = 0; x < dw; x++) {
                    int sx = (int)((long long)x * w / dw);
                    if (sx >= w) sx = w - 1;
                    shm->px[(size_t)y * dw + x] = srow[sx];
                }
            }
            shm->w = dw;
            shm->h = dh;
            shm->ok = 1;
            bmp_free(&img);
        }

        ipc_V(semid, SEM_MUTEX);
        ipc_V(semid, SEM_FULL);
    }

    _exit(0);
}
