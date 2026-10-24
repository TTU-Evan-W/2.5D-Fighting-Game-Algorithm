#pragma once
/**
 * @file      ThreadManager.h
 * @author    Evan White
 * @date      10-22-2026
 * @brief     Header file for 'ThreadManager.cpp' -> see 'ThreadManager.cpp' for more information.
 */

#include <chrono>
#include <thread>
#include <vector>

#pragma region Defines_THREADMANAGER

#define CURRENT std::this_thread

#define SLEEP_NS std::chrono::nanoseconds
#define SLEEP_US std::chrono::microseconds
#define SLEEP_MS std::chrono::milliseconds
#define SLEEP_S std::chrono::seconds

#define SLEEP_FOR(duration) std::this_thread::sleep_for(duration)

#define THREAD std::thread

#pragma endregion

class ThreadManager
{
private:
	std::vector<THREAD> threads; // Vector to hold all the threads


public:
	// Public members and methods:

	ThreadManager();
	~ThreadManager();

	void Sleep_NS(int duration);
	void Sleep_US(int duration);
	void Sleep_MS(int duration);
	void Sleep_S(int duration);

	// Method to create a new thread.
	// Ex: createLooseThread([](int x) { /* code to run in thread */ });
	// Ex: createLooseThread(sum, 5, 10); // where sum is a function that takes two integers
	template <typename Function, typename... Args>
	void createLooseThread(Function&& func, Args&&... args);
};

template<typename Function, typename ...Args>
inline void ThreadManager::createLooseThread(Function&& func, Args && ...args)
{
	{
		THREAD newThread(std::forward<Function>(func), std::forward<Args>(args)...);
		threads.emplace_back(newThread); // Store the thread in the vector
		newThread.detach(); // Detach the thread to allow it to run independently
	}
}
