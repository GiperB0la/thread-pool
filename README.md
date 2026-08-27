# thread_pool

A lightweight C++20 thread pool with `std::future` support.

## Features

- C++20
- Fixed-size worker pool
- Thread-safe task submission
- `std::future` results
- Arbitrary callables and arguments
- Move-only arguments and callables
- Exception propagation
- FIFO task queue
- Graceful shutdown
- CMake package support
- GoogleTest test suite

## Requirements

- C++20-compatible compiler
- CMake 3.16+
- GoogleTest 1.17.0 for tests

Tested with GCC and MSVC.

## Usage

```cpp
#include <thread_pool/ThreadPool.hpp>
#include <iostream>

int main()
{
    thread_pool::ThreadPool pool(4);

    auto future = pool.submit([](int a, int b) {
        return a + b;
    }, 10, 32);

    std::cout << future.get() << '\n';

    return 0;
}
```

Output:

```text
42
```

### Returning values

`submit()` returns a `std::future` containing the result of the task:

```cpp
auto future = pool.submit([] {
    return std::string("Hello from ThreadPool!");
});

std::cout << future.get() << '\n';
```

### Passing arguments

Arguments are forwarded to the callable:

```cpp
auto future = pool.submit(
    [](int a, int b) {
        return a * b;
    },
    6,
    7
);

std::cout << future.get() << '\n';
```

### Move-only arguments

Move-only arguments are supported:

```cpp
auto future = pool.submit(
    [](std::unique_ptr<int> value) {
        return *value;
    },
    std::make_unique<int>(42)
);

std::cout << future.get() << '\n';
```

### Move-only callables

Move-only callables are also supported:

```cpp
auto callable = [ptr = std::make_unique<int>(42)] {
    return *ptr;
};

auto future = pool.submit(std::move(callable));

std::cout << future.get() << '\n';
```

### Exception handling

Exceptions thrown inside tasks are propagated through `std::future`:

```cpp
auto future = pool.submit([]() -> int {
    throw std::runtime_error("Something went wrong");
});

try {
    future.get();
}
catch (const std::exception& e) {
    std::cout << e.what() << '\n';
}
```

An exception in one task does not terminate worker threads or prevent subsequent tasks from executing.

## Shutdown

The pool can be explicitly shut down:

```cpp
ThreadPool pool(4);

// Submit tasks...

pool.shutdown();
```

After `shutdown()`:

- New tasks are rejected.
- Tasks already in the queue are executed.
- Worker threads exit after the queue becomes empty.
- Calling `shutdown()` multiple times is safe.

The destructor automatically performs shutdown and waits for all worker threads to finish:

```cpp
{
    ThreadPool pool(4);

    pool.submit([] {
        // Work
    });
}

// All queued tasks have completed here.
```

## Thread Safety

Task submission is thread-safe and can be performed concurrently from multiple threads.

```cpp
ThreadPool pool(8);

std::vector<std::thread> producers;

for (int i = 0; i < 8; ++i) {
    producers.emplace_back([&pool] {
        for (int j = 0; j < 1000; ++j) {
            pool.submit([] {
                // Work
            });
        }
    });
}

for (auto& producer : producers) {
    producer.join();
}
```

Tasks are stored in a FIFO queue. With a single worker thread, execution order matches submission order.

With multiple workers, tasks execute concurrently, so completion order is naturally not guaranteed. Humanity continues to discover that parallelism makes ordering complicated.

## Building

Clone the repository:

```bash
git clone https://github.com/GiperB0la/thread-pool.git
cd thread-pool
```

Configure the project:

```bash
cmake -S . -B build
```

Build:

```bash
cmake --build build
```

For a Release build:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Running Tests

Tests are enabled by default.

```bash
cmake -S . -B build -DTHREAD_POOL_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

The test suite covers:

- Pool construction
- Task execution
- Return values
- Multiple argument types
- Move-only arguments
- Move-only callables
- Exception propagation
- FIFO ordering
- Concurrent execution
- Multiple worker threads
- Shutdown behaviour
- Destructor behaviour
- Large task queues
- Concurrent task submission
- Mixed task results

## Examples

Examples are enabled by default.

```bash
cmake -S . -B build -DTHREAD_POOL_BUILD_EXAMPLES=ON
cmake --build build
```

The example executable demonstrates:

- Basic task execution
- Arguments and return values
- `std::string` results
- Multiple tasks
- Exception propagation
- Explicit shutdown

Run:

### Linux

```bash
./build/thread_pool_example
```

### Windows

```powershell
.\build\Debug\thread_pool_example.exe
```

For a single-configuration generator, the executable may instead be located directly under `build/`.

## CMake Options

| Option | Default | Description |
|---|---:|---|
| `THREAD_POOL_BUILD_TESTS` | `ON` | Build GoogleTest tests |
| `THREAD_POOL_BUILD_EXAMPLES` | `ON` | Build example executable |
| `THREAD_POOL_INSTALL` | `ON` | Enable library installation |

For example:

```bash
cmake -S . -B build \
    -DTHREAD_POOL_BUILD_TESTS=OFF \
    -DTHREAD_POOL_BUILD_EXAMPLES=OFF
```

## Installation

The library provides CMake package configuration for use from another project.

Configure an installation:

```bash
cmake -S . -B build \
    -DCMAKE_INSTALL_PREFIX=/usr/local

cmake --build build
cmake --install build
```

Then use the package from another CMake project:

```cmake
find_package(thread_pool REQUIRED)

add_executable(my_app main.cpp)

target_link_libraries(my_app
    PRIVATE
        thread_pool::thread_pool
)
```

And include the library:

```cpp
#include <thread_pool/ThreadPool.hpp>
```

## Project Structure

```text
thread-pool/
├── include/
│   └── thread_pool/
│       └── ThreadPool.hpp
├── src/
│   └── ThreadPool.cpp
├── tests/
│   └── ThreadPoolTests.cpp
├── examples/
│   └── basic.cpp
├── cmake/
│   └── thread_poolConfig.cmake.in
└── CMakeLists.txt
```

## Design

The pool consists of:

- A fixed number of worker threads.
- A thread-safe FIFO task queue.
- A mutex protecting shared state.
- A condition variable used to wake workers.
- `std::packaged_task` for result and exception propagation.
- `std::future` for retrieving task results.

Workers wait until either a task becomes available or the pool begins shutting down.

During shutdown, workers continue processing queued tasks and exit only when the queue is empty.

## License

This project is licensed under the MIT License.

See [LICENSE](LICENSE) for details.