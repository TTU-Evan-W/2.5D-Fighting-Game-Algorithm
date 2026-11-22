#pragma once
/**
 * @file      AlgorithmCore.h
 * @author    Evan White
 * @date      10-19-2026
 * @brief     Header file for 'AlgorithmCore.cpp' -> see 'AlgorithmCore.cpp' for more information.
 */
#include "gamepad.h"
#include "GameState.h"

class AlgorithmCore {
public:
	IJ2_MapPlayers* map_data;
	MemUtil m_mem;
	GameState gameState;

	// Initialize Algorithm
	AlgorithmCore(Gamepad& gamepad, );
};