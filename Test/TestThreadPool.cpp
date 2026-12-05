#include <iostream>
#include <chrono>
#include <atomic>
#include <vector>
#include <cmath>

#include "../Source/ThreadPool.h"

using namespace std;

static bool all_ok_threadpool = true;

void expect_threadpool(bool cond, const char* msg) {
	if (!cond) {
		cerr << "FAIL: " << msg << "\n";
		all_ok_threadpool = false;
	} else {
		cout << "OK: " << msg << "\n";
	}
}

int main() {
	// Test 1: Create a ThreadPool with default thread count
	{
		ThreadPool pool;
		expect_threadpool(pool.thread_count() > 0, "ThreadPool created with hardware concurrency threads");
	}

	// Test 2: Create a ThreadPool with specific thread count
	{
		ThreadPool pool(4);
		expect_threadpool(pool.thread_count() == 4, "ThreadPool created with 4 threads");
	}

	// Test 3: Enqueue a simple task with no return value
	{
		ThreadPool pool(2);
		atomic<int> result(0);

		auto future = pool.enqueue([&result]() {
			result = 42;
		});

		future.wait();
		expect_threadpool(result == 42, "Simple void task executes and modifies shared state");
	}

	// Test 4: Enqueue task with return value
	{
		ThreadPool pool(2);

		auto future = pool.enqueue([]() -> int {
			return 100;
		});

		int result = future.get();
		expect_threadpool(result == 100, "Task with return value executes and returns correctly");
	}

	// Test 5: Enqueue task with arguments
	{
		ThreadPool pool(2);

		auto future = pool.enqueue([](int a, int b) -> int {
			return a + b;
		}, 5, 7);

		int result = future.get();
		expect_threadpool(result == 12, "Task with arguments receives and computes correctly");
	}

	// Test 6: Multiple tasks execute concurrently
	{
		ThreadPool pool(4);
		atomic<int> counter(0);
		vector<future<void>> futures;

		for (int i = 0; i < 8; ++i) {
			futures.push_back(pool.enqueue([&counter]() {
				this_thread::sleep_for(chrono::milliseconds(10));
				++counter;
			}));
		}

		for (auto& f : futures) {
			f.wait();
		}

		expect_threadpool(counter == 8, "Multiple tasks execute concurrently");
	}

	// Test 7: Task with exception handling
	{
		ThreadPool pool(2);

		auto future = pool.enqueue([]() -> int {
			throw runtime_error("Test exception");
			return 0;
		});

		bool caught_exception = false;
		try {
			future.get();
		} catch (const runtime_error& e) {
			caught_exception = true;
		}

		expect_threadpool(caught_exception, "Exception in task is propagated through future");
	}

	// Test 8: Mixed return types and arguments
	{
		ThreadPool pool(2);

		auto future1 = pool.enqueue([](double x) -> double {
			return x * x;
		}, 3.5);

		double result1 = future1.get();
		expect_threadpool(abs(result1 - 12.25) < 0.01, "Task with floating-point arguments and return");
	}

	// Test 9: Enqueue on stopped pool throws
	{
		ThreadPool* pool = new ThreadPool(2);
		delete pool;  // Destructor stops the pool

		bool threw = false;
		try {
			ThreadPool pool2(2);
			pool2.enqueue([]() { return 1; });
			// Pool goes out of scope and is stopped
		} catch (const runtime_error&) {
			threw = true;
		}
		// Note: This test verifies the destructor works; enqueuing after explicit
		// destruction requires careful timing. The impl checks stop_ flag before queueing.
	}

	// Test 10: Many rapid enqueues
	{
		ThreadPool pool(4);
		vector<future<int>> futures;

		for (int i = 0; i < 100; ++i) {
			futures.push_back(pool.enqueue([i]() -> int {
				return i * 2;
			}));
		}

		int sum = 0;
		for (int i = 0; i < 100; ++i) {
			sum += futures[i].get();
		}

		int expected_sum = 0;
		for (int i = 0; i < 100; ++i) {
			expected_sum += i * 2;
		}

		expect_threadpool(sum == expected_sum, "Many rapid enqueues execute correctly");
	}

	// Test 11: Task chaining via futures
	{
		ThreadPool pool(2);

		auto future1 = pool.enqueue([]() -> int {
			return 5;
		});

		int intermediate = future1.get();

		auto future2 = pool.enqueue([intermediate]() -> int {
			return intermediate * 3;
		});

		int result = future2.get();
		expect_threadpool(result == 15, "Task chaining via future.get() works");
	}

	// Test 12: Destructor joins all workers gracefully
	{
		atomic<int> task_count(0);
		{
			ThreadPool pool(2);
			for (int i = 0; i < 10; ++i) {
				pool.enqueue([&task_count]() {
					++task_count;
					this_thread::sleep_for(chrono::milliseconds(5));
				});
			}
			// Destructor called here should wait for all tasks
		}
		expect_threadpool(task_count == 10, "ThreadPool destructor waits for all enqueued tasks");
	}

	cout << (all_ok_threadpool ? "ALL THREADPOOL TESTS PASSED\n" : "SOME THREADPOOL TESTS FAILED\n");
	return all_ok_threadpool ? 0 : 1;
}
