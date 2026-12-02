// cost_compare.c (简化示意)
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <pthread.h>

#define N 500

void* do_nothing(void* arg) { return NULL; }

int main() {
    // 测试 fork 开销
    for (int i = 0; i < N; i++) {
        if (fork() == 0) { _exit(0); }
    }
    while (wait(NULL) > 0); // 等待所有子进程

    // 测试 pthread 开销
    pthread_t tid;
    for (int i = 0; i < N; i++) {
        pthread_create(&tid, NULL, do_nothing, NULL);
        pthread_join(tid, NULL);
    }
    return 0;
}