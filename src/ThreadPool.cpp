#include <thread_pool/ThreadPool.hpp>

#include <stdexcept>
#include <utility>

namespace thread_pool
{
    ThreadPool::ThreadPool(std::size_t thread_count)
    {
        if (thread_count == 0) {
            throw std::invalid_argument(
                "ThreadPool requires at least one worker thread"
            );
        }

        threads_.reserve(thread_count);

        for (std::size_t i = 0; i < thread_count; ++i) {
            threads_.emplace_back(&ThreadPool::thread_loop, this);
        }
    }

    ThreadPool::~ThreadPool() noexcept
    {
        shutdown();

        for (std::thread& thread : threads_) {
            if (thread.joinable()) {
                thread.join();
            }
        }
    }

    void ThreadPool::shutdown()
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);

            if (stopping_) {
                return;
            }

            stopping_ = true;
        }

        cv_.notify_all();
    }

    void ThreadPool::thread_loop()
    {
        while (true) {
            std::unique_lock<std::mutex> lock(mutex_);

            cv_.wait(lock, [this]()
                {
                    return stopping_ || !tasks_.empty();
                });

            if (stopping_ && tasks_.empty()) {
                return;
            }

            auto task = std::move(tasks_.front());
            tasks_.pop();

            lock.unlock();

            task();
        }
    }

} // namespace thread_pool