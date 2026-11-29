/**
 * @file      QLearning.cpp
 * @brief     See QLearning.h
 */
#include "include/QLearning.h"

#include <algorithm>
#include <sstream>
#include <stdexcept>

using json = nlohmann::json;

QLearning::QLearning(int nActions, unsigned seed)
    : m_nActions(nActions), m_rng(seed), m_q(static_cast<size_t>(N_STATES)* nActions, 0.0f) {}

int QLearning::stateIndex(const Snapshot& s)
{
    int d = s.shortReach ? 0 : (s.farAway ? 2 : 1);
    double diff = static_cast<double>(s.myHp) - static_cast<double>(s.oppHp);   // in double
    int h = diff < -HP_BAND ? 0 : (diff > HP_BAND ? 2 : 1);
    int m = s.myMeter < 0.25f ? 0 : (s.myMeter < 0.5f ? 1 : 2);
    int a = s.oppAir ? 1 : 0;
    return (((d * 7 + static_cast<int>(s.oppCat)) * 3 + h) * 3 + m) * 2 + a;
}

int QLearning::decide(const Snapshot& snap, const Features&, const std::vector<bool>& legal, float reward)
{
    const int s = stateIndex(snap);
    std::vector<int> legalIdx;
    for (int a = 0; a < m_nActions; ++a) if (legal[a]) legalIdx.push_back(a);
    if (legalIdx.empty()) return 0;

    float bestHere = q(s, legalIdx[0]);
    for (int a : legalIdx) bestHere = std::max(bestHere, q(s, a));

    if (m_prevState >= 0 && !m_eval) {           // learn from the previous decision
        float target = reward + cfg::Q_GAMMA * bestHere;
        float& cell = q(m_prevState, m_prevAction);
        cell += cfg::Q_ALPHA * (target - cell);
        bestHere = q(s, legalIdx[0]);            // the update can touch this state too
        for (int a : legalIdx) bestHere = std::max(bestHere, q(s, a));
    }

    int action;
    std::uniform_real_distribution<float> chance(0.0f, 1.0f);
    if (!m_eval && chance(m_rng) < m_eps) {
        std::uniform_int_distribution<size_t> pick(0, legalIdx.size() - 1);
        action = legalIdx[pick(m_rng)];
    }
    else {
        std::vector<int> ties;                   // random among the best, like the Python
        for (int a : legalIdx) if (q(s, a) == bestHere) ties.push_back(a);
        std::uniform_int_distribution<size_t> pick(0, ties.size() - 1);
        action = ties[pick(m_rng)];
    }
    m_prevState = s;
    m_prevAction = action;
    return action;
}

void QLearning::endTrial(const TrialResult& r)
{
    if (m_eval) return;
    if (m_prevState >= 0) {                      // terminal update: no next state
        float& cell = q(m_prevState, m_prevAction);
        cell += cfg::Q_ALPHA * (r.finalReward() - cell);
    }
    ++m_episodes;
    m_eps = std::max(cfg::Q_EPS_END, m_eps * cfg::Q_EPS_DECAY);
}

std::string QLearning::status() const
{
    std::ostringstream o;
    o.setf(std::ios::fixed);
    o.precision(2);
    if (m_eval) o << "greedy, trained on " << m_episodes << " matches";
    else o << "match " << (m_episodes + 1) << " eps " << m_eps;
    return o.str();
}

json QLearning::toJson() const
{
    json rows = json::array();
    for (int s = 0; s < N_STATES; ++s)
        rows.push_back(std::vector<float>(m_q.begin() + static_cast<size_t>(s) * m_nActions,
            m_q.begin() + static_cast<size_t>(s + 1) * m_nActions));
    return { { "n_actions", m_nActions },{ "eps", m_eps },{ "episodes", m_episodes },{ "q", rows } };
}

void QLearning::loadJson(const json& d)
{
    const json& rows = d.at("q");
    if (!rows.is_array() || static_cast<int>(rows.size()) != N_STATES)
        throw std::runtime_error("saved Q-table has a different shape");
    std::vector<float> q;
    q.reserve(m_q.size());
    for (const auto& r : rows) {
        auto v = r.get<std::vector<float>>();
        if (static_cast<int>(v.size()) != m_nActions) throw std::runtime_error("saved Q-table has a different shape");
        q.insert(q.end(), v.begin(), v.end());
    }
    m_q = std::move(q);
    m_eps = d.at("eps").get<float>();
    m_episodes = d.at("episodes").get<int>();
}