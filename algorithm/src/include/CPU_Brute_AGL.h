
#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include "manage_map.h"

// Other action bitmasks
#define ACTION_NONE       (uint64_t{0})
#define ACTION_BLOCK      (uint64_t{1} << 0)
#define ACTION_MOVE_LEFT  (uint64_t{1} << 1)
#define ACTION_MOVE_RIGHT (uint64_t{1} << 2)

// // Move data structure
// struct Move {
//     std::string name;
//     std::string type;

//     int damage = 0;
//     int blockDamage = 0;
//     int startupFrames = 0;

//     float range = 0.0f;

//     bool requiresAirborne = false;
//     bool isThrow = false;
// };

// Input parameters from the flowchart
struct CPUInputs {
    float botHealth = 1000.0f;
    float oppHealth = 1000.0f;
    float relDistance = 0.0f;

    bool isFacingRight = true;
    bool isOppBlocking = false;
    bool isPlayerAirborne = false;
    bool isOppHittable = true;
};

// Output from the algorithm
struct CPUOutput {
    const Move* selectedMove = nullptr;

    uint64_t moveKey = 0;
    uint64_t actionBitmask = ACTION_NONE;

    double score = 0.0;
};

class CPUAlgorithm {
public:
    CPUOutput bruteForce(
        const CPUInputs& inputs,
        const std::unordered_map<uint64_t, Move>& moves
    );

private:

    bool isValidMove(
        const CPUInputs& inputs,
        const Move& move
    );

    double evaluateMove(
        const CPUInputs& inputs,
        const Move& move
    );

    double evaluateOtherAction(
        const CPUInputs& inputs,
        uint64_t& action
    );
};
