#include <thread_pool/ThreadPool.hpp>

#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

int main()
{
    thread_pool::ThreadPool pool(4);

    // Simple task
    auto hello = pool.submit([] {
        std::cout << "Hello from worker thread "
                  << std::this_thread::get_id()
                  << '\n';
    });

    hello.get();

    // Task with arguments and return value
    auto sum = pool.submit([](int a, int b) {
        return a + b;
    }, 10, 32);

    std::cout << "10 + 32 = " << sum.get() << '\n';

    // Task returning std::string
    auto message = pool.submit([] {
        return std::string("Hello from ThreadPool!");
    });

    std::cout << message.get() << '\n';

    // Multiple tasks
    std::vector<std::future<int>> futures;

    for (int i = 0; i < 10; ++i) {
        futures.push_back(pool.submit([i] {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            return i * i;
        }));
    }

    std::cout << "Results:\n";

    for (auto& future : futures) {
        std::cout << "  " << future.get() << '\n';
    }

    // Exception propagation through std::future
    auto failed = pool.submit([]() -> int {
        throw std::runtime_error("Something went wrong");
    });

    try {
        failed.get();
    }
    catch (const std::exception& e) {
        std::cout << "Caught exception: " << e.what() << '\n';
    }

    // Stop accepting new tasks.
    // Already queued tasks are completed before destruction.
    pool.shutdown();

    std::cout << "ThreadPool shutdown complete\n";

    return 0;
}