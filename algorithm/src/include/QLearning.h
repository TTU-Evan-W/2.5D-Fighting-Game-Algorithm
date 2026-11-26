// QLearning.h
#pragma once
#include <vector>
#include <deque>
#include <random>
#include "Snapshot.h"
#include "Action.h"

class QLearning {
public:
    // distance(3) x oppMove(7) x health(3) x meter(3) x oppAirborne(2)
    static constexpr int NUM_STATES = 3 * 7 * 3 * 3 * 2;

    explicit QLearning(const std::vector<Action>& actions, unsigned seed = 54321);

    void decide(const Snapshot& s, bool airEscapeOnly, float rewardSinceLast, std::deque<Token>& out);
    void onInterrupted();                    // nothing to clear: the damage taken arrives as the next reward
    void onTrialEnd(float winLossReward);    // terminal update, then clear last state/action

    void setTraining(bool on) { m_training = on; }
    const std::vector<float>& table() const { return m_q; }
    void loadTable(const std::vector<float>& t) { if (t.size() == m_q.size()) m_q = t; }

    float epsilon = 0.3f;          // exploration chance, decays over time
    float alpha = 0.1f;            // learning rate
    float gamma = 0.9f;            // discount
    float epsilonMin = 0.05f;
    float epsilonDecay = 0.9995f;  // multiplied in after each decision

private:
    const std::vector<Action>& m_actions;
    std::vector<float> m_q;        // m_q[state * numActions + action]
    int m_lastState = -1, m_lastAction = -1;
    bool m_training = true;
    std::mt19937 m_rng;

    int   buildState(const Snapshot& s) const;
    float& q(int s, int a) { return m_q[(size_t)s * m_actions.size() + a]; }
    float  qv(int s, int a) const { return m_q[(size_t)s * m_actions.size() + a]; }
};