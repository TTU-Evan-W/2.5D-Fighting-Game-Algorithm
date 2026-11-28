#pragma once
/**
 * @file      AlgorithmCore.h
 * @author    Evan White
 * @date      11-22-2026
 * @brief     Header file for 'AlgorithmCore.cpp' -> see 'AlgorithmCore.cpp' for more information.
 */
#include "GameState.h"
#include "GamepadHandler.h"
#include "Snapshot.h"
#include "Action.h"
#include "Genetic.h"
#include "QLearning.h"
#include "manage_map.h"

#define FRAME_LENGTH_PRESS 2
#define FRAME_LENGTH_RELEASE 2

enum chosen_alg : uint32_t {
	alg_BruteForce,
	alg_Genetic,
	alg_QLearning
};

// enum MoveType : uint8_t {
// 	LOW,
// 	MID,
// 	HIGH,
// 	OVERHEAD,
// 	THROW,
// 	NA,
// 	PARRY
// };

class AlgorithmCore {
public:
	IJ2_MapPlayers map_data;
	MemUtil m_mem;
	GameState m_state;
	GamepadHandler* m_gamepad;

	// Initialize Algorithm
	AlgorithmCore(GamepadHandler& gamepad, int pID, const std::string& pName, chosen_alg chosenAlgorithm, 
		bool botIsP1, const std::unordered_map<uint64_t, Move>& botMoves, const std::unordered_map<uint64_t, Move>& oppMoves,
		bool isTraining);
	virtual ~AlgorithmCore() = default;

	void run();
	void stop() noexcept;
	bool isReady() const noexcept;

	bool isRunning() const noexcept {
		return m_running.load(std::memory_order_relaxed);
	}

private:
	const std::unordered_map<uint64_t, Move>& m_botMoves;
	const std::unordered_map<uint64_t, Move>& m_oppMoves;

	uint64_t m_currentInputs;
	std::atomic<bool> m_running{ false };
	std::thread           m_workerThread;
	uint32_t prevFrame = 0;
	chosen_alg m_algorithm;
	bool m_botIsP1;

	//LoadedActions m_loaded;
	std::deque<Token> m_queue;
	Token m_current;
	int m_phase = 0;
	bool m_playing = false;
	bool m_facingRight = true;

	std::unique_ptr<Genetic> m_genetic;
	std::unique_ptr<QLearning> m_q;

	uint32_t m_trialStart = 0;
	float m_prevMyHp = 1.0f, m_prevOppHp = 1.0f;
	bool m_inTrial = false;
	uint32_t m_oppMoveStartFrame = 0;
	int32_t m_prevOppMoveId = 0;


	void processLoop();

	void processBruteForce();

	void processGenetic();

	void processQLearning();

	void playInput();

	void buildSnapshot(Snapshot& s);

	void process(const FrameInput& in); // Process all 3 algorithms

	void abortMove();

	bool wasInterrupted() const;

	float computeFitness(float myHp, float oppHp, uint32_t start, uint32_t end) const;
};