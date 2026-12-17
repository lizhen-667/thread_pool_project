# Thread Pool 学习项目

这是一个面向操作系统与并发编程的学习项目。项目先通过 C 和 POSIX API 的小实验理解进程、线程、共享数据、同步和线程创建开销，再使用 C++ 实现一个线程池（`ThreadPool_realize/`）。后续目标是将线程池用于 Web Server。

> **项目状态：** 已完成 C/POSIX 基础实验和 C++ 线程池（`ThreadPool_realize/`），Web Server 尚未实现。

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
├── os_thread_labs/
│   ├── lab1/
│   │   ├── fork_isolation.c
│   │   └── lab1-notes.md
│   ├── lab2/
│   │   ├── thread_race.c
│   │   └── lab2-notes.md
│   ├── lab3/
│   │   └── thread_mutex.c
│   └── lab4/
│       ├── cost_comapre.c
│       └── lab4-review-notes.md
└── ThreadPool_realize/
    ├── ThreadPool.h              # 线程池声明与实现（头文件）
    ├── TestThread.cpp            # 线程池测试程序
    ├── TestThread                # 编译生成的可执行文件
    ├── ThreadPool-C++-知识整理.md # enqueue 涉及的 C++ 知识笔记
    └── .vscode/
        ├── tasks.json            # VS Code g++ 编译任务（-pthread）
        └── launch.json           # VS Code 调试配置
```

### ThreadPool_realize 目录说明

- `ThreadPool.h`：线程池核心实现。`ThreadPool(size_t numThreads)` 创建并启动指定数量的工作线程；`enqueue(F&& f, Args&&... args)` 提交任意可调用对象及其参数，返回 `std::future` 以获取任务结果；工作线程通过 `std::mutex` 和 `std::condition_variable` 等待并取出任务队列中的任务；析构函数设置停止标志、唤醒所有线程并 `join` 回收。
- `TestThread.cpp`：测试入口，创建一个 4 线程的线程池并提交 10 个任务，每个任务休眠 1 秒后打印执行它的线程 ID。
- `ThreadPool-C++-知识整理.md`：整理 `enqueue` 中模板、完美转发、`std::packaged_task`、`std::future` 等知识点。
- `.vscode/`：VS Code 下的编译与调试配置，适用于单文件调试。`TestThread` 是编译产物，不应提交到仓库。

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

### 启动线程池

线程池是头文件实现，使用时包含 `ThreadPool.h` 即可。需要 C++11 及以上标准（推荐 `-std=c++17`）并链接 pthread：

```bash
# 编译测试程序
g++ -std=c++17 -Wall -pthread -o ThreadPool_realize/TestThread \
    ThreadPool_realize/TestThread.cpp

# 运行
./ThreadPool_realize/TestThread
```

在 `ThreadPool_realize` 目录下也可以直接执行：

```bash
cd ThreadPool_realize
g++ -std=c++17 -pthread -o TestThread TestThread.cpp
./TestThread
```

线程池的启动方式是：构造 `ThreadPool` 对象时即启动工作线程，随后通过 `enqueue()` 提交任务，对象析构时自动停止并回收所有线程。

```cpp
#include "ThreadPool.h"

int main() {
    ThreadPool pool(4);                       // 创建并启动 4 个工作线程

    auto future = pool.enqueue([](int x) {    // 提交任务，返回 future
        return x * 2;
    }, 21);

    int result = future.get();                // 等待并获取结果：42
    return 0;                                 // pool 析构，等待剩余任务完成并 join 线程
}
```

测试程序预期输出类似（线程 ID 与任务执行顺序不固定）：

```text
Task 0 executed by thread140123...
Task 1 executed by thread140124...
...
```

`TestThread.cpp` 中 `main` 在提交任务后休眠 3 秒再返回，`pool` 析构时仍会等待剩余任务执行完毕并回收线程。若在 VS Code 中打开 `TestThread.cpp`，可通过 `Terminal > Run Build Task` 使用 `.vscode/tasks.json` 中的 g++ 任务编译，再按 F5 调试。

## 面向 C++ 线程池的后续学习路线

完成现有实验后，可以按以下顺序继续：

1. 用 C++ RAII 管理线程和互斥锁资源，熟悉 `std::thread`、`std::mutex`。
2. 实现一个线程安全的任务队列，使用 `std::condition_variable` 让工作线程在队列为空时等待。
3. 实现线程池的启动、提交任务、停止和析构流程，重点处理关闭时的唤醒与线程回收。
4. 使用 `std::packaged_task` 和 `std::future` 支持有返回值的任务。
5. 编写测试覆盖并发提交、任务异常、停止期间提交等边界情况。
6. 将线程池接入 Web Server，将网络连接或请求处理任务提交给线程池，并测量吞吐量和延迟。

建议每一步先保证正确性，再通过基准测试比较性能；不要仅凭“线程比进程轻”就推断整个服务器一定更快。
