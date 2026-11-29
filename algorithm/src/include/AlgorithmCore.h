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
#include "Brain.h"
#include "Trainer.h"
#include "manage_map.h"

#include <atomic>
#include <memory>
#include <thread>
#include <vector>

enum chosen_alg : uint32_t {
	alg_BruteForce,
	alg_Genetic,
	alg_QLearning
};

// Reads one frame through MemUtil into a RawState (port of MemoryReader in gamestate.py)
class MemReader : public GameReader {
public:
	MemReader(MemUtil& mem, IJ2_MapPlayers& map, bool botIsP1) : m_mem(mem), m_map(map), m_botIsP1(botIsP1) {}
	bool read(RawState& out) override;

private:
	MemUtil& m_mem;
	IJ2_MapPlayers& m_map;
	bool m_botIsP1;
	float m_hpMax[2] = { 1e-6f, 1e-6f };   // largest health seen per player: health becomes 0..1

	Fighter fighter(int idx, const IJ2_PlayerEntity& ent, const IJ2_PlayerInfoData& info,
		const std::string& specialMoveName);
};

// Sends button masks to the GamepadHandler thread
class HandlerPad : public GamePad {
public:
	explicit HandlerPad(GamepadHandler& handler) : m_handler(handler) {}
	void apply(uint64_t mask) override { m_handler.setInput(mask); }

private:
	GamepadHandler& m_handler;
};

class AlgorithmCore {
public:
	IJ2_MapPlayers map_data;
	MemUtil m_mem;
	GameState m_state;
	GamepadHandler* m_gamepad;

	// Initialize Algorithm
	// botMoves / oppMoves: loadCharacterMoves(...) maps. They must outlive this object (MainWindow members).
	// isTraining: true = learn and autosave to MODEL_DIR; false = play the saved model.
	AlgorithmCore(GamepadHandler& gamepad, int pID, const std::string& pName, chosen_alg chosenAlgorithm,
		bool botIsP1, const std::unordered_map<uint64_t, Move>& botMoves, const std::unordered_map<uint64_t, Move>& oppMoves,
		bool isTraining);
	virtual ~AlgorithmCore();

	void run();
	void stop() noexcept;   // while training, the checkpoint and the final model are saved before it returns
	bool isReady() const noexcept;

	bool isRunning() const noexcept {
		return m_running.load(std::memory_order_relaxed);
	}

private:
	const std::unordered_map<uint64_t, Move>& m_botMoves;
	const std::unordered_map<uint64_t, Move>& m_oppMoves;

	std::atomic<bool> m_running{ false };
	std::thread           m_workerThread;
	chosen_alg m_algorithm;
	bool m_botIsP1;
	bool m_isTraining;

	std::vector<Action> m_actions;      // built from m_botMoves, same list and order as the Python version
	std::unique_ptr<Brain> m_brain;     // CPUAlgorithm, Genetic or QLearning
	MemReader m_reader;
	HandlerPad m_pad;

	void processLoop();
};