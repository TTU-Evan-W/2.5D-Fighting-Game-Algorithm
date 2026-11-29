#pragma once
/**
 * @file      MemUtils.h
 * @author    Evan White
 * @date      10-19-2026
 * @brief     Header file for 'MemUtils.cpp' -> see 'MemUtils.cpp' for more information.
 */

#include <string>
#include <vector>

// Windows.h with bloat stripped
#define WIN32_LEAN_AND_MEAN
//#define NOMINMAX
#include <Windows.h>
#include <TlHelp32.h>
#include <cstdint>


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

// Bitwise operator flags for current match type
enum MatchTypeFlags : uint32_t {
    MATCH_NONE = 0,

    // =========================================================================
    // 1. INDIVIDUAL BIT FLAGS (The building blocks)
    // =========================================================================

    // --- Core Gameplay & Sequence Locks ---
    BIT_END_MATCH_SUBFLAG = 1u << 1,  // 0x00000002 (2)        - Turns on with End of Match
    BIT_ACTIVE_COMBAT = 1u << 2,  // 0x00000004 (4)        - Normal fighting state (players have control)
    BIT_TRANSITION_LOCK = 1u << 3,  // 0x00000008 (8)        - Replaces BIT_ACTIVE_COMBAT during Shield Break & Match End

    // --- End of Match Cutscene Counter Mask (Bits 4-7: values 16 to 240) ---
    MASK_EOM_CUTSCENE_COUNTER = 0x000000F0, // (240)               - Ticks from 0x10 up to 0xF0 during victory cutscene

    // --- Match Events ---
    BIT_SUPERMOVE_STARTUP = 1u << 8,  // 0x00000100 (256)      - Supermove freeze / startup active
    BIT_FIRST_HIT_LANDED = 1u << 10, // 0x00000400 (1024)     - First hit of the match connected
    BIT_ARENA_LOADED = 1u << 11, // 0x00000800 (2048)     - Fighters loaded in arena (off during intros/cinematics)
    BIT_END_OF_MATCH = 1u << 16, // 0x00010000 (65536)    - Match is over
    BIT_INTRO_CUTSCENE = 1u << 18, // 0x00040000 (262144)   - VS Intro dialogue/walk-in
    BIT_SUPERMOVE_CINEMATIC = 1u << 25, // 0x02000000 (33554432) - Supermove hit connected, cinematic playing

    // --- Mode-Specific Flags ---
    BIT_MODE_VS_OR_PRACTICE = 1u << 9,  // 0x00000200 (512)      - Always ON in Practice & VS, always OFF in Story
    BIT_MODE_LOCAL_VS_PRAC = BIT_MODE_VS_OR_PRACTICE, // Alias

    BIT_MODE_MULTIVERSE_TOWER = 1u << 13, // 0x00002000 (8192)     - Always ON in Multiverse Tower, always OFF in Story & Practice/VS

    BIT_MODE_STORY = 1u << 26, // 0x04000000 (67108864) - Always ON in Story Mode, always OFF in Practice & VS
    BIT_MODE_CAMPAIGN_PROGRESSION = BIT_MODE_STORY, // Alias


    // =========================================================================
    // 2. EXACT COMPOSITE STATES (Constructed from the bits above — 100% match to JSON)
    // =========================================================================

    // --- PRACTICE MODE ---
    STATE_PRACTICE_GAME = BIT_ARENA_LOADED | BIT_MODE_VS_OR_PRACTICE | BIT_ACTIVE_COMBAT, // 2564
    STATE_PRACTICE_SUPER_BEGIN = STATE_PRACTICE_GAME | BIT_SUPERMOVE_STARTUP,                    // 2820
    STATE_PRACTICE_SUPER_DODGE = STATE_PRACTICE_GAME,                                            // 2564
    STATE_PRACTICE_SUPER_DURING = STATE_PRACTICE_SUPER_BEGIN | BIT_SUPERMOVE_CINEMATIC,           // 33557252

    // --- VS MODE ---
    STATE_VS_INTRO_CUTSCENE = BIT_INTRO_CUTSCENE | BIT_MODE_VS_OR_PRACTICE,                   // 262656
    STATE_VS_BEFORE_FIRST_HIT = STATE_PRACTICE_GAME,                                            // 2564
    STATE_VS_AFTER_FIRST_HIT = STATE_VS_BEFORE_FIRST_HIT | BIT_FIRST_HIT_LANDED,               // 3588
    STATE_VS_SHIELD_BREAK = (STATE_VS_AFTER_FIRST_HIT & ~BIT_ACTIVE_COMBAT) | BIT_TRANSITION_LOCK, // 3592
    STATE_VS_SUPER_BEGIN = STATE_VS_AFTER_FIRST_HIT | BIT_SUPERMOVE_STARTUP,               // 3844
    STATE_VS_SUPER_DODGE = STATE_VS_AFTER_FIRST_HIT,                                       // 3588
    STATE_VS_SUPER_DURING = STATE_VS_SUPER_BEGIN | BIT_SUPERMOVE_CINEMATIC,                 // 33558276
    STATE_VS_END_OF_MATCH = STATE_VS_SHIELD_BREAK | BIT_END_OF_MATCH | BIT_END_MATCH_SUBFLAG, // 69130
    STATE_VS_END_OF_MATCH_MENU = STATE_VS_END_OF_MATCH | MASK_EOM_CUTSCENE_COUNTER,              // 69370

    // --- STORY MODE ---
    STATE_STORY_CINEMATIC = BIT_MODE_STORY,                                                 // 67108864
    STATE_STORY_BEFORE_FIRST_HIT = BIT_MODE_STORY | BIT_ARENA_LOADED | BIT_ACTIVE_COMBAT,          // 67110916
    STATE_STORY_AFTER_FIRST_HIT = STATE_STORY_BEFORE_FIRST_HIT | BIT_FIRST_HIT_LANDED,            // 67111940
    STATE_STORY_SHIELD_BREAK = (STATE_STORY_AFTER_FIRST_HIT & ~BIT_ACTIVE_COMBAT) | BIT_TRANSITION_LOCK, // 67111944
    STATE_STORY_SUPER_BEGIN = STATE_STORY_AFTER_FIRST_HIT | BIT_SUPERMOVE_STARTUP,            // 67112196
    STATE_STORY_SUPER_DODGE = STATE_STORY_AFTER_FIRST_HIT,                                    // 67111940
    STATE_STORY_SUPER_DURING = STATE_STORY_SUPER_BEGIN | BIT_SUPERMOVE_CINEMATIC,              // 100666628
    STATE_STORY_END_OF_MATCH = STATE_STORY_SHIELD_BREAK | BIT_END_OF_MATCH | BIT_END_MATCH_SUBFLAG // 67177482
};

enum BotSide : uint8_t {
    Bot_P1,
    Bot_P2
};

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
    char pad_DD8[0x9E8]; // Distance between 0x9E8 => 0x17C0 - 0xDD8 = 0x9E8
    uintptr_t stageInteractablePtr; // 0x17C0 (size = 8 bytes)

    bool isIdle() const { return stateFlags == 0; }
    bool isCrouching() const { return (stateFlags & 0x100) != 0 && (stateFlags & 0x4000) == 0; }
    bool isWalkBack() const { return stateFlags == 0x2001 && !isAirborne(); }
    bool isMoving() const { return (stateFlags & 0x2000) != 0 && !isAirborne() && (stateFlags & 0x4000) == 0; }
    bool isAirborne() const { return (stateFlags & 0x2000) != 0 && y > 12.0f; } // Use y (or z) > 12.0f for Superman float!
    bool isAttacking() const { return (stateFlags & 0x1000) != 0; }
    bool isBlocking() const { return (stateFlags & 0x800) != 0; } // Triggers when holding Back/Down-Back AND getting hit!
    bool isHitstun() const { return ((stateFlags & 0x4800) == 0x4000) && !isAttacking(); }
    bool isGroundedKD() const { return (stateFlags & 0xC) == 0xC; }
    bool canPerformStageAction() const { return stageInteractablePtr != 0; }
};

struct IJ2_GameInfoData {
    uint8_t  pad_0000[0x8];          // +0x00 to +0x07
    uint32_t matchTypeData;          // +0x08: MatchTypeFlags bitfield
    uint8_t  pad_000C[0x4];          // +0x0C to +0x0F (4-byte pad so isPaused hits +0x10)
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

    // --- Mode Checks ---
    bool isStoryMode() const {
        return (matchTypeData & BIT_MODE_STORY) != 0;
    }

    bool isVSOrPracticeMode() const {
        return (matchTypeData & BIT_MODE_VS_OR_PRACTICE) != 0;
    }

    bool isStoryCinematic() const {
        return matchTypeData == STATE_STORY_CINEMATIC; // Exactly 67108864 (Bit 26 only)
    }

    // --- Universal State Checks (Works in Practice, VS, AND Story!) ---
    bool canFightersAct() const {
        if (isPaused || matchTypeData == MATCH_NONE) return false;

        // True during normal fighting AND during the "Supermove Time to Dodge/Block" window!
        // Automatically turns FALSE during Supermove Startup/Cinematic, Shield Break, Intro, and End of Match.
        const uint32_t freezeBits = BIT_SUPERMOVE_STARTUP | BIT_SUPERMOVE_CINEMATIC |
            BIT_TRANSITION_LOCK | BIT_END_OF_MATCH |
            BIT_INTRO_CUTSCENE;
        return (matchTypeData & BIT_ACTIVE_COMBAT) && !(matchTypeData & freezeBits);
    }

    bool inActiveFight() const {
        if (isPaused || matchTypeData == MATCH_NONE) return false;
        return (matchTypeData & BIT_ACTIVE_COMBAT);
    }

    bool isShieldBreakActive() const {
        // True for 3592 (VS) and 67111944 (Story), but false when BIT_END_OF_MATCH is also set
        return (matchTypeData & BIT_TRANSITION_LOCK) && !(matchTypeData & BIT_END_OF_MATCH);
    }

    bool isSupermoveFrozen() const {
        // True during both "Supermove begin" and "Supermove during", false during "Time to Dodge/Block"
        return (matchTypeData & (BIT_SUPERMOVE_STARTUP | BIT_SUPERMOVE_CINEMATIC)) != 0;
    }

    bool isEndOfMatchCutscene() const {
        // Checks if End of Match is active and the cutscene counter bits (0xF0) are between 0 and 0xF0
        uint32_t counter = matchTypeData & MASK_EOM_CUTSCENE_COUNTER;
        return (matchTypeData & BIT_END_OF_MATCH) && (counter > 0 && counter < MASK_EOM_CUTSCENE_COUNTER);
    }

    bool isEndOfMatchMenu() const {
        return (matchTypeData & BIT_END_OF_MATCH) &&
            ((matchTypeData & MASK_EOM_CUTSCENE_COUNTER) == MASK_EOM_CUTSCENE_COUNTER);
    }
};

struct IJ2_PlayerInfoData {
    char      pad_0000[0x20];       // 0x00 to 0x1F
    uintptr_t objPtr;               // +0x20 (8 bytes) -> Handle / Pointer to PlayerEntity!
    uint32_t  handleIndex;          // +0x28 (4 bytes) -> Used by GetObj to verify object is alive
    uint32_t  handleSerial;         // +0x2C (4 bytes) -> Serial number check
    char      pad_0030[0x58];       // 0x88 - 0x30 = 0x58
    uintptr_t gamemodePtr;          // 0x88 (size = 8 bytes)                            | char[40] | 
    char pad_0090[0x30];            // Distance between 0x30 => 0xC0 - 0x90 = 0x30      
    uintptr_t fighterNamePtr;       // 0xC0 (size = 8 bytes)                            | char[64] | 
    char pad_00C8[0x1F0];           // Distance between 0x1F0 => 0x2B8 - 0xC8 = 0x1F0   
    int32_t moveId_1;               // 0x2B8 -> Shows first move in a combo (or basic hit even)
    int32_t moveId_2;               // 0x2BC -> Shows second move in a combo (or basic hit even)
    int32_t moveId_3;               // 0x2C0 -> Shows third move in a combo (or basic hit even)
    int32_t moveId_4;               // 0x2C4 -> Shows third move in a combo (or basic hit even)
    int32_t moveId_5;               // 0x2C8 -> Shows third move in a combo (or basic hit even)
    int32_t moveId_6;               // 0x2CC -> Shows third move in a combo (or basic hit even)
    int32_t currentMove;            // 0x2D0 -> tells you if you should be looking at moveId_1, moveId_2, or moveId_3 etc.
    //                                 (1 = moveId_1, 2 = moveId_2, 3 = moveId_3, 4 = moveId_4, 5 = look at moveId_5 + moveId_6)
    char pad_02D4[0x60];           // Distance between 0x60 => 0x334 - 0x2D4 = 0x60
    float meter;           // 0x334 -> 0.25 is one bar full, 0.5 is two bars full, 0.75 is three bars full, 1.0 is all bars full (SM available)
};
#pragma pack(pop) // Restore default packing

struct IJ2_MapPlayers {
    IJ2_GameInfoData gameInfo;
    IJ2_PlayerEntity p1;
    IJ2_PlayerInfoData p1Info;
    IJ2_PlayerEntity p2;
    IJ2_PlayerInfoData p2Info;

    std::string p1SpecialMoveName;
    std::string p2SpecialMoveName;
};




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