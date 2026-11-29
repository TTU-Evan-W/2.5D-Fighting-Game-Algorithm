#pragma once
/**
 * @file      QLearning.h
 * @brief     Plain Q-table, trained while it plays.
 *            378 states = distance(3) x opponent move(7) x health(3) x meter(3) x opponent airborne(2).
 */
#include <random>
#include <vector>

#include "Brain.h"

class QLearning : public Brain {
public:
    static constexpr int N_STATES = 3 * 7 * 3 * 3 * 2;
    static constexpr double HP_BAND = 0.15;   // compared in double

    explicit QLearning(int nActions, unsigned seed = 0);

    static int stateIndex(const Snapshot& s);

    std::string name() const override { return "qlearning"; }
    void beginTrial(bool evalMode) override { m_eval = evalMode; m_prevState = -1; m_prevAction = -1; }
    int decide(const Snapshot& s, const Features& f, const std::vector<bool>& legal, float reward) override;
    void endTrial(const TrialResult& r) override;
    std::string status() const override;
    nlohmann::json toJson() const override;
    void loadJson(const nlohmann::json& d) override;

    float epsilon() const { return m_eps; }
    int episodes() const { return m_episodes; }

private:
    int m_nActions;
    std::mt19937 m_rng;
    std::vector<float> m_q;            // m_q[state * nActions + action]
    float m_eps = cfg::Q_EPS_START;
    int m_episodes = 0;
    int m_prevState = -1, m_prevAction = -1;
    bool m_eval = false;

    float& q(int s, int a) { return m_q[static_cast<size_t>(s) * m_nActions + a]; }
};