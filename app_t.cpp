#include <iostream>
#include <vector>
#include <thread>
#include <queue>
#include <future>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>

class ThreadPool {
public:
    explicit ThreadPool(size_t numThreads);
    ~ThreadPool();

    // Add a new task to the queue
    template <typename Func, typename... Args>
    auto enqueue(Func&& func, Args&&... args)
        -> std::future<typename std::invoke_result_t<Func, Args...>>;

private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;

    std::mutex queueMutex;
    std::condition_variable condition;
    std::atomic<bool> stop;
};

// ==========================
// Constructor
// ==========================
ThreadPool::ThreadPool(size_t numThreads) : stop(false) {
    for (size_t i = 0; i < numThreads; ++i) {
        workers.emplace_back([this] {
            while (true) {
                std::function<void()> task;

                // Scoped lock for queue access
                {
                    std::unique_lock<std::mutex> lock(queueMutex);
                    condition.wait(lock, [this] { return stop || !tasks.empty(); });

                    if (stop && tasks.empty())
                        return;

                    task = std::move(tasks.front());
                    tasks.pop();
                }

                // Execute task outside lock
                task();
            }
        });
    }
}

// ==========================
// Destructor
// ==========================
ThreadPool::~ThreadPool() {
    stop = true;
    condition.notify_all();
    for (std::thread &worker : workers)
        if (worker.joinable())
            worker.join();
}

// ==========================
// Enqueue a task
// ==========================
template <typename Func, typename... Args>
auto ThreadPool::enqueue(Func&& func, Args&&... args)
    -> std::future<typename std::invoke_result_t<Func, Args...>> 
{
    using ReturnType = typename std::invoke_result_t<Func, Args...>;

    auto taskPtr = std::make_shared<std::packaged_task<ReturnType()>>(
        std::bind(std::forward<Func>(func), std::forward<Args>(args)...)
    );

    std::future<ReturnType> future = taskPtr->get_future();
    {
        std::unique_lock<std::mutex> lock(queueMutex);
        if (stop)
            throw std::runtime_error("ThreadPool is stopped");

        tasks.emplace([taskPtr]() { (*taskPtr)(); });
    }

    condition.notify_one();
    return future;
}

// ==========================
// Example Usage
// ==========================
int maintask() {
    ThreadPool pool(4); // Create 4 worker threads

    // Submit multiple tasks
    auto f1 = pool.enqueue([](int a, int b) {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        return a + b;
    }, 10, 20);

    auto f2 = pool.enqueue([](std::string msg) {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        return msg + " processed!";
    }, "Task 2");

    auto f3 = pool.enqueue([] {
        std::cout << "[Thread " << std::this_thread::get_id() << "] Hello from pool!\n";
    });

    auto f4 = pool.enqueue([](int n) {
        long long result = 1;
        for (int i = 1; i <= n; ++i) result *= i;
        return result;
    }, 10);

    // Retrieve results (futures)
    std::cout << "Result 1: " << f1.get() << "\n";
    std::cout << "Result 2: " << f2.get() << "\n";
    f3.get();
    std::cout << "Result 4: " << f4.get() << "\n";

    std::cout << "All tasks finished.\n";
    return 0;
}