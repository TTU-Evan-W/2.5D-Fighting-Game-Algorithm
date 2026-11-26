#include "include/manage_map.h"
#include "include/move_type.h"

#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include "include/json.hpp"

using json = nlohmann::json;

// Load JSON mappings
void loadMappings(
    const std::string& filename,
    MappingDatabase& database
) {
    std::ifstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Could not open " + filename);
    }

    json data;
    file >> data;

    // Load notation key
    for (auto& [key, value] : data["notation_key"].items()) {
        database.notationKey[key] = value.get<std::string>();
    }

    // Load hexadecimal mappings
    for (auto& [notation, value] : data["MoveHEX"].items()) {
        Move& move = database.moves[notation];

        move.notation = notation;

        std::string code = value.get<std::string>();

        if (code == "MoveListThrow") {
            move.symbolicCode = code;
        } else {
            move.hexCode = code;
        }
    }

    // Load decimal mappings
    for (auto& [notation, value] : data["MoveDEC"].items()) {
        Move& move = database.moves[notation];

        move.notation = notation;

        if (value.is_number_integer()) {
            move.decimalCode = value.get<uint64_t>();
            move.hasNumericCode = true;

            database.movesByDecimal[move.decimalCode] = notation;
        }
        else if (value.is_string()) {
            move.symbolicCode = value.get<std::string>();
        }
    }

    // Load special moves
    for (auto& [description, value] : data["SpecialDec"].items()) {
        SpecialMove special;

        special.description = description;
        special.hexCode = value[0].get<std::string>();
        special.decimalCode = value[1].get<uint64_t>();

        database.specialMoves[description] = special;
    }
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

// Print notation key
void printNotation(const MappingDatabase& database) {
    for (const auto& [key, value] : database.notationKey) {
        std::cout << key << " = " << value << '\n';
    }
}

void printMove(const Move& move) {
    std::cout << "\nMove: " << move.notation << '\n';

    if (!move.name.empty()) {
        std::cout << "Name: " << move.name << '\n';
    }

    std::cout << "Type: " << moveTypeToString(move.type) << '\n';
    std::cout << "HEX: " << move.hexCode << '\n';

    if (move.hasNumericCode) {
        std::cout << "DEC: " << move.decimalCode << '\n';
    }

    if (!move.symbolicCode.empty()) {
        std::cout << "Symbol: " << move.symbolicCode << '\n';
    }
}


// Print every move mapping
void printAllMappings(const MappingDatabase& database) {
    for (const auto& [notation, move] : database.moves) {
        printMove(move);
    }
}

// Print special moves
void printSpecialMoves(const MappingDatabase& database) {
    for (const auto& [description, move] : database.specialMoves) {
        std::cout << "\n" << description << '\n';
        std::cout << "HEX: " << move.hexCode << '\n';
        std::cout << "DEC: " << move.decimalCode << '\n';
    }
}

// Find move using notation
const Move* findMove(
    const MappingDatabase& database,
    const std::string& notation
) {
    auto it = database.moves.find(notation);

    if (it == database.moves.end()) {
        return nullptr;
    }

    return &it->second;
}

// Find move using decimal code
const Move* findMoveByDecimal(
    const MappingDatabase& database,
    uint64_t decimalCode
) {
    auto it = database.movesByDecimal.find(decimalCode);

    if (it == database.movesByDecimal.end()) {
        return nullptr;
    }

    return findMove(database, it->second);
}

void populateExampleMoves(MappingDatabase& database) {

    if (auto it = database.moves.find("X"); it != database.moves.end()) {
        Move& move = it->second;

        move.name = "Quick Punch";
        move.category = "Normal";
        move.inputID = 1;
        move.damagePercent = 3.5;
        move.type = HIGH;

        move.frames = {7, 2, 12, -2, 5, true};
        move.meterBurnAvailable = false;
    }

    if (auto it = database.moves.find("Y"); it != database.moves.end()) {
        Move& move = it->second;

        move.name = "Heavy Punch";
        move.category = "Normal";
        move.inputID = 2;
        move.damagePercent = 5.0;
        move.type = MID;

        move.frames = {12, 3, 18, -5, 3, true};
        move.meterBurnAvailable = true;
    }

    if (auto it = database.moves.find("A"); it != database.moves.end()) {
        Move& move = it->second;

        move.name = "Heavy Attack";
        move.category = "Normal";
        move.inputID = 3;
        move.damagePercent = 6.5;
        move.type = OVERHEAD;

        move.frames = {15, 4, 22, -7, 2, false};
        move.meterBurnAvailable = false;
    }
}

int demo(){
    MappingDatabase database;

    try {
        // Load JSON mappings
        loadMappings("standard_mappings.json", database);

        // Populate example move information
        populateExampleMoves(database);

        // Display information
        std::cout << "Notation Key:\n";
        printNotation(database);

        std::cout << "\nAll Move Mappings:\n";
        printAllMappings(database);

        std::cout << "\nSpecial Moves:\n";
        printSpecialMoves(database);

        // Search by notation
        std::cout << "\nSearching for X:\n";

        if (const Move* move = findMove(database, "X")) {
            printMove(*move);
        }

        // Search by decimal code
        std::cout << "\nSearching for decimal code 983040:\n";

        if (const Move* move = findMoveByDecimal(database, 983040)) {
            printMove(*move);
        }
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}