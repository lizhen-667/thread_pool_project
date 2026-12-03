#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define N 1000

static void* do_nothing(void* arg) {
    (void)arg;
    return NULL;
}

static double get_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

int main(void) {
    double start = get_time_ms();

    for (int i = 0; i < N; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            do_nothing(NULL);
            _exit(0);
        }
        if (pid < 0) {
            perror("fork");
            return 1;
        }

        while (waitpid(pid, NULL, 0) == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("waitpid");
            return 1;
        }
    }

    double fork_ms = get_time_ms() - start;
    printf("Fork + wait:   %.2f ms (%.2f us each)\n",
           fork_ms, fork_ms * 1000.0 / N);

    start = get_time_ms();
    for (int i = 0; i < N; i++) {
        pthread_t tid;
        int error = pthread_create(&tid, NULL, do_nothing, NULL);//&tid用于接收新线程的标识符 NULL使用默认线程属性 do_nothing()新线程开始执行的函数 NULL：传给do_nothing的参数
        if (error != 0) {
            fprintf(stderr, "pthread_create failed: %d\n", error);
            return 1;
        }

        error = pthread_join(tid, NULL);//tid要等待的线程id NULL表示不接收线程函数的返回值 若要接收传入void*变量的地址
        if (error != 0) {
            fprintf(stderr, "pthread_join failed: %d\n", error);
            return 1;
        }
    }

    double thread_ms = get_time_ms() - start;
    printf("Thread + join: %.2f ms (%.2f us each)\n",
           thread_ms, thread_ms * 1000.0 / N);

    return 0;
}
