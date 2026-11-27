// QLearning.cpp
#include "include/QLearning.h"
#include <algorithm>
#include <cfloat>

QLearning::QLearning(const std::vector<Action>& actions, unsigned seed)
    : m_actions(actions), m_q((size_t)NUM_STATES* actions.size(), 0.0f), m_rng(seed) {}

int QLearning::buildState(const Snapshot& s) const
{
    int dist = (s.dist <= SHORT_REACH) ? 0 : (s.dist <= FAR_START ? 1 : 2);
    int move = (int)s.oppMove;                                   // 0..6
    float diff = s.myHealth - s.oppHealth;
    int health = diff < -0.1f ? 0 : (diff > 0.1f ? 2 : 1);       // behind, even, ahead
    int meter = s.myMeter >= 0.50f ? 2 : (s.myMeter >= 0.25f ? 1 : 0);   // <1 bar, 1 bar, 2+ bars
    int air = s.oppAirborne ? 1 : 0;
    return ((((dist * 7 + move) * 3 + health) * 3 + meter) * 2) + air;
}

void QLearning::decide(const Snapshot& s, bool airEscapeOnly, float rewardSinceLast, std::deque<Token>& out)
{
    const int state = buildState(s);

    // legal actions for this snapshot
    std::vector<int> legal;
    for (int a = 0; a < (int)m_actions.size(); ++a)
        if (isLegal(m_actions[a], s, airEscapeOnly)) legal.push_back(a);
    if (legal.empty()) return;   // nothing to choose; the bot idles this cycle

    // learn from the previous decision, using the best legal value in the new state
    if (m_training && m_lastState >= 0) {
        float bestNext = -FLT_MAX;
        for (int a : legal) bestNext = std::max(bestNext, qv(state, a));
        float& cell = q(m_lastState, m_lastAction);
        cell += alpha * (rewardSinceLast + gamma * bestNext - cell);
    }

    int action;
    std::uniform_real_distribution<float> chance(0.0f, 1.0f);
    if (m_training && chance(m_rng) < epsilon) {
        std::uniform_int_distribution<int> pick(0, (int)legal.size() - 1);
        action = legal[pick(m_rng)];
    }
    else {
        action = legal[0];
        for (int a : legal) if (qv(state, a) > qv(state, action)) action = a;
    }

    m_lastState = state;
    m_lastAction = action;
    if (m_training) epsilon = std::max(epsilonMin, epsilon * epsilonDecay);
    emitAction(m_actions[action], out);
}

void QLearning::onInterrupted() {}

void QLearning::onTrialEnd(float winLossReward)
{
    if (m_training && m_lastState >= 0) {          // terminal update: no next state
        float& cell = q(m_lastState, m_lastAction);
        cell += alpha * (winLossReward - cell);
    }
    m_lastState = -1;
    m_lastAction = -1;
}