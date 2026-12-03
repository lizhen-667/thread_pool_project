# Lab 4 复习笔记：进程与线程的创建、等待和计时

本文整理了关于 `cost_comapre.c` 中函数和控制流程的问答，便于复习。

## 1. C 语言中的 `static` 函数

C 语言中通常称“函数”，而不是“方法”。在文件作用域的函数定义前加 `static`，表示该函数具有**内部链接**，只能在当前 `.c` 文件中使用。

```c
static void* do_nothing(void* arg)
```

- 带 `static`：其他源文件不能直接引用这个函数。
- 不带 `static`：函数通常具有外部链接，其他源文件可以通过声明它并参与链接来调用。
- `static` 不改变函数的执行方式、返回值或速度。
- 函数内部的局部变量使用 `static` 是另一种含义：变量会在多次函数调用之间保留其值。

在本实验中，`do_nothing` 在同一个源文件中使用，也作为线程入口函数传给 `pthread_create`，因此声明为 `static` 是合适的。

## 2. `fork()` 循环与 `waitpid()`

`fork()` 创建的是**子进程**，不是线程。它在父子进程中各返回一次：

- 子进程中返回 `0`。
- 父进程中返回子进程的 PID。
- 创建失败时返回 `-1`。

本实验的流程如下：

```c
for (int i = 0; i < N; i++) {
    pid_t pid = fork();
    if (pid == 0) {
        do_nothing(NULL);
        _exit(0);
    }
    /* 父进程检查 fork 错误并 waitpid */
}
```

每次循环都创建一个子进程；子进程执行任务后退出，父进程等待并回收它，然后才进入下一轮。因此它依次创建和回收 `N` 个子进程，**不会同时运行 `N` 个子进程**。

`waitpid` 的原型是：

```c
pid_t waitpid(pid_t pid, int *status, int options);
```

实验中的 `waitpid(pid, NULL, 0)` 表示：

- 等待 PID 为 `pid` 的子进程。
- 不读取子进程的退出状态。
- `options` 为 `0` 时，如果子进程尚未结束，父进程会阻塞等待。

成功时返回被等待子进程的 PID，失败时返回 `-1`。父进程等待并回收子进程，可避免已结束的子进程长期处于僵尸状态。

### 为什么用 `while` 重试 `waitpid`？

系统调用可能被信号中断。此时 `waitpid` 返回 `-1`，且 `errno == EINTR`。循环会再次等待：

```c
while (waitpid(pid, NULL, 0) == -1) {
    if (errno == EINTR) {
        continue;
    }
    perror("waitpid");
    return 1;
}
```

可以改为单次调用，但若不单独处理 `EINTR`，就可能把可恢复的中断当成程序错误。不要去掉等待本身，否则父进程无法及时回收子进程，也会改变实验测量的内容。

## 3. `pthread_create()`

`pthread_create()` 在**当前进程中创建一个新线程**。函数原型为：

```c
int pthread_create(
    pthread_t *thread,
    const pthread_attr_t *attr,
    void *(*start_routine)(void *),
    void *arg
);
```

例如：

```c
pthread_t tid;
int error = pthread_create(&tid, NULL, do_nothing, NULL);
```

- `&tid`：接收新线程的标识符。
- `NULL`：使用默认线程属性。
- `do_nothing`：新线程开始执行的函数；入口函数的签名应为 `void *函数名(void *)`。
- 最后的 `NULL`：作为参数传给 `do_nothing`。

成功返回 `0`；失败返回非零错误码，而不是用 `-1` 判断。

## 4. `pthread_join()`

```c
pthread_join(tid, NULL);
```

该调用等待 `tid` 对应的线程结束。等待期间，调用它的线程会阻塞。

- `tid`：要等待的线程 ID。
- 第二个参数为 `NULL`：不接收线程函数的返回值；如需接收，可传入 `void *` 变量的地址。
- 成功返回 `0`，失败返回非零错误码。

对可连接（joinable）线程调用 `pthread_join`，可以等待线程结束并回收其相关资源。通常一个线程只应被成功 `join` 一次。

## 5. 本实验比较的是什么？

代码分别执行：

- `fork()` + `waitpid()`：创建并等待子进程。
- `pthread_create()` + `pthread_join()`：创建并等待线程。

两个循环都是一次创建一个，再等待它结束后创建下一个。因此测量的是**单次创建与结束/回收的开销**，而不是多个任务并发运行时的吞吐量。进程和线程共享资源的方式不同，结果也会受到系统负载、调度等因素影响。

## 6. 计时函数需要注意的事项

计时应使用 `clock_gettime(CLOCK_MONOTONIC, &ts)` 获取时间。不能只声明 `struct timespec ts` 后直接读取其字段，否则 `ts.tv_sec` 和 `ts.tv_nsec` 未初始化，计时结果不可靠。

当前实验代码已调用 `clock_gettime`，但最好检查调用是否成功；失败时应报告错误并停止计时，而不是继续使用无效时间值：

```c
struct timespec ts;
if (clock_gettime(CLOCK_MONOTONIC, &ts) == -1) {
    perror("clock_gettime");
    /* 在此处按程序结构处理错误 */
}
```
