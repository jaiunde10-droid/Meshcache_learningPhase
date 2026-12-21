
#include "thread_pool.hpp"

#include <stdexcept>
#include <utility>

ThreadPool::ThreadPool(int threadCount) {

    if (threadCount <= 0) {
        throw std::runtime_error("Thread count must be positive");
    }

    stopping = false;

    // Create worker threads
    for (int i = 0; i < threadCount; i++) {

        workers.emplace_back([this]() {

            while (true) {

                std::function<void()> task;

                {
                    std::unique_lock<std::mutex> lock(queueMutex);

                    // Wait until a task arrives or shutdown begins
                    condition.wait(lock, [this]() {
                        return stopping || !tasks.empty();
                    });

                    // Exit if shutdown has started and no tasks remain
                    if (stopping && tasks.empty()) {
                        return;
                    }

                    // Take the next task
                    task = std::move(tasks.front());

                    tasks.pop();
                }

                // Execute task outside the queue lock
                try {
                    task();
                }
                catch (...) {
                    // Keep the worker alive if a task throws
                }
            }
        });
    }
}

void ThreadPool::enqueue(std::function<void()> task) {

    {
        std::lock_guard<std::mutex> lock(queueMutex);

        if (stopping) {
            throw std::runtime_error("Thread pool is stopping");
        }

        tasks.push(std::move(task));
    }

    // Wake one waiting worker
    condition.notify_one();
}

ThreadPool::~ThreadPool() {

    {
        std::lock_guard<std::mutex> lock(queueMutex);

        stopping = true;
    }

    // Wake all workers
    condition.notify_all();

    // Wait for every worker to finish
    for (std::thread& worker : workers) {

        if (worker.joinable()) {
            worker.join();
        }
    }
}
