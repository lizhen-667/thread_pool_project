# Thread Pool 学习项目

这是一个面向操作系统与并发编程的学习项目。当前内容通过 C 和 POSIX API 的小实验，逐步理解进程、线程、共享数据、同步和线程创建开销，为后续使用 C++ 实现线程池，并将其用于 Web Server 做准备。

> **项目状态：** 当前仓库以基础实验为主，尚未实现 C++ 线程池或 Web Server。项目名代表学习目标，而不是已经完成的功能。

## 学习目标

- 理解进程和线程的区别，以及它们对内存和资源的使用方式。
- 认识数据竞争，学会用互斥锁保护共享状态。
- 熟悉线程创建、等待和资源回收的基本流程。
- 将这些基础概念迁移到 C++ 的 `std::thread`、`std::mutex`、`std::condition_variable` 等工具，为构建线程池打基础。

## 实验路线

| 实验 | 内容 | 重点 |
| --- | --- | --- |
| Lab 1 | `fork()` 创建子进程并观察全局变量 | 进程隔离、`fork()` 返回值、父子进程等待 |
| Lab 2 | 两个线程并发递增共享计数器 | 共享数据、数据竞争、非原子操作 |
| Lab 3 | 使用 `pthread_mutex_t` 保护计数器 | 临界区、互斥锁、同步 |
| Lab 4 | 比较 `fork()`/`waitpid()` 与 `pthread_create()`/`pthread_join()` | 进程和线程的创建、等待与回收开销 |

Lab 2 的无同步共享计数器存在数据竞争；实际输出可能变化，不能把某一次结果当成固定预期。Lab 4 是逐个创建并等待，不是并发吞吐量测试，测量结果也会受到操作系统调度和机器负载影响。

## 目录结构

```text
thread_pool_project/
├── README.md
└── os_thread_labs/
    ├── lab1/
    │   ├── fork_isolation.c
    │   └── lab1-notes.md
    ├── lab2/
    │   ├── thread_race.c
    │   └── lab2-notes.md
    ├── lab3/
    │   └── thread_mutex.c
    └── lab4/
        ├── cost_comapre.c
        └── lab4-review-notes.md
```

## 环境要求

- Linux 或 WSL 等支持 POSIX API 的环境
- GCC
- pthread（Linux 系统通常随系统 C 库提供）

`fork()` 和 pthread API 属于 POSIX 环境，不是原生 Windows API。编译 pthread 程序时使用 `-pthread`。

## 编译和运行

在 `thread_pool_project` 目录下执行：

```bash
# Lab 1：进程隔离
gcc -Wall -Wextra -o os_thread_labs/lab1/fork_isolation \
    os_thread_labs/lab1/fork_isolation.c
./os_thread_labs/lab1/fork_isolation

# Lab 2：数据竞争
gcc -Wall -Wextra -pthread -o os_thread_labs/lab2/thread_race \
    os_thread_labs/lab2/thread_race.c
./os_thread_labs/lab2/thread_race

# Lab 3：互斥锁
gcc -Wall -Wextra -pthread -o os_thread_labs/lab3/thread_mutex \
    os_thread_labs/lab3/thread_mutex.c
./os_thread_labs/lab3/thread_mutex

# Lab 4：进程与线程创建/等待开销对比
gcc -Wall -Wextra -pthread -o os_thread_labs/lab4/cost_comapre \
    os_thread_labs/lab4/cost_comapre.c
./os_thread_labs/lab4/cost_comapre
```

编译会在各实验目录下生成可执行文件。项目的 `.gitignore` 已忽略这些实验二进制文件。

## 面向 C++ 线程池的后续学习路线

完成现有实验后，可以按以下顺序继续：

1. 用 C++ RAII 管理线程和互斥锁资源，熟悉 `std::thread`、`std::mutex`。
2. 实现一个线程安全的任务队列，使用 `std::condition_variable` 让工作线程在队列为空时等待。
3. 实现线程池的启动、提交任务、停止和析构流程，重点处理关闭时的唤醒与线程回收。
4. 使用 `std::packaged_task` 和 `std::future` 支持有返回值的任务。
5. 编写测试覆盖并发提交、任务异常、停止期间提交等边界情况。
6. 将线程池接入 Web Server，将网络连接或请求处理任务提交给线程池，并测量吞吐量和延迟。

建议每一步先保证正确性，再通过基准测试比较性能；不要仅凭“线程比进程轻”就推断整个服务器一定更快。
