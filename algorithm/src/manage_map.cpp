/**
 * @file      manage_map.cpp
 * @brief     Builds the move tables and 64-bit move keys. See manage_map.h for the key layout.
 */
#include "include/manage_map.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

#include "include/json.hpp"

 // ordered_json keeps the file's order, so codes are given out in the order entries are written.
 // Adding a new entry at the end of a file never renumbers the existing ones.
using json = nlohmann::ordered_json;

// ==========================================
// Global code tables (shared by every character)
// Written only by the load functions, read by everything else.
// ==========================================

namespace {
    std::unordered_map<uint32_t, uint8_t> g_inputCode;       // standard decimal -> 6-bit slot code
    std::unordered_map<uint8_t, std::string> g_inputName;    // 6-bit slot code -> notation ("B + X")
    std::unordered_map<std::string, uint8_t> g_lookupCode;   // lookup_name -> 6-bit special code
    std::unordered_map<uint8_t, std::string> g_lookupNameOf; // 6-bit special code -> lookup_name
}

// ==========================================
// Small JSON helpers (missing or null -> fallback)
// ==========================================

static std::string getString(const json& j, const char* key, const std::string& fallback = "") {
    auto it = j.find(key);
    return (it != j.end() && it->is_string()) ? it->get<std::string>() : fallback;
}

static double getNumber(const json& j, const char* key, double fallback = 0.0) {
    auto it = j.find(key);
    return (it != j.end() && it->is_number()) ? it->get<double>() : fallback;
}

static bool getBool(const json& j, const char* key, bool fallback = false) {
    auto it = j.find(key);
    return (it != j.end() && it->is_boolean()) ? it->get<bool>() : fallback;
}

static bool hasNumber(const json& j, const char* key) {
    auto it = j.find(key);
    return it != j.end() && it->is_number();
}

static json readJson(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open " + filename);
    }
    json data;
    file >> data;
    return data;
}

// ==========================================
// Move type <-> string
// ==========================================

MoveType moveTypeFromString(const std::string& text) {
    std::string t;
    for (char c : text) {
        t += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    if (t == "low")      return LOW;
    if (t == "mid")      return MID;
    if (t == "high")     return HIGH;
    if (t == "overhead") return OVERHEAD;
    if (t == "throw")    return THROW;
    if (t == "parry")    return PARRY;
    return NA;
}

std::string moveTypeToString(MoveType type) {
    switch (type) {
    case LOW:      return "LOW";
    case MID:      return "MID";
    case HIGH:     return "HIGH";
    case OVERHEAD: return "OVERHEAD";
    case THROW:    return "THROW";
    case NA:       return "N/A";
    case PARRY:    return "PARRY";
    default:       return "UNKNOWN";
    }
}

// ==========================================
// standard_mappings.json -> 6-bit input codes
// ==========================================

static void addInputCode(uint32_t decimal, const std::string& name) {
    if (g_inputCode.count(decimal)) {
        return;                                       // same decimal listed twice: keep the first
    }
    size_t next = g_inputCode.size() + 1;             // codes start at 1, 0 means empty
    if (next > movekey::MAX_CODE) {
        std::cerr << "[moves] no 6-bit code left for input '" << name << "' (" << decimal << ")\n";
        return;
    }
    g_inputCode[decimal] = static_cast<uint8_t>(next);
    g_inputName[static_cast<uint8_t>(next)] = name;
}

void loadStandardMappings(const std::string& filename) {
    json data = readJson(filename);
    g_inputCode.clear();
    g_inputName.clear();

    // MoveDEC holds the values the game writes into the move slots
    if (data.contains("MoveDEC")) {
        for (auto& [name, value] : data["MoveDEC"].items()) {
            if (value.is_number_integer()) {
                addInputCode(value.get<uint32_t>(), name);
            }
        }
    }

    // SpecialDec entries are ["0xHEX", decimal]: odd codes seen in memory, so they get codes too
    if (data.contains("SpecialDec")) {
        for (auto& [name, value] : data["SpecialDec"].items()) {
            if (value.is_array() && value.size() >= 2 && value[1].is_number_integer()) {
                addInputCode(value[1].get<uint32_t>(), name);
            }
        }
    }
}

// ==========================================
// Character JSON -> moves and keys
// ==========================================

namespace {
    // What one load collects before it hands back the map
    struct LoadState {
        std::string file;
        MoveMap moves;
        int added = 0;
        int nextOrder = 0;
        void warn(const std::string& text) const { std::cerr << "[moves " << file << "] " << text << '\n'; }
    };
}

static uint8_t lookupCodeFor(const LoadState& st, const std::string& lookupName) {
    auto it = g_lookupCode.find(lookupName);
    if (it != g_lookupCode.end()) {
        return it->second;                            // shared name: same code
    }
    size_t next = g_lookupCode.size() + 1;
    if (next > movekey::MAX_CODE) {
        st.warn("no 6-bit code left for lookup_name '" + lookupName + "'");
        return 0;
    }
    g_lookupCode[lookupName] = static_cast<uint8_t>(next);
    g_lookupNameOf[static_cast<uint8_t>(next)] = lookupName;
    return static_cast<uint8_t>(next);
}

// Key from command_mappings: one 6-bit input code per slot. Returns 0 if it cannot be built.
static uint64_t keyFromCommands(const LoadState& st, const Move& move) {
    if (move.commands.empty()) {
        st.warn("'" + move.name + "' has no lookup_name and no command_mappings: no key");
        return 0;
    }
    if (move.commands.size() > movekey::SLOT_COUNT) {
        st.warn("'" + move.name + "' has more than 6 inputs: no key");
        return 0;
    }
    uint64_t key = 0;
    for (size_t i = 0; i < move.commands.size(); ++i) {
        auto it = g_inputCode.find(move.commands[i]);
        if (it == g_inputCode.end()) {
            st.warn("'" + move.name + "' uses " + std::to_string(move.commands[i]) +
                ", which is not in standard_mappings.json: no key");
            return 0;
        }
        key |= static_cast<uint64_t>(it->second) << (movekey::SLOT_BITS * i);
    }
    return key;
}

// One JSON entry -> Move, everything except the key
static Move parseMove(const json& entry, const std::string& group, bool parentInAir) {
    Move move;
    move.name = getString(entry, "move_name", "Unknown Move");
    move.lookupName = getString(entry, "lookup_name");
    move.category = group;
    move.command = getString(entry, "command");
    move.type = moveTypeFromString(getString(entry, "type", "N/A"));
    move.damagePercent = getNumber(entry, "damage");
    move.maxRange = static_cast<float>(getNumber(entry, "max_range", -1.0));

    move.frames.startup = static_cast<int>(getNumber(entry, "startup_frames"));
    move.frames.active = static_cast<int>(getNumber(entry, "active_frames"));
    move.frames.recovery = static_cast<int>(getNumber(entry, "recovery_frames"));
    move.frames.blockAdvantage = static_cast<int>(getNumber(entry, "block_advantage"));
    move.frames.hitAdvantage = static_cast<int>(getNumber(entry, "hit_advantage"));
    move.frames.cancelAdvantage = static_cast<int>(getNumber(entry, "cancel_advantage"));
    move.frames.canCancel = hasNumber(entry, "cancel_advantage");

    move.in_air_required = parentInAir || getBool(entry, "air_move");
    move.meterBurnAvailable = getBool(entry, "can_meter_burn");
    move.isParry = getBool(entry, "parry") || move.type == PARRY;

    // Brute force fields
    move.isThrow = move.type == THROW;
    move.damage = static_cast<int>(std::lround(move.damagePercent));
    move.blockDamage = static_cast<int>(std::lround(getNumber(entry, "block_damage")));
    move.startupFrames = move.frames.startup;
    if (!hasNumber(entry, "max_range")) {
        move.range = 0;                                   // null: not an attack with a reach
    }
    else if (move.maxRange < 0.0f) {
        move.range = movekey::UNLIMITED_RANGE;            // -1: projectiles and the like
    }
    else {
        move.range = static_cast<int>(std::lround(move.maxRange));
    }

    // Inputs in order. Every move keeps them (the bot needs them to perform the move),
    // but they only make the key when there is no lookup_name.
    auto mappings = entry.find("command_mappings");
    if (mappings != entry.end() && mappings->is_array()) {
        for (const auto& mapping : *mappings) {
            if (mapping.is_object() && hasNumber(mapping, "decimal")) {
                move.commands.push_back(mapping["decimal"].get<uint32_t>());
            }
        }
    }

    return move;
}

static void addMove(LoadState& st, const json& entry, const std::string& group, bool parentInAir) {
    Move move = parseMove(entry, group, parentInAir);
    move.order = st.nextOrder++;

    if (!move.lookupName.empty()) {
        uint8_t code = lookupCodeFor(st, move.lookupName);
        move.key = static_cast<uint64_t>(code) << movekey::SPECIAL_SHIFT;
    }
    else {
        move.key = keyFromCommands(st, move);
    }

    bool inAir = move.in_air_required;
    if (move.key != 0) {
        auto clash = st.moves.find(move.key);
        if (clash != st.moves.end()) {
            // Shared key: the later move keeps the plain key (what a memory lookup finds) and the
            // earlier one moves to the same key plus a duplicate number, so nothing is lost.
            for (uint64_t dup = 1; dup <= movekey::CODE_MASK; ++dup) {
                uint64_t spare = move.key | (dup << movekey::DUP_SHIFT);
                if (st.moves.find(spare) == st.moves.end()) {
                    Move earlier = std::move(clash->second);
                    earlier.key = spare;
                    st.moves.erase(clash);
                    st.moves.emplace(spare, std::move(earlier));
                    break;
                }
            }
        }
        st.moves[move.key] = std::move(move);
        ++st.added;
    }

    // Nested moves: the meter burn version and follow-up combos, read the same way
    auto burn = entry.find("meter_burn_data");
    if (burn != entry.end() && burn->is_object()) {
        addMove(st, *burn, group + "/meter_burn", inAir);
    }
    auto combos = entry.find("combos");
    if (combos != entry.end() && combos->is_array()) {
        for (const auto& combo : *combos) {
            if (combo.is_object()) {
                addMove(st, combo, group + "/combos", inAir);
            }
        }
    }
}

MoveMap loadCharacterMoves(const std::string& filename) {
    if (g_inputCode.empty()) {
        throw std::runtime_error("Call loadStandardMappings before loadCharacterMoves");
    }
    json data = readJson(filename);
    LoadState st;
    st.file = filename.substr(filename.find_last_of("/\\") + 1);

    // Every top-level array of move objects is a group (basic_attacks, special_moves, ...)
    for (auto& [group, value] : data.items()) {
        if (!value.is_array()) {
            continue;
        }
        for (const auto& entry : value) {
            if (entry.is_object() && entry.contains("move_name")) {
                addMove(st, entry, group, false);
            }
        }
    }
    return std::move(st.moves);
}

// ==========================================
// Keys and lookups
// ==========================================

uint64_t keyFromSlots(const int32_t* moveIds, int count) {
    count = std::clamp(count, 0, movekey::SLOT_COUNT);
    uint64_t key = 0;
    for (int i = 0; i < count; ++i) {
        if (moveIds[i] == 0) {
            continue;                                 // empty slot stays 0
        }
        auto it = g_inputCode.find(static_cast<uint32_t>(moveIds[i]));
        if (it == g_inputCode.end()) {
            return 0;                                 // an input we have no code for
        }
        key |= static_cast<uint64_t>(it->second) << (movekey::SLOT_BITS * i);
    }
    return key;
}

uint64_t keyFromLookup(const std::string& lookupName) {
    auto it = g_lookupCode.find(lookupName);
    if (it == g_lookupCode.end()) {
        return 0;
    }
    return static_cast<uint64_t>(it->second) << movekey::SPECIAL_SHIFT;
}

uint64_t keyFromMemory(const int32_t moveIds[6], int currentMove, const std::string& script) {
    if (!script.empty()) {
        uint64_t key = keyFromLookup(script);
        if (key != 0) {
            return key;
        }
    }
    return keyFromSlots(moveIds, currentMove);
}

const Move* findMoveByKey(const MoveMap& moves, uint64_t key) {
    if (key == 0) {
        return nullptr;
    }
    auto it = moves.find(key);
    return it == moves.end() ? nullptr : &it->second;
}

const Move* findMoveFromMemory(const MoveMap& moves, const int32_t moveIds[6],
    int currentMove, const std::string& script) {
    // A known script name wins, but only if this character has a move with it
    if (!script.empty()) {
        if (const Move* move = findMoveByKey(moves, keyFromLookup(script))) {
            return move;
        }
    }
    return findMoveByKey(moves, keyFromSlots(moveIds, currentMove));
}

MoveType categoryFromMemory(const MoveMap& moves, const int32_t moveIds[6],
    int currentMove, const std::string& script) {
    if (const Move* move = findMoveFromMemory(moves, moveIds, currentMove, script)) {
        return move->type;
    }
    int count = std::clamp(currentMove, 0, movekey::SLOT_COUNT);
    for (int i = 0; i < count; ++i) {
        if ((static_cast<uint32_t>(moveIds[i]) >> 16) == movekey::THROW_BUTTON) {
            return THROW;                             // a throw the JSON does not list
        }
    }
    return NA;
}

// ==========================================
// Printing
// ==========================================

std::string keyToString(uint64_t key) {
    std::ostringstream out;
    out << "0x" << std::hex << std::setw(11) << std::setfill('0') << key << std::dec;

    std::vector<std::string> slots;
    for (int i = 0; i < movekey::SLOT_COUNT; ++i) {
        auto code = static_cast<uint8_t>((key >> (movekey::SLOT_BITS * i)) & movekey::CODE_MASK);
        if (code == 0) {
            continue;
        }
        auto it = g_inputName.find(code);
        slots.push_back(it == g_inputName.end() ? "?" : it->second);
    }
    auto special = static_cast<uint8_t>((key >> movekey::SPECIAL_SHIFT) & movekey::CODE_MASK);

    if (!slots.empty()) {
        out << "  slots [";
        for (size_t i = 0; i < slots.size(); ++i) {
            out << (i ? ", " : "") << slots[i];
        }
        out << "]";
    }
    if (special != 0) {
        auto it = g_lookupNameOf.find(special);
        out << "  special " << int(special) << " (" << (it == g_lookupNameOf.end() ? "?" : it->second) << ")";
    }
    auto dup = static_cast<uint8_t>((key >> movekey::DUP_SHIFT) & movekey::CODE_MASK);
    if (dup != 0) {
        out << "  duplicate " << int(dup);
    }
    if (key == 0) {
        out << "  (no key)";
    }
    return out.str();
}

void printMoves(const MoveMap& moves) {
    std::vector<const Move*> sorted;
    for (const auto& [key, move] : moves) {
        sorted.push_back(&move);
    }
    std::sort(sorted.begin(), sorted.end(), [](const Move* a, const Move* b) { return a->key < b->key; });
    for (const Move* m : sorted) {
        std::cout << "  " << std::left << std::setw(34) << m->name
            << std::setw(9) << moveTypeToString(m->type)
            << (m->in_air_required ? "air " : "    ")
            << keyToString(m->key) << '\n';
    }
}

// ==========================================
// Demo: load both files, print the moves, and try a few memory reads
// ==========================================

int map_demo(const std::string& standardFile, const std::string& movesFile) {
    MoveMap moves;
    try {
        loadStandardMappings(standardFile);
        moves = loadCharacterMoves(movesFile);
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
    std::cout << moves.size() << " moves with keys:\n";
    printMoves(moves);

    struct Probe { const char* label; int32_t ids[6]; int currentMove; const char* script; };
    const Probe probes[] = {
        { "1,2,3 with the selector on slot 2",{ 983040, 1048576, 1114112, 0, 0, 0 }, 2, "" },
        { "1,2,3 with the selector on slot 3",{ 983040, 1048576, 1114112, 0, 0, 0 }, 3, "" },
        { "B+1,1,2",{ 983042, 983040, 1048576, 0, 0, 0 },  3, "" },
        { "script BM_SlideKick",{ 1114113, 0, 0, 0, 0, 0 },           1, "BM_SlideKick" },
        { "script MoveListThrow",{ 2228225, 0, 0, 0, 0, 0 },           1, "MoveListThrow" },
        { "neutral throw, not in the JSON",{ 2228224, 0, 0, 0, 0, 0 },           1, "" },
        { "unknown script, falls back to slots",{ 983040, 0, 0, 0, 0, 0 },            1, "SomethingElse" },
        { "nothing",{ 0, 0, 0, 0, 0, 0 },                 0, "" },
    };
    std::cout << "\nMemory lookups:\n";
    for (const auto& p : probes) {
        const Move* move = findMoveFromMemory(moves, p.ids, p.currentMove, p.script);
        std::cout << "  " << std::left << std::setw(38) << p.label << " -> "
            << std::setw(28) << (move ? move->name : "-")
            << moveTypeToString(categoryFromMemory(moves, p.ids, p.currentMove, p.script)) << '\n';
    }
    return 0;
}