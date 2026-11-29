/**
 * @file      CPU_Brute_AGL.cpp
 * @brief     See CPU_Brute_AGL.h.
 *
 * Changes from the first version, so it runs inside AlgorithmCore:
 *  - It picks from the shared action list (basic and combo attacks plus the fixed actions)
 *    instead of the whole move map, so the super and specials are not options.
 *  - "Block" and "back away" are the holdBack action (holding back blocks).
 *  - The finishing check compares damage and health in the same units (percent). Before, the
 *    JSON damage (percent) was compared to health out of 1000, so it never fired.
 *  - Like before, it has no escapes, parry or throw escape. In air hitstun it does nothing.
 */
#include "include/CPU_Brute_AGL.h"

#include <limits>

namespace {
    constexpr float  LOW_HEALTH = 250.0f;     // out of 1000
    constexpr double THROW_BONUS = 20.0;
    constexpr double KILL_BONUS = 50.0;
    constexpr double STARTUP_WEIGHT = 0.1;
    constexpr double LOW_HEALTH_PENALTY = 10.0;
    constexpr double BLOCK_BASE = 30.0;
    constexpr double BLOCK_PER_POINT = 0.1;
    constexpr double REPOSITION = 20.0;
}

CPUAlgorithm::CPUAlgorithm(const std::vector<Action>& actions)
    : m_actions(actions)
    , m_idle(actionIndex(actions, "idle"))
    , m_back(actionIndex(actions, "holdBack"))
{}

CPUInputs CPUAlgorithm::inputsFrom(const Snapshot& s)
{
    CPUInputs in;
    in.botHealth = s.myHp * 1000.0f;
    in.oppHealth = s.oppHp * 1000.0f;
    in.relDistance = s.dx;
    in.isFacingRight = s.facingRight;
    in.isOppBlocking = s.oppBlocking;
    in.isPlayerAirborne = s.meAir;
    in.isOppHittable = !s.oppDown;
    return in;
}

// Check whether a move is valid
bool CPUAlgorithm::isValidMove(const CPUInputs& inputs, const Move& move) const
{
    if (!inputs.isOppHittable) return false;                               // opponent must be hittable
    if (move.in_air_required && !inputs.isPlayerAirborne) return false;    // airborne requirement
    return inputs.relDistance <= static_cast<float>(move.range);           // attack range
}

// Evaluate the usefulness of an attack
double CPUAlgorithm::evaluateMove(const CPUInputs& inputs, const Move& move) const
{
    double score = 0.0;
    if (inputs.isOppBlocking) {
        score += move.blockDamage;
        if (move.isThrow) score += THROW_BONUS;          // throws beat blocking
    }
    else {
        score += move.damagePercent;
        // bonus if the attack could defeat the opponent (both in percent of health)
        if (move.damagePercent >= inputs.oppHealth / 10.0) score += KILL_BONUS;
    }
    score -= move.startupFrames * STARTUP_WEIGHT;        // prefer faster attacks
    if (inputs.botHealth < LOW_HEALTH) score -= LOW_HEALTH_PENALTY;   // less aggressive when low
    return score;
}

// Evaluate blocking and movement actions
double CPUAlgorithm::evaluateOtherAction(const CPUInputs& inputs, int& action) const
{
    action = m_idle;
    if (inputs.botHealth < LOW_HEALTH) {                 // low health: block and retreat
        action = m_back;
        return BLOCK_BASE + (LOW_HEALTH - inputs.botHealth) * BLOCK_PER_POINT;
    }
    if (!inputs.isOppHittable) {                         // opponent cannot be hit: reposition
        action = m_back;
        return REPOSITION;
    }
    return 0.0;
}

// Main brute-force search over every legal attack
CPUOutput CPUAlgorithm::bruteForce(const CPUInputs& inputs, const std::vector<bool>& legal) const
{
    CPUOutput output;
    output.action = m_idle;
    double bestScore = 0.0;

    for (size_t i = 0; i < m_actions.size(); ++i) {
        const Action& a = m_actions[i];
        if (!a.attack || !a.hasMove || !legal[i]) continue;
        if (!isValidMove(inputs, a.move)) continue;
        double score = evaluateMove(inputs, a.move);
        if (score > bestScore) {
            bestScore = score;
            output.action = static_cast<int>(i);
            output.selectedMove = &a.move;
            output.score = score;
        }
    }

    int otherAction = m_idle;
    double actionScore = evaluateOtherAction(inputs, otherAction);
    if (actionScore > bestScore) {
        output.action = otherAction;
        output.selectedMove = nullptr;
        output.score = actionScore;
    }
    return output;
}

int CPUAlgorithm::decide(const Snapshot& s, const Features&, const std::vector<bool>& legal, float)
{
    if (s.airEscapeOnly) {                               // no escapes in brute force
        m_lastScore = 0.0;
        return m_idle;
    }
    CPUOutput out = bruteForce(inputsFrom(s), legal);
    m_lastScore = out.score;
    return out.action;
}