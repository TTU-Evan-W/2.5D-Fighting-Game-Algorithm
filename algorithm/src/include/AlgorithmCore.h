#pragma once
/**
 * @file      AlgorithmCore.h
 * @author    Evan White
 * @date      11-22-2026
 * @brief     Header file for 'AlgorithmCore.cpp' -> see 'AlgorithmCore.cpp' for more information.
 */
#include "gamepad.h"
#include "GameState.h"
#include "GamepadHandler.h"
#include "TCPManager.h"

#define FRAME_LENGTH_PRESS 2
#define FRAME_LENGTH_RELEASE 2

enum chosen_alg : uint32_t {
	BruteForce,
	Genetic,
	QLearning
};

enum MoveType : uint8_t {
	LOW,
	MID,
	HIGH,
	OVERHEAD,
	THROW,
	NA,
	PARRY
};

class AlgorithmCore {
public:
	IJ2_MapPlayers map_data;
	MemUtil m_mem;
	GameState m_state;
	GamepadHandler* m_gamepad;

	// Initialize Algorithm
	AlgorithmCore(GamepadHandler& gamepad, int pID, const std::string& pName, chosen_alg chosenAlgorithm, bool botIsP1);
	virtual ~AlgorithmCore() = default;

	void run();
	void stop() noexcept;
	bool isReady() const noexcept;

	bool isRunning() const noexcept {
		return m_running.load(std::memory_order_relaxed);
	}

private:
	uint64_t m_currentInputs;
	std::atomic<bool> m_running{ false };
	std::thread           m_workerThread;
	uint32_t prevFrame = 0;
	chosen_alg m_algorithm;
	bool m_botIsP1;


	void processLoop();

	void processBruteForce();

	void processGenetic();

	void processQLearning();

};