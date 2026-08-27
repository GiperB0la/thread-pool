#pragma once
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace thread_pool
{
    class ThreadPool
    {
    public:
        explicit ThreadPool(std::size_t thread_count);
        ~ThreadPool() noexcept;

        ThreadPool(const ThreadPool&) = delete;
        ThreadPool& operator=(const ThreadPool&) = delete;

        ThreadPool(ThreadPool&&) = delete;
        ThreadPool& operator=(ThreadPool&&) = delete;

    public:
        template<typename F, typename... Args>
        [[nodiscard]]
        std::future<std::invoke_result_t<F, Args...>> submit(F&& f, Args&&... args);
        void shutdown();

    private:
        void thread_loop();

    private:
        std::vector<std::thread> threads_;
        std::mutex mutex_;
        std::condition_variable cv_;
        std::queue<std::function<void()>> tasks_;
        bool stopping_ = false;
    };

    template<typename F, typename... Args>
    [[nodiscard]]
    std::future<std::invoke_result_t<F, Args...>> ThreadPool::submit(F&& f, Args&&... args)
    {
        using ReturnType = std::invoke_result_t<F, Args...>;

        auto task = std::make_shared<std::packaged_task<ReturnType()>>(
            [func = std::forward<F>(f),
            ...args = std::forward<Args>(args)]() mutable -> ReturnType
            {
                return std::invoke(
                    std::move(func),
                    std::move(args)...
                );
            }
        );

        std::future<ReturnType> future = task->get_future();

        {
            std::lock_guard<std::mutex> lock(mutex_);

            if (stopping_) {
                throw std::runtime_error("ThreadPool is stopped");
            }

            tasks_.emplace([task]()
                {
                    (*task)();
                });
        }

        cv_.notify_one();

        return future;
    }

} // namespace thread_pool