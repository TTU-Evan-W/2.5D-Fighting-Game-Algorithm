#include <iostream>
#include <string>
#include <unordered_map>

// --------------------------------------------------
// Button combination IDs
// --------------------------------------------------

enum ButtonCombination {
    BUTTON_1       = 1,
    BUTTON_2       = 2,
    BUTTON_3       = 3,
    BUTTON_4       = 4,
    BUTTON_1_2     = 5,
    BUTTON_3_4     = 6
};

// --------------------------------------------------
// FrameData structure
// --------------------------------------------------

struct FrameData {
    int startup;
    int active;
    int recovery;

    int blockAdvantage;
    int hitAdvantage;

    bool canCancel;
};

// --------------------------------------------------
// Move structure
// --------------------------------------------------

struct Move {
    std::string name;
    std::string category;

    int inputID;
    double damagePercent;

    FrameData frames;

    bool meterBurnAvailable;
};

// --------------------------------------------------
// Button combination lookup
// --------------------------------------------------

std::string getButtonCombination(int id) {

    switch (id) {
        case BUTTON_1:   return "Button 1";
        case BUTTON_2:   return "Button 2";
        case BUTTON_3:   return "Button 3";
        case BUTTON_4:   return "Button 4";
        case BUTTON_1_2: return "Button 1 + Button 2";
        case BUTTON_3_4: return "Button 3 + Button 4";

        default: return "Unknown";
    }
}

// --------------------------------------------------
// Print a move
// --------------------------------------------------

void printMove(const Move& move) {

    std::cout << "\n========== MOVE INFORMATION ==========\n";

    std::cout << "Name: " << move.name << '\n';
    std::cout << "Category: " << move.category << '\n';

    std::cout << "Input ID: " << move.inputID << '\n';
    std::cout << "Input: " << getButtonCombination(move.inputID) << '\n';

    std::cout << "Damage: " << move.damagePercent << "%\n";

    std::cout << "\nFrame Data:\n";
    std::cout << "Startup: " << move.frames.startup << '\n';
    std::cout << "Active: " << move.frames.active << '\n';
    std::cout << "Recovery: " << move.frames.recovery << '\n';

    std::cout << "Block Advantage: "
              << move.frames.blockAdvantage << '\n';

    std::cout << "Hit Advantage: "
              << move.frames.hitAdvantage << '\n';

    std::cout << "Can Cancel: "
              << (move.frames.canCancel ? "Yes" : "No") << '\n';

    std::cout << "Meter Burn Available: "
              << (move.meterBurnAvailable ? "Yes" : "No") << '\n';

    std::cout << "======================================\n";
}

// --------------------------------------------------
// Main
// --------------------------------------------------

int main() {

    // Hashmap:
    // Key   = Button combination ID
    // Value = Move structure

    std::unordered_map<int, Move> moves;

    // Populate hashmap with six moves

    moves.emplace(BUTTON_1, Move{
        "Quick Punch",
        "Normal",
        BUTTON_1,
        3.5,
        {7, 2, 12, -2, 5, true},
        false
    });

    moves.emplace(BUTTON_2, Move{
        "Heavy Punch",
        "Normal",
        BUTTON_2,
        5.0,
        {12, 3, 18, -5, 3, true},
        false
    });

    moves.emplace(BUTTON_3, Move{
        "Quick Kick",
        "Normal",
        BUTTON_3,
        4.0,
        {9, 2, 14, -3, 6, true},
        false
    });

    moves.emplace(BUTTON_4, Move{
        "Heavy Kick",
        "Normal",
        BUTTON_4,
        6.5,
        {15, 4, 22, -7, 2, false},
        false
    });

    moves.emplace(BUTTON_1_2, Move{
        "Double Punch",
        "Combo",
        BUTTON_1_2,
        8.0,
        {10, 3, 20, -4, 8, true},
        true
    });

    moves.emplace(BUTTON_3_4, Move{
        "Double Kick",
        "Combo",
        BUTTON_3_4,
        9.5,
        {14, 4, 24, -6, 10, true},
        true
    });

    // ----------------------------------------------
    // Display all moves
    // ----------------------------------------------

    std::cout << "Total moves: " << moves.size() << '\n';

    for (const auto& [id, move] : moves) {
        printMove(move);
    }

    // ----------------------------------------------
    // Look up a move using its button combination ID
    // ----------------------------------------------

    int searchID = BUTTON_1_2;

    std::cout << "\nSearching for input ID: " << searchID << '\n';

    auto it = moves.find(searchID);

    if (it != moves.end()) {
        std::cout << "Move found!\n";
        printMove(it->second);
    }
    else {
        std::cout << "No move found for that input.\n";
    }

    // ----------------------------------------------
    // Iterate through all six possible combinations
    // ----------------------------------------------

    std::cout << "\nAvailable button combinations:\n";

    for (int i = 1; i <= 6; ++i) {

        auto result = moves.find(i);

        if (result != moves.end()) {
            std::cout << i << ": "
                      << getButtonCombination(i)
                      << " -> "
                      << result->second.name
                      << '\n';
        }
    }

    return 0;
}
