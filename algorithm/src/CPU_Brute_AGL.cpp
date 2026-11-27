
#include "include/CPU_Brute_AGL.h"

// Check whether a move is valid
bool CPUAlgorithm::isValidMove(
    const CPUInputs& inputs,
    const Move& move
) {

    // Opponent must be hittable
    if (!inputs.isOppHittable) {
        return false;
    }

    // Check airborne requirement
    if (move.requiresAirborne &&
        !inputs.isPlayerAirborne) {
        return false;
    }

    // Check attack range
    if (inputs.relDistance > move.range) {
        return false;
    }

    return true;
}

// Evaluate the usefulness of an attack
double CPUAlgorithm::evaluateMove(
    const CPUInputs& inputs,
    const Move& move
) {

    double score = 0.0;

    // Evaluate based on opponent blocking
    if (inputs.isOppBlocking) {

        score += move.blockDamage;

        // Throws are useful against blocking opponents
        if (move.isThrow) {
            score += 20.0;
        }
    }
    else {

        score += move.damage;

        // Bonus if the attack could defeat the opponent
        if (move.damage >= inputs.oppHealth) {
            score += 50.0;
        }
    }

    // Prefer faster attacks
    score -= move.startupFrames * 0.1;

    // Adjust aggression when bot health is low
    if (inputs.botHealth < 250.0f) {
        score -= 10.0;
    }

    return score;
}

// Evaluate blocking and movement actions
double CPUAlgorithm::evaluateOtherAction(
    const CPUInputs& inputs,
    uint64_t& action
) {

    action = ACTION_NONE;

    // Determine backward direction
    uint64_t backward =
        inputs.isFacingRight
        ? ACTION_MOVE_LEFT
        : ACTION_MOVE_RIGHT;

    // Low health: block and retreat
    if (inputs.botHealth < 250.0f) {

        action = ACTION_BLOCK | backward;

        return 30.0 +
            (250.0f - inputs.botHealth) * 0.1;
    }

    // Opponent cannot be hit: reposition
    if (!inputs.isOppHittable) {

        action = backward;

        return 20.0;
    }

    return 0.0;
}

// Main brute-force algorithm
CPUOutput CPUAlgorithm::bruteForce(
    const CPUInputs& inputs,
    const std::unordered_map<uint64_t, Move>& moves
) {

    CPUOutput output;

    double bestScore = 0.0;

    // Search through every move in the hashmap
    for (const auto& [key, move] : moves) {

        // Skip invalid moves
        if (!isValidMove(inputs, move)) {
            continue;
        }

        // Calculate move score
        double score = evaluateMove(inputs, move);

        // Compare against current best move
        if (score > bestScore) {

            bestScore = score;

            output.selectedMove = &move;
            output.moveKey = key;
            output.actionBitmask = ACTION_NONE;
            output.score = score;
        }
    }

    // Evaluate other possible actions
    uint64_t otherAction = ACTION_NONE;

    double actionScore =
        evaluateOtherAction(inputs, otherAction);

    // Compare action score against move score
    if (actionScore > bestScore) {

        output.selectedMove = nullptr;
        output.moveKey = 0;

        output.actionBitmask = otherAction;
        output.score = actionScore;
    }

    return output;
}

