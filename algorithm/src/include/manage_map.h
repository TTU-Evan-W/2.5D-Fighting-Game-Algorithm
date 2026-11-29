#pragma once
/**
 * @file      manage_map.h
 * @brief     Loads standard_mappings.json and character move JSONs, and builds the 64-bit move key
 *            from "moveKey bit mapping.xlsx" so a move read from memory can be looked up.
 *
 * Key layout (bit 0 here is "bit 1" in the sheet):
 *   bits  0-35  move slots 1-6, 6 bits each, slot 1 lowest. Each slot holds the 6-bit code of a
 *               standard input (MoveDEC in standard_mappings.json). 0 = empty slot.
 *   bits 36-41  special move code: the 6-bit code given to a lookup_name. 0 = none.
 *   bits 42-47  duplicate number: when two moves share a key (Back Throw and Forward Throw share
 *               the lookup_name MoveListThrow), the later move keeps the plain key, so a lookup from
 *               memory finds it, and the earlier one is kept under the same key with a duplicate
 *               number here. Memory never produces these bits, so lookups are unchanged, but every
 *               move stays in the map (the bot's action list needs all of them).
 *   bits 48-63  unassigned
 *
 * A move's key comes from its lookup_name if it has one, otherwise from its command_mappings.
 *
 * How to use:
 *   loadStandardMappings("json_files/standard_mappings.json");             // once
 *   auto botMoves = loadCharacterMoves("json_files/batman_moves_with_binary.json");
 *   auto oppMoves = loadCharacterMoves("json_files/batman_moves_with_binary.json");
 *   ...pass botMoves / oppMoves wherever you like, then:
 *   MoveType cat = categoryFromMemory(oppMoves, ids, currentMove, script);
 *
 * The code tables behind the keys are global (shared by every character) and are filled only by
 * the two load functions. Load before the algorithm thread starts; reading from several threads
 * afterwards is safe. Only load again while no algorithm is running.
 */

#include <climits>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "move_type.h"

namespace movekey {
    constexpr int      SLOT_BITS = 6;
    constexpr int      SLOT_COUNT = 6;
    constexpr int      SPECIAL_SHIFT = 36;
    constexpr int      DUP_SHIFT = 42;       // duplicate number for moves that share a key
    constexpr uint64_t CODE_MASK = 0x3F;     // 6 bits
    constexpr uint8_t  MAX_CODE = 63;       // codes run 1..63, 0 means empty
    constexpr uint32_t THROW_BUTTON = 0x22;     // upper half of any throw code (0x22xxxx)
    constexpr int      UNLIMITED_RANGE = INT_MAX;  // max_range -1 in the JSON (projectiles)
}

// Frame data for one move (missing or null values in the JSON stay 0)
struct FrameData {
    int startup = 0;
    int active = 0;
    int recovery = 0;
    int blockAdvantage = 0;
    int hitAdvantage = 0;
    int cancelAdvantage = 0;
    bool canCancel = false;          // true when the JSON has a cancel_advantage
};

// One move from a character JSON
struct Move {
    std::string name;                // move_name
    std::string lookupName;          // lookup_name, empty for move-id attacks
    std::string category;            // JSON group: basic_attacks, combo_attacks, special_moves, ...
    std::string command;             // the notation string, e.g. "B+1,1,2"

    MoveType type = NA;
    double damagePercent = 0.0;      // "damage" exactly as in the JSON
    float maxRange = -1.0f;          // "max_range" exactly as in the JSON (-1 = unlimited or unknown)

    // Brute force fields (CPU_Brute_AGL), filled from the values above
    bool in_air_required = false;    // "air_move": true (nested combos inherit it)
    int range = 0;                   // max_range rounded; -1 -> UNLIMITED_RANGE; missing/null -> 0
    int blockDamage = 0;             // "block_damage" rounded (0 when the JSON has none)
    bool isThrow = false;            // type is Throw
    int startupFrames = 0;           // same as frames.startup
    int damage = 0;                  // damagePercent rounded

    FrameData frames;

    bool meterBurnAvailable = false; // "can_meter_burn"
    bool isParry = false;            // "parry": true, or type Parry

    std::vector<uint32_t> commands;  // command_mappings decimals in order: what the bot presses
    uint64_t key = 0;                // 0 = cannot be identified from memory
    int order = 0;                   // position in the JSON file (the action list keeps file order)
};

using MoveMap = std::unordered_map<uint64_t, Move>;   // key -> move

// ---- Loading ----
// standard_mappings.json: call once, before any character. Throws std::runtime_error on a bad file.
void loadStandardMappings(const std::string& filename);
// A character's moves, keyed. Moves that get no key (e.g. no lookup_name and no mappings) are left
// out; when two moves share a key both are kept (see bits 42-47). Problems go to std::cerr. Throws on a bad file.
MoveMap loadCharacterMoves(const std::string& filename);

// ---- Memory -> move ----
// moveIds = moveId_1..6, currentMove = the selector (how many slots to use),
// script = the special_move_script string ("" if none). A known script wins over the slots.
uint64_t keyFromMemory(const int32_t moveIds[6], int currentMove, const std::string& script);
const Move* findMoveFromMemory(const MoveMap& moves, const int32_t moveIds[6],
    int currentMove, const std::string& script);
// Same, but returns the category; an unknown throw code still counts as THROW, anything else NA
MoveType categoryFromMemory(const MoveMap& moves, const int32_t moveIds[6],
    int currentMove, const std::string& script);
const Move* findMoveByKey(const MoveMap& moves, uint64_t key);

// ---- Building keys by hand ----
uint64_t keyFromSlots(const int32_t* moveIds, int count);
uint64_t keyFromLookup(const std::string& lookupName);

// ---- Helpers ----
MoveType moveTypeFromString(const std::string& text);
std::string moveTypeToString(MoveType type);
std::string keyToString(uint64_t key);
void printMoves(const MoveMap& moves);

int map_demo(const std::string& standardFile, const std::string& movesFile);