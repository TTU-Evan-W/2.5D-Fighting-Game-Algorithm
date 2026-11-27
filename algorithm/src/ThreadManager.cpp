/**
 * @file      ThreadManager.cpp
 * @author    Evan White
 * @date      10-19-2026
 * @brief     Contains the implementation of the ThreadManager class, which provides functionality for 
				managing threads in C++. This class allows for the creation, management, and sleeping 
				of threads.
 */

#include "include/ThreadManager.h"

ThreadManager::ThreadManager()
{
	threads = std::vector<THREAD>(); // Initialize the vector of threads
}

ThreadManager::~ThreadManager()
{
	// Make sure all threads finish before a program closes
	for (auto& thread : threads) {
		if (thread.joinable()) {
			thread.join(); // Wait for the thread to finish
		}
	}
}

void ThreadManager::Sleep_NS(int duration)
{
	SLEEP_FOR(SLEEP_NS(duration)); // Sleep for the specified duration in nanoseconds
}

void ThreadManager::Sleep_US(int duration)
{
	SLEEP_FOR(SLEEP_US(duration)); // Sleep for the specified duration in microseconds
}

void ThreadManager::Sleep_MS(int duration)
{
	SLEEP_FOR(SLEEP_MS(duration)); // Sleep for the specified duration in milliseconds
}

void ThreadManager::Sleep_S(int duration)
{
	SLEEP_FOR(SLEEP_S(duration)); // Sleep for the specified duration in seconds
}

