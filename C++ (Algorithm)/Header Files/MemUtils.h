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


// If we ever decide to write memory (DWORD writeAccess = PROCESS_VM_WRITE + PROCESS_VM_OPERATION;)
#define writeAccess PROCESS_VM_WRITE + PROCESS_VM_OPERATION


#define F_NAN(number) std::isnan(number) || std::isinf(number) || number < -999999.0f || number > 999999.0f


#pragma region Pointers Injustice
// Outdated since the find of a static pointer to the GameInfo which leads to this.
// #define INJ_P2 {0x04346970, 0x108, 0x1420, 0x1498, 0x3F8, 0xD0, 0xB0, 0}

#define IJ2_GAMEINFO { 0x4186538, 0x0}
#pragma endregion

#pragma region Pointers Mortal Kombat

#pragma endregion



#pragma pack(push, 1) // Force comipler to not add padding between struct members
struct IJ2_PlayerEntity {
    char pad_0000[0x430]; // Distance between 0x174 => 0x430 - 0x2BC = 0x174
    float x;             // 0x430
    float y;             // 0x434
    float z;             // 0x438
    char pad_043C[0x5F8];   // Distance between 0x5F8 => 0xA34 - 0x43C = 0x5F8
    uint32_t stateFlags; // 0xA34 
    /*Can also do this
    char/uint8_t  pad_A38[0xA44 - 0xA38]; // 12 bytes (0xC) of padding*/
    char pad_0A38[0xC];   // Distance between 0xC => 0xA44 - 0xA38 = 0xC
    float health;        // 0xA44
    char pad_0A48[0x388];   // Distance between 0x388 => 0xDD0 - 0xA48 = 0x388
    uintptr_t special_move_script; // 0xDD0 (size = 8 bytes) (Dereference twice [[obj + 0xDD0] + 0x0] and get ex: "ST_LogKick")
    char pad_DD8[0x1]; // Additional Pad

    bool isIdle() const { return stateFlags == 0; }
    bool isCrouching() const { return (stateFlags & 0x100) != 0 && (stateFlags & 0x4000) == 0; }
    bool isWalkBack() const { return stateFlags == 0x2001 && !isAirborne(); }
    bool isMoving() const { return (stateFlags & 0x2000) != 0 && !isAirborne() && (stateFlags & 0x4000) == 0; }
    bool isAirborne() const { return (stateFlags & 0x2000) != 0 && y > 12.0f; } // Use y (or z) > 12.0f for Superman float!
    bool isAttacking() const { return (stateFlags & 0x1000) != 0; }
    bool isBlocking() const { return (stateFlags & 0x800) != 0; } // Triggers when holding Back/Down-Back AND getting hit!
    bool isHitstun() const { return ((stateFlags & 0x4800) == 0x4000) && !isAttacking(); }
    bool isGroundedKD() const { return (stateFlags & 0xC) == 0xC; }
};

struct IJ2_GameInfoData {
    uint8_t  pad_0000[0x10];
    int32_t  isPaused;          // +0x10: 0 = running, 1 = paused
    int32_t  pauseReason;       // +0x14: 0x200 = pause menu, 7 = script freeze
    uint8_t  pad_0018[0x88];      // +0x18 to +0x9F (136 bytes)
    uint32_t simFrame;          // +0xA0: 60 FPS simulation frame counter
    uint8_t  pad_00A4[0x50];      // +0xA4 to +0xF4 (80 bytes)
    uint32_t isInMenus;          // +0xF4: 1 if in the menus
    uint8_t  pad_00F8[0x1D8];     // +0xF8 to +0x2CF (472 bytes)
    uint32_t elapsedSeconds;    // +0x2D0: Match timer (counts up from 0 every second)
    uint8_t pad_02D4[0xD3C];    // +0x2D4 to +0x100F (3388 bytes)
    uintptr_t p1InfoPtr;        // +0x1010: Pointer to Player 1 info structure
    uintptr_t p2InfoPtr;        // +0x1018: Pointer to Player 2 info structure
};

struct IJ2_PlayerInfoData {
    char      pad_0000[0x20];      // 0x00 to 0x1F
    uintptr_t objPtr;              // +0x20 (8 bytes) -> Is this player's PlayerEntity address!
    uint32_t  handleIndex;         // +0x28 (4 bytes) -> Used by GetObj to verify object is alive
    uint32_t  handleSerial;        // +0x2C (4 bytes) -> Serial number check
    char      pad_0030[0x58];      // 0x88 - 0x30 = 0x58
    uintptr_t gamemodePtr;      // 0x88 (size = 8 bytes)                            | char[40] | 
    char pad_0090[0x30];        // Distance between 0x30 => 0xC0 - 0x90 = 0x30      
    uintptr_t fighterNamePtr;   // 0xC0 (size = 8 bytes)                            | char[64] | 
    char pad_00C8[0x1F0];       // Distance between 0x1F0 => 0x2B8 - 0xC8 = 0x1F0   
    int32_t moveId;             // 0x2B8                                            |          | 
};

struct IJ2_MapPlayers {
    IJ2_GameInfoData gameInfo;
    IJ2_PlayerEntity p1;
    IJ2_PlayerInfoData p1Info;
    IJ2_PlayerEntity p2;
    IJ2_PlayerInfoData p2Info;
};
#pragma pack(pop) // Restore default packing



class MemUtil
{
private:
	HANDLE hProcess;

	uintptr_t moduleBaseAddress;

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
    bool readPlayerDataInjustice(IJ2_MapPlayers& gameMap);
};