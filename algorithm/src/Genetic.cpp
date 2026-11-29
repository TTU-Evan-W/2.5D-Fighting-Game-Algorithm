/**
 * @file      Genetic.cpp
 * @brief     See Genetic.h
 */
#include "include/Genetic.h"

#include <algorithm>
#include <limits>
#include <numeric>
#include <sstream>
#include <stdexcept>

using json = nlohmann::json;

Genetic::Genetic(int nActions, int nFeatures, unsigned seed)
    : m_nActions(nActions), m_nFeatures(nFeatures), m_rng(seed)
{
    for (int i = 0; i < cfg::GA_POP; ++i) m_pop.push_back(randomGenome());
    m_best = m_pop[0];
}

Genetic::Genome Genetic::randomGenome()
{
    std::normal_distribution<float> d(0.0f, 0.5f);
    Genome g(static_cast<size_t>(m_nActions) * m_nFeatures);
    for (float& w : g) w = d(m_rng);
    return g;
}

int Genetic::decide(const Snapshot&, const Features& f, const std::vector<bool>& legal, float)
{
    const Genome& w = m_eval ? m_best : m_pop[m_idx];
    int best = -1;
    float bestScore = -std::numeric_limits<float>::infinity();
    for (int a = 0; a < m_nActions; ++a) {
        if (!legal[a]) continue;
        float score = 0.0f;
        const float* row = &w[static_cast<size_t>(a) * m_nFeatures];
        for (int k = 0; k < m_nFeatures; ++k) score += row[k] * f[k];
        if (best < 0 || score > bestScore) { best = a; bestScore = score; }
    }
    return best < 0 ? 0 : best;
}

void Genetic::endTrial(const TrialResult& r)
{
    if (m_eval) return;
    m_scores.push_back(r.fitness());
    if (static_cast<int>(m_scores.size()) < cfg::GA_TRIALS) return;
    float sum = std::accumulate(m_scores.begin(), m_scores.end(), 0.0f);
    m_avg.push_back(sum / m_scores.size());
    m_scores.clear();
    if (++m_idx == static_cast<int>(m_pop.size())) evolve();
}

const Genetic::Genome& Genetic::tournament()
{
    std::vector<int> idx(m_pop.size());
    std::iota(idx.begin(), idx.end(), 0);
    std::shuffle(idx.begin(), idx.end(), m_rng);          // GA_TOURN distinct picks
    int best = idx[0];
    for (int i = 1; i < cfg::GA_TOURN; ++i) if (m_avg[idx[i]] > m_avg[best]) best = idx[i];
    return m_pop[best];
}

void Genetic::evolve()
{
    std::vector<int> order(m_pop.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return m_avg[a] > m_avg[b]; });

    m_best = m_pop[order[0]];
    m_bestFit = m_avg[order[0]];
    float mean = std::accumulate(m_avg.begin(), m_avg.end(), 0.0f) / m_avg.size();
    float worst = *std::min_element(m_avg.begin(), m_avg.end());
    m_history.push_back({ static_cast<float>(m_generation), m_bestFit, mean, worst });
    genReady = true;
    genReport[0] = static_cast<float>(m_generation);
    genReport[1] = m_bestFit;
    genReport[2] = mean;
    genReport[3] = worst;

    std::vector<Genome> next;
    for (int e = 0; e < cfg::GA_ELITE; ++e) next.push_back(m_pop[order[e]]);
    std::uniform_real_distribution<float> chance(0.0f, 1.0f);
    std::normal_distribution<float> noise(0.0f, cfg::GA_MUT_SIGMA);
    while (next.size() < m_pop.size()) {
        const Genome& a = tournament();
        const Genome& b = tournament();
        Genome child(a.size());
        for (size_t i = 0; i < a.size(); ++i) {
            child[i] = chance(m_rng) < 0.5f ? a[i] : b[i];              // uniform crossover
            if (chance(m_rng) < cfg::GA_MUT_RATE) child[i] += noise(m_rng);  // mutation
        }
        next.push_back(std::move(child));
    }
    m_pop = std::move(next);
    ++m_generation;
    m_idx = 0;
    m_avg.clear();
}

std::string Genetic::status() const
{
    std::ostringstream o;
    o.setf(std::ios::fixed);
    o.precision(2);
    if (m_eval) { o << "best of generation " << (m_generation - 1) << " (fit " << m_bestFit << ")"; return o.str(); }
    o << "gen " << m_generation << " indiv " << (m_idx + 1) << '/' << m_pop.size()
        << " match " << (m_scores.size() + 1) << '/' << cfg::GA_TRIALS << " best " << m_bestFit;
    return o.str();
}

// ---- save format ----

static json toRows(const std::vector<float>& g, int nA, int nF)
{
    json rows = json::array();
    for (int a = 0; a < nA; ++a)
        rows.push_back(std::vector<float>(g.begin() + static_cast<size_t>(a) * nF,
            g.begin() + static_cast<size_t>(a + 1) * nF));
    return rows;
}

static std::vector<float> fromRows(const json& rows, int nA, int nF)
{
    if (!rows.is_array() || static_cast<int>(rows.size()) != nA)
        throw std::runtime_error("saved genome has a different shape");
    std::vector<float> g;
    g.reserve(static_cast<size_t>(nA) * nF);
    for (const auto& r : rows) {
        auto v = r.get<std::vector<float>>();
        if (static_cast<int>(v.size()) != nF) throw std::runtime_error("saved genome has a different shape");
        g.insert(g.end(), v.begin(), v.end());
    }
    return g;
}

json Genetic::toJson() const
{
    json d;
    d["n_actions"] = m_nActions;
    d["n_features"] = m_nFeatures;
    d["generation"] = m_generation;
    d["idx"] = m_idx;
    d["scores"] = m_scores;
    d["avg"] = m_avg;
    d["best"] = toRows(m_best, m_nActions, m_nFeatures);
    d["best_fit"] = m_bestFit;
    json pop = json::array();
    for (const Genome& g : m_pop) pop.push_back(toRows(g, m_nActions, m_nFeatures));
    d["pop"] = pop;
    json hist = json::array();
    for (const auto& h : m_history) hist.push_back({ static_cast<int>(h[0]), h[1], h[2], h[3] });
    d["history"] = hist;
    return d;
}

void Genetic::loadJson(const json& d)
{
    if (d.at("n_actions").get<int>() != m_nActions || d.at("n_features").get<int>() != m_nFeatures)
        throw std::runtime_error("saved genome has a different shape");
    std::vector<Genome> pop;
    for (const auto& g : d.at("pop")) pop.push_back(fromRows(g, m_nActions, m_nFeatures));
    m_best = fromRows(d.at("best"), m_nActions, m_nFeatures);
    m_pop = std::move(pop);
    m_generation = d.at("generation").get<int>();
    m_idx = d.at("idx").get<int>();
    m_scores = d.at("scores").get<std::vector<float>>();
    m_avg = d.at("avg").get<std::vector<float>>();
    m_bestFit = d.at("best_fit").get<float>();
    m_history.clear();
    for (const auto& h : d.at("history"))
        m_history.push_back({ h[0].get<float>(), h[1].get<float>(), h[2].get<float>(), h[3].get<float>() });
}