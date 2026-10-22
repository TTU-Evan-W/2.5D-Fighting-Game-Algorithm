#pragma once
/**
 * @file      MemUtils.cpp
 * @author    Evan White
 * @date      10-19-2026
 * @brief     Header file for 'MemUtils.cpp' -> see 'MemUtils.cpp' for more information.
 */

#include <string>
#include <vector>

// Windows.h with bloat stripped
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <TlHelp32.h>


struct player {
	float x;
	float y;
	float health;
};

struct MapPlayers {
	player p1;
	player p2;
};

class MemUtil
{
private:
	HANDLE hProcess;

	uintptr_t moduleBaseAddress;

	uintptr_t player2Pointer;
	uintptr_t player2Address;

	uintptr_t PointerChainToAddress(std::vector<uintptr_t> intVector);

public:
	bool isProcessOpen;
	bool isBaseAddressValid;

	// Call when a program is selected
	MemUtil(const int pID, const std::string pName); 
	
	// Call at our program/algorithm close
	~MemUtil(); 

	// Use to get the base address of a specific module (like "Injustice2.exe")
	uintptr_t GetModuleBaseAddress(DWORD procId, const std::wstring& modName);

	// Call every frame
	MapPlayers readPlayerDataInjustice();
};