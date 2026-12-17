# ThreadPool 中的 C++ 知识整理

本文整理了一个线程池 `enqueue()` 函数涉及的主要 C++ 知识。示例代码可参考：

- [`ThreadPool.h`](/home/zertify/cs_learning_labs/ThreadPool-C++/ThreadPool/ThreadPool.h)

核心声明：

```cpp
template<class F, class... Args>
auto enqueue(F&& f, Args&&... args)
    -> std::future<typename std::result_of<F(Args...)>::type>;
```

现代 C++ 建议使用：

```cpp
template<class F, class... Args>
auto enqueue(F&& f, Args&&... args)
    -> std::future<std::invoke_result_t<F, Args...>>;
```

这段代码的意义是：

> 接收任意可调用对象和任意数量的参数，将任务提交到线程池，并返回一个可用于获取结果的 `future`。

## 1. 函数模板

普通函数要求参数类型固定，例如：

```cpp
int add(int a, int b)
{
    return a + b;
}
```

函数模板允许参数类型在调用时推导：

```cpp
template<class T>
T max_value(T a, T b)
{
    return a > b ? a : b;
}

int x = max_value(1, 2);
double y = max_value(1.5, 2.5);
```

线程池中的模板参数是：

- `F`：可调用对象的类型，例如普通函数或 lambda。
- `Args...`：函数参数的类型集合。

函数模板解决了“线程池不能只执行一种固定函数”的问题。

## 2. 可变参数模板

```cpp
template<class F, class... Args>
```

其中 `Args...` 是类型参数包，可以表示零个或多个类型：

```cpp
enqueue(task);              // 零个参数
enqueue(task, 10);          // 一个参数
enqueue(task, 10, 20);      // 两个参数
enqueue(task, "hello", 3.5); // 不同类型的参数
```

函数参数也使用了参数包：

```cpp
Args&&... args
```

其中：

- `Args...` 是参数类型包。
- `args...` 是参数值包。

使用末尾的 `...` 时称为包展开：

```cpp
std::forward<Args>(args)... 
```

它会展开为多个参数，等价于概念上的：

```cpp
std::forward<Arg1>(arg1),
std::forward<Arg2>(arg2),
// ...
```

可变参数模板是算法题中很少用到、但在线程池中常见的功能。

## 3. 万能引用与完美转发

在模板中：

```cpp
F&& f
Args&&... args
```

类型为 `T&&` 时，如果 `T` 是模板参数，则它是万能引用。它既可能接收左值，也可能接收右值。

```cpp
pool.enqueue(add, 10, 20); // add 是左值，10 和 20 是右值
pool.enqueue([] { return 42; }); // lambda 是右值
```

使用 `std::forward` 可以在继续传递参数时尽量保留参数原来的左值或右值属性：

```cpp
std::forward<F>(f)
std::forward<Args>(args)...
```

对于算法题，可以暂时理解为：

> “把参数高效地继续传给真正执行任务的地方，避免不必要的拷贝。”

## 4. 尾置返回类型与 `auto`

普通函数写法：

```cpp
int add(int a, int b);
```

尾置返回类型写法：

```cpp
auto add(int a, int b) -> int;
```

二者通常等价。

线程池中的任务可能返回不同类型：

```cpp
pool.enqueue([] { return 100; });       // int
pool.enqueue([] { return 3.14; });       // double
pool.enqueue([] { return std::string("ok"); }); // std::string
pool.enqueue([] { std::cout << "done"; }); // void
```

因此不能只把 `enqueue()` 固定声明为 `int` 或 `void`。

代码使用尾置返回类型，让返回类型可以依据 `F` 和 `Args...` 推导：

```cpp
std::future<任务的返回类型>
```

例如：

```cpp
auto result = pool.enqueue(
    [](int a, int b) {
        return a + b;
    },
    10,
    20
);

int sum = result.get(); // 30
```

由于 lambda 返回 `int`，所以返回的是 `std::future<int>`。

如果任务没有返回值：

```cpp
auto result = pool.enqueue([] {
    std::cout << "任务完成\n";
});

result.wait();
```

此时返回的是 `std::future<void>`。

## 5. 类型萃取与返回类型推导

旧式写法：

```cpp
typename std::result_of<F(Args...)>::type
```

含义是：

> 编译期推导调用 `F(Args...)` 后得到的返回类型。

例如：

```cpp
F = [](int, int) { return 0; }
Args = int, int
F(Args...) = lambda(int, int)
返回类型 = int
```

现代 C++ 推荐：

```cpp
std::invoke_result_t<F, Args...>
```

因此：

```cpp
std::future<std::invoke_result_t<F, Args...>>
```

表示：

> 按照传入参数类型调用任务后，将返回值包装在 `future` 中。

`std::result_of` 在 C++17 中已弃用，在 C++20 中移除。

## 6. `typename` 与依赖类型

```cpp
typename std::result_of<F(Args...)>::type
```

由于 `F` 和 `Args...` 是模板参数，编译器需要先确定模板实例化后的具体类型。

`typename` 明确告诉编译器：

> `::type` 表示一个类型名称，而不是变量或静态成员。

现代写法中的：

```cpp
std::invoke_result_t<F, Args...>
```

已经隐藏了这种依赖类型的复杂写法。

## 7. 可调用对象与 `std::function`

线程池内部统一保存任务：

```cpp
std::queue<std::function<void()> > tasks;
```

`std::function<void()>` 表示：

> 保存一个接收零个参数、执行后不返回值的可调用对象。

普通函数、lambda 和绑定对象都可以放入：

```cpp
std::function<void()> task1 = [] {
    std::cout << "hello";
};

std::function<void()> task2 = std::bind(add, 1, 2);
```

线程池会把带参数的任务包装成一个无参数任务：

```cpp
tasks.emplace([task]() {
    (*task)();
});
```

这样工作线程只需要执行统一形式的 `task()`。

## 8. Lambda 表达式

lambda 是一个可被就地定义的匿名函数：

```cpp
auto add = [](int a, int b) {
    return a + b;
};
```

线程池中常见的捕获形式：

```cpp
[this] { /* 使用当前 ThreadPool 对象 */ }
[task]() { (*task)(); } // 使用局部任务指针
```

方括号中的捕获列表决定 lambda 可以访问哪些外部变量：

- `[x]`：按值捕获 `x`
- `[&x]`：按引用捕获 `x`
- `[this]`：捕获当前对象指针
- `[=]`：按值捕获外部变量
- `[&]`：按引用捕获外部变量

算法题中 lambda 常用于排序规则和局部辅助函数。

## 9. 智能指针与共享所有权

线程池使用：

```cpp
std::make_shared<std::packaged_task<return_type()>>
```

这是共享所有权智能指针 `std::shared_ptr`。

它适合这种场景：

- 提交函数需要保存任务并获取 future。
- 任务也需要放入队列，等待工作线程执行。
- 队列和提交函数都可能持有任务。

```cpp
auto task = std::make_shared<...>(...);
```

只要还有一个持有者存在，任务对象就不会销毁。

## 10. `packaged_task` 与 `future`

`packaged_task` 可以把一个可调用对象包装成异步任务：

```cpp
std::packaged_task<int()> task([] {
    return 42;
});

std::future<int> result = task.get_future();

task(); // 实际执行任务

int value = result.get(); // 等待并取得 42
```

其中：

- `task()`：执行任务。
- `get_future()`：获取任务的异步结果对象。
- `future.get()`：等待任务完成并取得返回值。
- 任务抛出的异常也会通过 `future` 传出。
- 如果任务不返回值，类型为 `std::future<void>`。

线程池用 `packaged_task` 保存任务，并把结果交给调用方。

## 11. `std::bind` 与参数绑定

```cpp
std::bind(std::forward<F>(f), std::forward<Args>(args)...)
```

`std::bind` 可以保存可调用对象和参数：

```cpp
auto bound = std::bind(add, 10, 20);

bound(); // 等价于 add(10, 20)
```

线程池先保存任务和参数，再把任务包装成无参数形式：

```cpp
f(args...)                  // 原始调用
bind(f, args...)            // 保存后的可调用对象
bind(f, args...)()          // 无参数调用，执行 f(args...)
```

这样 `packaged_task<return_type()>` 就只需要执行一个零参数任务。

## 12. 多线程与互斥锁

线程池中多个线程可能同时访问任务队列：

- 提交线程向队列加入任务。
- 工作线程从队列取出任务。

代码使用互斥锁保护队列：

```cpp
std::unique_lock<std::mutex> lock(queue_mutex);
tasks.emplace(...);
```

互斥锁的作用是保证同一时刻只有一个线程进入临界区：

```text
线程 A 修改任务队列
线程 B 等待锁
线程 A 解锁
线程 B 获得锁并继续
```

常见互斥工具：

- `std::mutex`
- `std::lock_guard`
- `std::unique_lock`

算法题很少接触多线程，但核心概念是：

> 多个线程同时访问数据时，需要互斥保护。

## 13. 条件变量

工作线程不能一直循环检查任务是否存在，否则会浪费 CPU。

线程池使用条件变量让线程等待：

```cpp
condition.wait(lock, [this] {
    return this->stop || !this->tasks.empty();
});
```

含义是：

- 队列为空且线程池未停止：继续等待。
- 队列有任务：取出一个任务并执行。
- 线程池停止且队列为空：退出工作线程。

提交任务时：

```cpp
condition.notify_one();
```

唤醒一个等待中的工作线程。

线程池停止时：

```cpp
condition.notify_all();
```

唤醒所有工作线程，使它们退出。

## 14. `std::move`

移动可以避免不必要的拷贝：

```cpp
task = std::move(tasks.front());
```

拷贝和移动的区别：

```cpp
// 拷贝：保留原对象，并复制内容
std::string b = a;

// 移动：把资源所有权转交给新对象
std::string b = std::move(a);
```

移动后原对象仍然有效，但不应该再依赖其原来的数据。

对于不需要复制或复制成本较高的对象，移动通常更高效。

## 15. 工作线程与线程生命周期

工作线程保存在：

```cpp
std::vector<std::thread> workers;
```

创建线程：

```cpp
workers.emplace_back([this] {
    // 工作线程循环
});
```

析构线程池时：

```cpp
for (std::thread& worker : workers)
{
    worker.join();
}
```

`join()` 表示：

> 当前线程等待工作线程结束，然后回收其资源。

线程池析构时通常先停止线程，再唤醒所有线程，最后逐个 `join()`。

## 推荐学习顺序

如果目标是能够读懂这个线程池，建议按这个顺序学习：

1. 普通函数与引用
2. Lambda 表达式
3. `std::function`
4. 函数模板
5. 可变参数模板
6. 右值引用与 `std::forward`
7. `std::future`、`std::promise` 与 `packaged_task`
8. `std::thread`
9. `std::mutex`
10. `std::condition_variable`
11. 智能指针
12. 模板类型萃取与 `invoke_result_t`

对于算法题，最先掌握的是：

- 普通函数
- Lambda
- 模板
- 引用
- 类
- 常用 STL 容器

对于当前线程池，最关键的六组知识是：

```text
函数模板
可变参数模板
万能引用与完美转发
Lambda 与 std::function
packaged_task 与 future
线程、互斥锁与条件变量
```
