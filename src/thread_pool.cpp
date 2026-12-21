
#include "thread_pool.hpp"

#include <stdexcept>
#include <utility>

ThreadPool::ThreadPool(int threadCount, std::size_t queueSize)
    : stopping(false), maxQueueSize(queueSize) {

    if (threadCount <= 0 || queueSize == 0) {
        throw std::runtime_error("Invalid thread pool configuration");
    }

    for (int i = 0; i < threadCount; i++) {

        workers.emplace_back([this]() {

            while (true) {

                std::function<void()> task;

                {
                    std::unique_lock<std::mutex> lock(queueMutex);

                    condition.wait(lock, [this]() {
                        return stopping || !tasks.empty();
                    });

                    if (stopping && tasks.empty()) {
                        return;
                    }

                    task = std::move(tasks.front());
                    tasks.pop();
                }

                try {
                    task();
                }
                catch (...) {
                    // Keep the worker alive if a task fails
                }
            }
        });
    }
}

bool ThreadPool::enqueue(std::function<void()> task) {

    {
        std::lock_guard<std::mutex> lock(queueMutex);

        if (stopping || tasks.size() >= maxQueueSize) {
            return false;
        }

        tasks.push(std::move(task));
    }

    condition.notify_one();

    return true;
}

ThreadPool::~ThreadPool() {

    {
        std::lock_guard<std::mutex> lock(queueMutex);

        stopping = true;
    }

    condition.notify_all();

    for (std::thread& worker : workers) {

        if (worker.joinable()) {
            worker.join();
        }
    }
}
