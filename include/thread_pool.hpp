
#ifndef THREAD_POOL_HPP
#define THREAD_POOL_HPP

#include <thread>
#include <vector>
#include <queue>
#include <functional>
#include <mutex>
#include <condition_variable>
#include <cstddef>

class ThreadPool {

private:
    std::vector<std::thread> workers;

    std::queue<std::function<void()>> tasks;

    std::mutex queueMutex;

    std::condition_variable condition;

    bool stopping;

    std::size_t maxQueueSize;

public:
    ThreadPool(int threadCount, std::size_t queueSize);

    ~ThreadPool();

    bool enqueue(std::function<void()> task);
};

#endif
