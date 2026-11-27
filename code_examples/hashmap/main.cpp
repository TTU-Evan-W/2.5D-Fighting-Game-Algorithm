#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <unordered_map>
#include <iomanip>
#include <stdexcept>

#include "json.hpp"

using json = nlohmann::json;

// ==================================================
// FRAME DATA STRUCTURE
// ==================================================

struct FrameData {
    int startup = 0;
    int active = 0;
    int recovery = 0;

    int blockAdvantage = 0;
    int hitAdvantage = 0;

    bool canCancel = false;
};

// ==================================================
// MOVE STRUCTURE
// ==================================================

struct Move {

    // Original members
    std::string name;
    std::string category;

    int inputID = 0;
    double damagePercent = 0.0;

    FrameData frames;

    bool meterBurnAvailable = false;

    // JSON mapping members
    std::string notation;

    std::string hexCode;
    uint64_t decimalCode = 0;

    bool hasNumericCode = false;

    std::string symbolicCode;
};

// ==================================================
// SPECIAL MOVE STRUCTURE
// ==================================================

struct SpecialMove {

    std::string description;

    std::string hexCode;

    uint64_t decimalCode = 0;
};

// ==================================================
// MAPPING DATABASE
// ==================================================

struct MappingDatabase {

    // Button descriptions
    std::unordered_map<std::string, std::string> notationKey;

    // Normal move mappings
    std::unordered_map<std::string, Move> moves;

    // Reverse lookup: decimal code -> notation
    std::unordered_map<uint64_t, std::string> movesByDecimal;

    // Special move mappings
    std::unordered_map<std::string, SpecialMove> specialMoves;
};

// ==================================================
// LOAD JSON MAPPINGS
// ==================================================

bool loadMappings(const std::string& filename, MappingDatabase& database
) {

    std::ifstream file(filename);

    if (!file.is_open()) {

        std::cerr << "Failed to open JSON file: "
                  << filename << '\n';

        return false;
    }

    try {

        json data;
        file >> data;

        // ------------------------------------------
        // Load notation_key
        // ------------------------------------------

        for (const auto& [key, value] :
             data.at("notation_key").items()) {

            database.notationKey[key] =
                value.get<std::string>();
        }

        // ------------------------------------------
        // Load MoveHEX
        // ------------------------------------------

        for (const auto& [notation, value] :
             data.at("MoveHEX").items()) {

            Move& move = database.moves[notation];

            move.notation = notation;

            if (value.is_string()) {

                std::string code =
                    value.get<std::string>();

                if (code == "MoveListThrow") {

                    move.symbolicCode = code;
                }
                else {

                    move.hexCode = code;
                }
            }
        }

        // ------------------------------------------
        // Load MoveDEC
        // ------------------------------------------

        for (const auto& [notation, value] :
             data.at("MoveDEC").items()) {

            Move& move = database.moves[notation];

            move.notation = notation;

            if (value.is_number_unsigned() ||
                value.is_number_integer()) {

                move.decimalCode =
                    value.get<uint64_t>();

                move.hasNumericCode = true;

                database.movesByDecimal[
                    move.decimalCode
                ] = notation;
            }
            else if (value.is_string()) {

                move.symbolicCode =
                    value.get<std::string>();
            }
        }

        // ------------------------------------------
        // Load SpecialDec
        // ------------------------------------------

        for (const auto& [description, values] :
             data.at("SpecialDec").items()) {

            SpecialMove special{};

            special.description = description;

            special.hexCode =
                values.at(0).get<std::string>();

            special.decimalCode =
                values.at(1).get<uint64_t>();

            database.specialMoves[description] =
                special;
        }

    }
    catch (const std::exception& e) {

        std::cerr << "JSON loading error: "
                  << e.what() << '\n';

        return false;
    }

    return true;
}

// ==================================================
// PRINT BUTTON NOTATION
// ==================================================

void printNotation(const MappingDatabase& database) {

    std::cout << "\n========== BUTTON NOTATION ==========\n";

    for (const auto& [key, value] :
         database.notationKey) {

        std::cout << key << " = " << value << '\n';
    }
}

// ==================================================
// PRINT MOVE
// ==================================================

void printMove(const Move& move) {

    std::cout << "\n========== MOVE INFORMATION ==========\n";

    // Original move information

    std::cout << "Name: " << move.name << '\n';

    std::cout << "Category: "
              << move.category << '\n';

    std::cout << "Input ID: "
              << move.inputID << '\n';

    std::cout << "Damage: "
              << move.damagePercent << "%\n";

    // JSON mapping information

    std::cout << "\nInput Mapping:\n";

    std::cout << "Notation: "
              << move.notation << '\n';

    std::cout << "HEX: "
              << (move.hexCode.empty()
                  ? "N/A" : move.hexCode) << '\n';

    if (move.hasNumericCode) {

        std::cout << "DEC: "
                  << move.decimalCode << '\n';
    }

    if (!move.symbolicCode.empty()) {

        std::cout << "Symbolic Code: "
                  << move.symbolicCode << '\n';
    }

    // Frame data

    std::cout << "\nFrame Data:\n";

    std::cout << "Startup: "
              << move.frames.startup << '\n';

    std::cout << "Active: "
              << move.frames.active << '\n';

    std::cout << "Recovery: "
              << move.frames.recovery << '\n';

    std::cout << "Block Advantage: "
              << move.frames.blockAdvantage << '\n';

    std::cout << "Hit Advantage: "
              << move.frames.hitAdvantage << '\n';

    std::cout << "Can Cancel: "
              << (move.frames.canCancel ? "Yes" : "No")
              << '\n';

    std::cout << "Meter Burn Available: "
              << (move.meterBurnAvailable ? "Yes" : "No")
              << '\n';

    std::cout << "======================================\n";
}

// ==================================================
// PRINT ALL MOVE MAPPINGS
// ==================================================

void printAllMappings(const MappingDatabase& database) {

    std::cout << "\n========== MOVE MAPPINGS ==========\n";

    for (const auto& [notation, move] :
         database.moves) {

        std::cout << "\nNotation: "
                  << notation << '\n';

        std::cout << "HEX: "
                  << (move.hexCode.empty()
                      ? "N/A" : move.hexCode) << '\n';

        if (move.hasNumericCode) {

            std::cout << "DEC: "
                      << move.decimalCode << '\n';
        }

        if (!move.symbolicCode.empty()) {

            std::cout << "Symbolic: "
                      << move.symbolicCode << '\n';
        }
    }
}

// ==================================================
// PRINT SPECIAL MOVES
// ==================================================

void printSpecialMoves(const MappingDatabase& database) {

    std::cout << "\n========== SPECIAL MOVES ==========\n";

    for (const auto& [description, special] :
         database.specialMoves) {

        std::cout << "\nDescription: "
                  << special.description << '\n';

        std::cout << "HEX: "
                  << special.hexCode << '\n';

        std::cout << "DEC: "
                  << special.decimalCode << '\n';
    }
}

// ==================================================
// FIND MOVE BY NOTATION
// ==================================================

void findMove(const MappingDatabase& database, const std::string& notation) {

    auto it = database.moves.find(notation);

    if (it == database.moves.end()) {

        std::cout << "\nMove not found: "
                  << notation << '\n';

        return;
    }

    std::cout << "\nMove found!\n";

    printMove(it->second);
}

// ==================================================
// FIND MOVE BY DECIMAL CODE
// ==================================================

void findMoveByDecimal(const MappingDatabase& database, uint64_t decimal) {

    auto it = database.movesByDecimal.find(decimal);

    if (it == database.movesByDecimal.end()) {

        std::cout << "\nNo move found for decimal code: "
                  << decimal << '\n';

        return;
    }

    findMove(database, it->second);
}

// ==================================================
// POPULATE CHARACTER MOVE DATA
// ==================================================

void populateExampleMoves(MappingDatabase& database) {

    // Example: Quick Punch

    Move& quickPunch = database.moves["X"];

    quickPunch.name = "Quick Punch";
    quickPunch.category = "Normal";

    quickPunch.inputID = 1;
    quickPunch.damagePercent = 3.5;

    quickPunch.frames = {
        7,      // Startup
        2,      // Active
        12,     // Recovery
        -2,     // Block Advantage
        5,      // Hit Advantage
        true    // Can Cancel
    };

    quickPunch.meterBurnAvailable = false;


    // Example: Heavy Punch

    Move& heavyPunch = database.moves["Y"];

    heavyPunch.name = "Heavy Punch";
    heavyPunch.category = "Normal";

    heavyPunch.inputID = 2;
    heavyPunch.damagePercent = 5.0;

    heavyPunch.frames = {
        12, 3, 18, -5, 3, true
    };

    heavyPunch.meterBurnAvailable = false;


    // Example: Heavy Attack

    Move& heavyAttack = database.moves["A"];

    heavyAttack.name = "Heavy Attack";
    heavyAttack.category = "Normal";

    heavyAttack.inputID = 3;
    heavyAttack.damagePercent = 6.5;

    heavyAttack.frames = {
        15, 4, 22, -7, 2, false
    };

    heavyAttack.meterBurnAvailable = false;
}

// ==================================================
// MAIN
// ==================================================

int main() {

    // ----------------------------------------------
    // Create mapping database
    // ----------------------------------------------

    MappingDatabase database;

    // ----------------------------------------------
    // Load JSON mappings
    // ----------------------------------------------

    if (!loadMappings("standard_mappings.json", database)) {

        return 1;
    }

    std::cout << "JSON mappings loaded successfully!\n";

    std::cout << "\nDatabase Statistics:\n";

    std::cout << "Notation entries: "
              << database.notationKey.size() << '\n';

    std::cout << "Move entries: "
              << database.moves.size() << '\n';

    std::cout << "Special move entries: "
              << database.specialMoves.size() << '\n';

    // ----------------------------------------------
    // Populate example character data
    // ----------------------------------------------

    populateExampleMoves(database);

    // ----------------------------------------------
    // Print mappings
    // ----------------------------------------------

    printNotation(database);

    printAllMappings(database);

    printSpecialMoves(database);

    // ----------------------------------------------
    // Search by notation
    // ----------------------------------------------

    std::cout << "\n\n========== NOTATION SEARCH ==========\n";

    findMove(database, "X");

    findMove(database, "F + X");

    findMove(database, "B + U + A");

    // ----------------------------------------------
    // Search by decimal code
    // ----------------------------------------------

    std::cout << "\n\n========== DECIMAL SEARCH ==========\n";

    findMoveByDecimal(database, 983040);

    findMoveByDecimal(database, 983041);

    findMoveByDecimal(database, 1114152);

    return 0;
}
