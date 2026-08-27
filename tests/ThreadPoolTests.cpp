#include <thread_pool/ThreadPool.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace std::chrono_literals;

namespace
{

using thread_pool::ThreadPool;

// -----------------------------------------------------------------------------
// Construction
// -----------------------------------------------------------------------------

TEST(ThreadPoolTest, RejectsZeroThreads)
{
    EXPECT_THROW(
        ThreadPool pool(0),
        std::invalid_argument
    );
}

TEST(ThreadPoolTest, CreatesPoolWithOneThread)
{
    EXPECT_NO_THROW(
        ThreadPool pool(1);
    );
}

TEST(ThreadPoolTest, CreatesPoolWithMultipleThreads)
{
    EXPECT_NO_THROW(
        ThreadPool pool(8);
    );
}

// -----------------------------------------------------------------------------
// Basic task execution
// -----------------------------------------------------------------------------

TEST(ThreadPoolTest, ExecutesTask)
{
    ThreadPool pool(2);

    auto future = pool.submit([] {
        return 42;
    });

    EXPECT_EQ(future.get(), 42);
}

TEST(ThreadPoolTest, ExecutesVoidTask)
{
    ThreadPool pool(2);

    std::atomic<bool> executed = false;

    auto future = pool.submit([&executed] {
        executed = true;
    });

    future.get();

    EXPECT_TRUE(executed);
}

TEST(ThreadPoolTest, ExecutesMultipleTasks)
{
    ThreadPool pool(4);

    constexpr int task_count = 100;

    std::atomic<int> counter = 0;
    std::vector<std::future<void>> futures;

    futures.reserve(task_count);

    for (int i = 0; i < task_count; ++i) {
        futures.push_back(pool.submit([&counter] {
            ++counter;
        }));
    }

    for (auto& future : futures) {
        future.get();
    }

    EXPECT_EQ(counter.load(), task_count);
}

// -----------------------------------------------------------------------------
// Arguments and return values
// -----------------------------------------------------------------------------

TEST(ThreadPoolTest, PassesArguments)
{
    ThreadPool pool(2);

    auto future = pool.submit(
        [](int a, int b) {
            return a + b;
        },
        10,
        32
    );

    EXPECT_EQ(future.get(), 42);
}

TEST(ThreadPoolTest, PassesMultipleArguments)
{
    ThreadPool pool(2);

    auto future = pool.submit(
        [](int a, double b, const std::string& c) {
            return std::to_string(a) + ":" +
                   std::to_string(b) + ":" +
                   c;
        },
        10,
        3.14,
        std::string("test")
    );

    EXPECT_EQ(future.get(), "10:3.140000:test");
}

TEST(ThreadPoolTest, ReturnsDifferentTypes)
{
    ThreadPool pool(4);

    auto int_future = pool.submit([] {
        return 42;
    });

    auto string_future = pool.submit([] {
        return std::string("hello");
    });

    auto double_future = pool.submit([] {
        return 3.14;
    });

    EXPECT_EQ(int_future.get(), 42);
    EXPECT_EQ(string_future.get(), "hello");
    EXPECT_DOUBLE_EQ(double_future.get(), 3.14);
}

// -----------------------------------------------------------------------------
// Move semantics
// -----------------------------------------------------------------------------

TEST(ThreadPoolTest, MovesArguments)
{
    ThreadPool pool(2);

    auto future = pool.submit(
        [](std::unique_ptr<int> value) {
            return *value;
        },
        std::make_unique<int>(42)
    );

    EXPECT_EQ(future.get(), 42);
}

TEST(ThreadPoolTest, MovesCallable)
{
    ThreadPool pool(2);

    auto callable = [value = std::make_unique<int>(42)] {
        return *value;
    };

    auto future = pool.submit(std::move(callable));

    EXPECT_EQ(future.get(), 42);
}

// -----------------------------------------------------------------------------
// Exceptions
// -----------------------------------------------------------------------------

TEST(ThreadPoolTest, PropagatesException)
{
    ThreadPool pool(2);

    auto future = pool.submit([]() -> int {
        throw std::runtime_error("test error");
    });

    EXPECT_THROW(
        future.get(),
        std::runtime_error
    );
}

TEST(ThreadPoolTest, PreservesExceptionMessage)
{
    ThreadPool pool(2);

    auto future = pool.submit([]() -> int {
        throw std::runtime_error("expected message");
    });

    try {
        future.get();
        FAIL() << "Expected std::runtime_error";
    }
    catch (const std::runtime_error& e) {
        EXPECT_STREQ(e.what(), "expected message");
    }
    catch (...) {
        FAIL() << "Unexpected exception type";
    }
}

TEST(ThreadPoolTest, ExceptionInOneTaskDoesNotStopWorkers)
{
    ThreadPool pool(2);

    auto failed = pool.submit([] {
        throw std::runtime_error("failure");
    });

    auto successful = pool.submit([] {
        return 42;
    });

    EXPECT_THROW(
        failed.get(),
        std::runtime_error
    );

    EXPECT_EQ(successful.get(), 42);

    auto another = pool.submit([] {
        return 1337;
    });

    EXPECT_EQ(another.get(), 1337);
}

// -----------------------------------------------------------------------------
// Queue behaviour
// -----------------------------------------------------------------------------

TEST(ThreadPoolTest, ExecutesAllQueuedTasks)
{
    ThreadPool pool(4);

    constexpr int task_count = 10000;

    std::atomic<int> counter = 0;
    std::vector<std::future<void>> futures;

    futures.reserve(task_count);

    for (int i = 0; i < task_count; ++i) {
        futures.push_back(pool.submit([&counter] {
            ++counter;
        }));
    }

    for (auto& future : futures) {
        future.get();
    }

    EXPECT_EQ(counter.load(), task_count);
}

TEST(ThreadPoolTest, PreservesSingleWorkerTaskOrder)
{
    ThreadPool pool(1);

    constexpr int task_count = 100;

    std::vector<int> execution_order;
    std::mutex order_mutex;

    std::vector<std::future<void>> futures;
    futures.reserve(task_count);

    for (int i = 0; i < task_count; ++i) {
        futures.push_back(pool.submit([&, i] {
            std::lock_guard<std::mutex> lock(order_mutex);
            execution_order.push_back(i);
        }));
    }

    for (auto& future : futures) {
        future.get();
    }

    ASSERT_EQ(execution_order.size(), task_count);

    for (int i = 0; i < task_count; ++i) {
        EXPECT_EQ(execution_order[i], i);
    }
}

// -----------------------------------------------------------------------------
// Concurrency
// -----------------------------------------------------------------------------

TEST(ThreadPoolTest, ExecutesTasksConcurrently)
{
    ThreadPool pool(4);

    std::atomic<int> active_tasks = 0;
    std::atomic<int> max_active_tasks = 0;

    std::vector<std::future<void>> futures;

    for (int i = 0; i < 8; ++i) {
        futures.push_back(pool.submit([
            &active_tasks,
            &max_active_tasks
        ] {
            const int active = ++active_tasks;

            int current_max = max_active_tasks.load();

            while (
                active > current_max &&
                !max_active_tasks.compare_exchange_weak(
                    current_max,
                    active
                )
            ) {
            }

            std::this_thread::sleep_for(50ms);

            --active_tasks;
        }));
    }

    for (auto& future : futures) {
        future.get();
    }

    EXPECT_GT(max_active_tasks.load(), 1);
}

TEST(ThreadPoolTest, UsesMultipleWorkerThreads)
{
    ThreadPool pool(4);

    std::mutex mutex;
    std::condition_variable cv;

    std::vector<std::thread::id> thread_ids;

    constexpr int task_count = 100;
    std::atomic<int> active_tasks{0};

    std::vector<std::future<void>> futures;
    futures.reserve(task_count);

    for (int i = 0; i < task_count; ++i) {
        futures.push_back(pool.submit([&] {
            {
                std::lock_guard<std::mutex> lock(mutex);
                thread_ids.push_back(std::this_thread::get_id());
            }

            ++active_tasks;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            --active_tasks;
        }));
    }

    for (auto& future : futures) {
        future.get();
    }

    std::sort(thread_ids.begin(), thread_ids.end());
    thread_ids.erase(
        std::unique(thread_ids.begin(), thread_ids.end()),
        thread_ids.end()
    );

    EXPECT_GT(thread_ids.size(), 1);
}

// -----------------------------------------------------------------------------
// Shutdown
// -----------------------------------------------------------------------------

TEST(ThreadPoolTest, ShutdownStopsAcceptingTasks)
{
    ThreadPool pool(2);

    pool.shutdown();

    EXPECT_THROW(
        pool.submit([] {
            return 42;
        }),
        std::runtime_error
    );
}

TEST(ThreadPoolTest, ShutdownIsIdempotent)
{
    ThreadPool pool(2);

    EXPECT_NO_THROW(pool.shutdown());
    EXPECT_NO_THROW(pool.shutdown());
    EXPECT_NO_THROW(pool.shutdown());
}

TEST(ThreadPoolTest, ShutdownCompletesQueuedTasks)
{
    std::atomic<int> counter = 0;

    {
        ThreadPool pool(4);

        constexpr int task_count = 1000;

        for (int i = 0; i < task_count; ++i) {
            pool.submit([&counter] {
                ++counter;
            });
        }

        pool.shutdown();
    }

    EXPECT_EQ(counter.load(), 1000);
}

TEST(ThreadPoolTest, ShutdownDoesNotCancelQueuedTasks)
{
    ThreadPool pool(1);

    std::atomic<int> counter = 0;

    auto first = pool.submit([&counter] {
        std::this_thread::sleep_for(50ms);
        ++counter;
    });

    auto second = pool.submit([&counter] {
        ++counter;
    });

    auto third = pool.submit([&counter] {
        ++counter;
    });

    pool.shutdown();

    first.get();
    second.get();
    third.get();

    EXPECT_EQ(counter.load(), 3);
}

TEST(ThreadPoolTest, SubmitAfterShutdownAlwaysFails)
{
    ThreadPool pool(4);

    pool.shutdown();

    for (int i = 0; i < 100; ++i) {
        EXPECT_THROW(
            pool.submit([] {}),
            std::runtime_error
        );
    }
}

// -----------------------------------------------------------------------------
// Destruction
// -----------------------------------------------------------------------------

TEST(ThreadPoolTest, DestructorWaitsForTasks)
{
    std::atomic<bool> finished = false;

    {
        ThreadPool pool(2);

        pool.submit([&finished] {
            std::this_thread::sleep_for(100ms);
            finished = true;
        });
    }

    EXPECT_TRUE(finished);
}

TEST(ThreadPoolTest, DestructorExecutesAllQueuedTasks)
{
    std::atomic<int> counter = 0;

    {
        ThreadPool pool(4);

        for (int i = 0; i < 1000; ++i) {
            pool.submit([&counter] {
                ++counter;
            });
        }
    }

    EXPECT_EQ(counter.load(), 1000);
}

// -----------------------------------------------------------------------------
// Stress tests
// -----------------------------------------------------------------------------

TEST(ThreadPoolTest, HandlesLargeNumberOfTasks)
{
    ThreadPool pool(8);

    constexpr int task_count = 100000;

    std::atomic<long long> result = 0;

    std::vector<std::future<void>> futures;
    futures.reserve(task_count);

    for (int i = 0; i < task_count; ++i) {
        futures.push_back(pool.submit([&result, i] {
            result.fetch_add(i, std::memory_order_relaxed);
        }));
    }

    for (auto& future : futures) {
        future.get();
    }

    const long long expected =
        static_cast<long long>(task_count - 1) * task_count / 2;

    EXPECT_EQ(result.load(), expected);
}

TEST(ThreadPoolTest, HandlesConcurrentSubmit)
{
    ThreadPool pool(8);

    constexpr int producer_count = 8;
    constexpr int tasks_per_producer = 1000;

    std::atomic<int> counter = 0;

    std::vector<std::vector<std::future<void>>> futures(
        producer_count
    );

    std::vector<std::thread> producers;
    producers.reserve(producer_count);

    for (int producer = 0; producer < producer_count; ++producer) {
        futures[producer].reserve(tasks_per_producer);

        producers.emplace_back([
            &pool,
            &counter,
            &futures,
            producer
        ] {
            for (int i = 0; i < tasks_per_producer; ++i) {
                futures[producer].push_back(
                    pool.submit([&counter] {
                        ++counter;
                    })
                );
            }
        });
    }

    for (auto& producer : producers) {
        producer.join();
    }

    for (auto& producer_futures : futures) {
        for (auto& future : producer_futures) {
            future.get();
        }
    }

    EXPECT_EQ(
        counter.load(),
        producer_count * tasks_per_producer
    );
}

TEST(ThreadPoolTest, HandlesMixedTaskResults)
{
    ThreadPool pool(8);

    std::vector<std::future<int>> futures;

    for (int i = 0; i < 1000; ++i) {
        futures.push_back(pool.submit([i] {
            if (i % 10 == 0) {
                std::this_thread::sleep_for(1ms);
            }

            return i * i;
        }));
    }

    for (int i = 0; i < 1000; ++i) {
        EXPECT_EQ(futures[i].get(), i * i);
    }
}

} // namespace