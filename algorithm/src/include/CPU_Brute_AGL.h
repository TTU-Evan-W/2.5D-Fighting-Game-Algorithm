#pragma once
/**
 * @file      CPU_Brute_AGL.h
 * @brief     Brute force: every decision scores every legal attack and keeps the best.
 *            Nothing is learned. Same rules as before, now run through the shared trainer so it
 *            plays on the same action list as genetic and Q-learning.
 *
 *  valid move   opponent hittable (not knocked down), air moves only while airborne,
 *               distance <= the move's range (unlimited for -1, 0 when the JSON has none)
 *  move score   opponent blocking: block damage, +20 for a throw
 *               otherwise: damage, +50 if it would finish the opponent
 *               then -0.1 per startup frame, and -10 when the bot is below 25% health
 *  other action bot below 25% health: block and back away, 30 + 0.1 per point under 250
 *               opponent not hittable: back away, 20
 *  pick         the highest score above 0; if nothing beats 0, do nothing
 */
#include <cstdint>
#include <string>
#include <vector>

#include "Action.h"
#include "Brain.h"

 // Inputs, filled from the snapshot. Health is out of 1000 like before; damage is in percent.
struct CPUInputs {
    float botHealth = 1000.0f;
    float oppHealth = 1000.0f;
    float relDistance = 0.0f;

    bool isFacingRight = true;
    bool isOppBlocking = false;
    bool isPlayerAirborne = false;
    bool isOppHittable = true;
};

// Output: which action to play and its score
struct CPUOutput {
    int action = 0;               // index into the action list
    const Move* selectedMove = nullptr;   // the JSON move, when the pick is an attack
    double score = 0.0;
};

class CPUAlgorithm : public Brain {
public:
    explicit CPUAlgorithm(const std::vector<Action>& actions);

    CPUOutput bruteForce(const CPUInputs& inputs, const std::vector<bool>& legal) const;

    // Brain interface
    std::string name() const override { return "bruteforce"; }
    bool learns() const override { return false; }
    void beginTrial(bool) override {}
    int decide(const Snapshot& s, const Features& f, const std::vector<bool>& legal, float reward) override;
    void endTrial(const TrialResult&) override {}
    std::string status() const override { return "brute force"; }
    nlohmann::json toJson() const override { return nlohmann::json::object(); }
    void loadJson(const nlohmann::json&) override {}

    static CPUInputs inputsFrom(const Snapshot& s);
    double lastScore() const { return m_lastScore; }

private:
    const std::vector<Action>& m_actions;
    int m_idle, m_back;
    double m_lastScore = 0.0;

    bool isValidMove(const CPUInputs& inputs, const Move& move) const;
    double evaluateMove(const CPUInputs& inputs, const Move& move) const;
    double evaluateOtherAction(const CPUInputs& inputs, int& action) const;
};