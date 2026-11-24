#include <iostream>
#include <cstdint>
#include <unordered_map>
#include <string>
#include <iomanip>

// --------------------------------------------------
// Controller Input
// --------------------------------------------------

struct ControllerInput {
    uint8_t button1 = 0;
    uint8_t button2 = 0;
    uint8_t button3 = 0;
    uint8_t button4 = 0;
    uint8_t button5 = 0;
    uint8_t button6 = 0;

    uint8_t specialMove = 0;
};

// --------------------------------------------------
// Encode Controller Input
// --------------------------------------------------

uint64_t encodeInput(const ControllerInput& input) {

    uint64_t result = 0;

    result |= uint64_t(input.button1) << 0;
    result |= uint64_t(input.button2) << 6;
    result |= uint64_t(input.button3) << 12;
    result |= uint64_t(input.button4) << 18;
    result |= uint64_t(input.button5) << 24;
    result |= uint64_t(input.button6) << 30;

    result |= uint64_t(input.specialMove) << 36;

    return result;
}

// --------------------------------------------------
// Decode Controller Input
// --------------------------------------------------

ControllerInput decodeInput(uint64_t encoded) {

    ControllerInput input{};

    input.button1 = (encoded >> 0) & 0x3F;
    input.button2 = (encoded >> 6) & 0x3F;
    input.button3 = (encoded >> 12) & 0x3F;
    input.button4 = (encoded >> 18) & 0x3F;
    input.button5 = (encoded >> 24) & 0x3F;
    input.button6 = (encoded >> 30) & 0x3F;

    input.specialMove = (encoded >> 36) & 0x3F;

    return input;
}

// --------------------------------------------------
// Frame Data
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
// Move
// --------------------------------------------------

struct Move {
    std::string name;
    std::string category;

    uint8_t inputID;
    double damagePercent;

    FrameData frames;

    bool meterBurnAvailable;
};

// --------------------------------------------------
// Print Move
// --------------------------------------------------

void printMove(const Move& move) {

    std::cout << "\n========== MOVE INFORMATION ==========\n";

    std::cout << "Name: " << move.name << '\n';
    std::cout << "Category: " << move.category << '\n';
    std::cout << "Input ID: " << unsigned(move.inputID) << '\n';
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

    std::cout << "Meter Burn: "
              << (move.meterBurnAvailable ? "Yes" : "No") << '\n';

    std::cout << "======================================\n";
}

// --------------------------------------------------
// Main
// --------------------------------------------------

int main() {

    // ----------------------------------------------
    // Populate Move Database
    // ----------------------------------------------

    std::unordered_map<uint8_t, Move> moves;

    moves.emplace(1, Move{
        "Quick Punch", "Normal", 1, 3.5,
        {7, 2, 12, -2, 5, true}, false
    });

    moves.emplace(2, Move{
        "Heavy Punch", "Normal", 2, 5.0,
        {12, 3, 18, -5, 3, true}, false
    });

    moves.emplace(3, Move{
        "Quick Kick", "Normal", 3, 4.0,
        {9, 2, 14, -3, 6, true}, false
    });

    moves.emplace(4, Move{
        "Heavy Kick", "Normal", 4, 6.5,
        {15, 4, 22, -7, 2, false}, false
    });

    moves.emplace(5, Move{
        "Double Punch", "Combo", 5, 8.0,
        {10, 3, 20, -4, 8, true}, true
    });

    // ----------------------------------------------
    // Create Controller Input
    // ----------------------------------------------

    ControllerInput controller{};

    controller.button1 = 5;
    controller.button2 = 0;
    controller.button3 = 3;
    controller.button4 = 0;
    controller.button5 = 0;
    controller.button6 = 0;

    controller.specialMove = 2;

    // ----------------------------------------------
    // Encode
    // ----------------------------------------------

    uint64_t encoded = encodeInput(controller);

    std::cout << "Encoded Input: "
              << encoded << '\n';

    std::cout << "Hexadecimal: 0x"
              << std::hex << encoded
              << std::dec << '\n';

    // ----------------------------------------------
    // Decode
    // ----------------------------------------------

    ControllerInput decoded = decodeInput(encoded);

    std::cout << "\nDecoded Controller Input:\n";

    std::cout << "Button 1: " << unsigned(decoded.button1) << '\n';
    std::cout << "Button 2: " << unsigned(decoded.button2) << '\n';
    std::cout << "Button 3: " << unsigned(decoded.button3) << '\n';
    std::cout << "Button 4: " << unsigned(decoded.button4) << '\n';
    std::cout << "Button 5: " << unsigned(decoded.button5) << '\n';
    std::cout << "Button 6: " << unsigned(decoded.button6) << '\n';

    std::cout << "Special Move: "
              << unsigned(decoded.specialMove) << '\n';

    // ----------------------------------------------
    // Search Move Database
    // ----------------------------------------------

    auto it = moves.find(decoded.button1);

    if (it != moves.end()) {
        printMove(it->second);
    }
    else {
        std::cout << "\nNo matching move found.\n";
    }

    return 0;
}
