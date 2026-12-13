#ifndef IPC_H
#define IPC_H

#include "config.h"

/*
 * 解码子进程 ↔ 显示父进程 的 IPC 封装。
 *
 *   共享内存 shm   ：存解码好的整帧 ARGB 像素（800x480 固定槽）
 *   信号量 semid   ：SEM_MUTEX 互斥访问 shm，SEM_FULL/SEM_EMPTY 做"有图/空槽"握手
 *   管道   cmdfd   ：父进程写图片下标，写 -1 通知子进程退出
 *
 * 之所以用"共享内存 + 信号量"而不是管道传像素：
 * 一帧 800*480*4 = 1.5MB，走管道要两次拷贝且受 64KB 缓冲限制。
 */

struct shmbuf {
    int idx;        /* 本帧对应的图片下标 */
    int w;          /* 写入 shm 的宽 */
    int h;          /* 写入 shm 的高 */
    int orig_w;     /* 原图宽（缩放前，用于日志/统计） */
    int orig_h;
    int ok;         /* 1 = 本帧有效 */
    unsigned int px[LCD_W * LCD_H];
};

/* 创建 shm + 信号量。成功返回 0 */
int  ipc_create(int *shmid_out, int *semid_out, struct shmbuf **shm_out);
void ipc_destroy(int shmid, int semid, struct shmbuf *shm);

/* 信号量 P/V */
void ipc_P(int semid, int which);
void ipc_V(int semid, int which);

/*
 * 子进程主循环：从 cmdfd 读下标，解码 BMP 写进 shm。
 * 永不返回（内部 _exit(0)）。
 */
void decoder_loop(int cmdfd, int semid, struct shmbuf *shm,
                  char list[][MAX_PATH], int n);

#endif /* IPC_H */
