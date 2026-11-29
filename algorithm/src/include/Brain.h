#pragma once
/**
 * @file      Brain.h
 * @brief     What the trainer needs from an algorithm. Genetic, QLearning and CPUAlgorithm (brute
 *            force) all implement it, so one match loop runs all three.
 */
#include <string>
#include <vector>

#include "Snapshot.h"
#include "json.hpp"

class Brain {
public:
    virtual ~Brain() = default;

    virtual std::string name() const = 0;                 // "genetic", "qlearning", "bruteforce"
    virtual bool learns() const { return true; }          // false: nothing to train or save

    virtual void beginTrial(bool evalMode) = 0;
    // Pick an action index. `legal` has one entry per action; at least one is true.
    // `reward` is the damage swing since the last decision (Q-learning uses it).
    virtual int decide(const Snapshot& s, const Features& f, const std::vector<bool>& legal, float reward) = 0;
    virtual void endTrial(const TrialResult& r) = 0;

    virtual std::string status() const = 0;               // one line for the console

    // Save format
    virtual nlohmann::json toJson() const = 0;
    virtual void loadJson(const nlohmann::json& d) = 0;   // throws std::runtime_error on a mismatch

    // Genetic sets this when a generation finishes: {generation, best, mean, worst}
    bool genReady = false;
    float genReport[4] = { 0, 0, 0, 0 };
};