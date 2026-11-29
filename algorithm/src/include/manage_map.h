#pragma once

#include <string>
#include <cstdint>
#include <unordered_map>

#include "move_type.h"

// // Move classification
// enum MoveType : uint8_t {
//     LOW,
//     MID,
//     HIGH,
//     OVERHEAD,
//     THROW,
//     NA,
//     PARRY
// };

// Frame data for an individual move
struct FrameData {
    int startup = 0;
    int active = 0;
    int recovery = 0;
    int blockAdvantage = 0;
    int hitAdvantage = 0;
    bool canCancel = false;
};

// Move information
struct Move {
    std::string name;
    std::string category;

    int inputID = 0;
    double damagePercent = 0.0;

    MoveType type = NA;

    bool in_air_required = false;
    int range = 0;
    int blockDamage = 0;
    bool isThrow = false;
    int startupFrames = 0;
    int damage = 0;

    FrameData frames;

    bool meterBurnAvailable = false;

    // Mapping information
    std::string notation;
    std::string hexCode;
    uint64_t decimalCode = 0;
    bool hasNumericCode = false;
    std::string symbolicCode;
};

// Special move information
struct SpecialMove {
    std::string description;
    std::string hexCode;
    uint64_t decimalCode = 0;
};

// Database containing all mappings
struct MappingDatabase {
    std::unordered_map<std::string, std::string> notationKey;
    std::unordered_map<std::string, Move> moves;
    std::unordered_map<uint64_t, std::string> movesByDecimal;
    std::unordered_map<std::string, SpecialMove> specialMoves;
};

// Function declarations
void loadMappings(const std::string& filename, MappingDatabase& database);

void printNotation(const MappingDatabase& database);
void printMove(const Move& move);
void printAllMappings(const MappingDatabase& database);
void printSpecialMoves(const MappingDatabase& database);

const Move* findMove(const MappingDatabase& database, const std::string& notation);
const Move* findMoveByDecimal(const MappingDatabase& database, uint64_t decimalCode);

void populateExampleMoves(MappingDatabase& database);

int map_demo();