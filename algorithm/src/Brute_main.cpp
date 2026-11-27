
#include <iostream>
#include <unordered_map>

#include "include/CPU_Brute_AGL.h"

int brute_main() {

    // Create move hashmap
    std::unordered_map<uint64_t, Move> moves = {

        {0x01ULL, {
            "Quick Strike",
            "Basic",
            80, 10, 7,
            100.0f,
            false, false
        }},

        {0x02ULL, {
            "Heavy Attack",
            "Basic",
            150, 20, 15,
            150.0f,
            false, false
        }},

        {0x03ULL, {
            "Throw",
            "Throw",
            120, 0, 10,
            75.0f,
            false, true
        }},

        {0x04ULL, {
            "Air Attack",
            "Air",
            180, 15, 12,
            120.0f,
            true, false
        }}
    };

    // Initialize CPU inputs
    CPUInputs inputs;

    inputs.botHealth = 600.0f;
    inputs.oppHealth = 500.0f;
    inputs.relDistance = 60.0f;

    inputs.isFacingRight = true;
    inputs.isOppBlocking = true;
    inputs.isPlayerAirborne = false;
    inputs.isOppHittable = true;

    // Create CPU algorithm
    CPUAlgorithm cpu;

    // Execute brute-force search
    CPUOutput result = cpu.bruteForce(
        inputs,
        moves
    );

    // Display algorithm result
    std::cout << "===== CPU DECISION =====\n";

    if (result.selectedMove != nullptr) {

        std::cout << "Selected Move: "
                  << result.selectedMove->name << '\n';

        std::cout << "Move Key: "
                  << result.moveKey << '\n';
    }

    else if (result.actionBitmask != ACTION_NONE) {

        std::cout << "Other Action Selected:\n";

        if (result.actionBitmask & ACTION_BLOCK) {
            std::cout << "Blocking\n";
        }

        if (result.actionBitmask & ACTION_MOVE_LEFT) {
            std::cout << "Moving Left\n";
        }

        if (result.actionBitmask & ACTION_MOVE_RIGHT) {
            std::cout << "Moving Right\n";
        }
    }

    else {
        std::cout << "No valid action selected.\n";
    }

    std::cout << "Decision Score: "
              << result.score << '\n';

    return 0;
}
