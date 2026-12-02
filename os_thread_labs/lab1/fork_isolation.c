// fork_isolation.c
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int global_var = 100; // 全局变量

int main() {
    pid_t pid = fork(); // 创建子进程

    if (pid == 0) { 
        // 子进程
        global_var = 200;
        printf("Child process: PID=%d, global_var=%d\n", getpid(), global_var);
    } else if (pid > 0) { 
        // 父进程
        wait(NULL); // 等待子进程结束
        printf("Parent process: PID=%d, global_var=%d\n", getpid(), global_var);
    }
    return 0;
}

