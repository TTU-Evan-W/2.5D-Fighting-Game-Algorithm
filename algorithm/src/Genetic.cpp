// Genetic.cpp
#include "include/Genetic.h"
#include <algorithm>
#include <cfloat>

Genetic::Genetic(const std::vector<Action>& actions, unsigned seed)
    : m_actions(actions), m_rng(seed)
{
    std::uniform_real_distribution<float> d(-1.0f, 1.0f);
    m_pop.resize(POP_SIZE);
    for (auto& ind : m_pop) {
        ind.genome.resize(m_actions.size() * NUM_FEATURES);
        for (float& w : ind.genome) w = d(m_rng);
    }
    m_best.assign(m_actions.size() * NUM_FEATURES, 0.0f);
}

void Genetic::buildFeatures(const Snapshot& s, float* f) const
{
    int i = 0;
    f[i++] = s.distNorm();
    f[i++] = s.inShortReach ? 1.0f : 0.0f;
    f[i++] = s.heightDiff;                          // signed, about -1..1
    for (int c = 0; c < (int)MoveCat::COUNT; ++c)   // one-hot opponent move category (7 values)
        f[i++] = ((int)s.oppMove == c) ? 1.0f : 0.0f;
    f[i++] = s.myHealth;
    f[i++] = s.oppHealth;
    f[i++] = s.myMeter;
    f[i++] = s.myMeter >= 0.25f ? 1.0f : 0.0f;      // one bar: roll escape affordable
    f[i++] = s.myMeter >= 0.50f ? 1.0f : 0.0f;      // two bars: air escapes affordable
    f[i++] = s.meAirborne ? 1.0f : 0.0f;
    f[i++] = s.oppAirborne ? 1.0f : 0.0f;
    f[i++] = s.meAirHitstun ? 1.0f : 0.0f;
    // i == 19 here; one spare slot (wall distance, opponent meter)
    f[i++] = 0.0f;
    // NOTE: facingRight is deliberately NOT a feature. Everything above is side-agnostic,
    // so one genome plays correctly on both sides of the screen.
}

const std::vector<float>& Genetic::activeGenome() const
{
    if (!m_training && m_hasBest) return m_best;
    return m_pop[m_current].genome;
}

void Genetic::decide(const Snapshot& s, bool airEscapeOnly, std::deque<Token>& out)
{
    float f[NUM_FEATURES];
    buildFeatures(s, f);
    const std::vector<float>& g = activeGenome();

    int best = -1;
    float bestScore = -FLT_MAX;
    for (int a = 0; a < (int)m_actions.size(); ++a) {
        if (!isLegal(m_actions[a], s, airEscapeOnly)) continue;   // action filter: never picks an illegal action
        float score = 0.0f;
        for (int k = 0; k < NUM_FEATURES; ++k) score += g[a * NUM_FEATURES + k] * f[k];
        if (score > bestScore) { bestScore = score; best = a; }
    }
    if (best < 0) return;   // nothing legal: queue stays empty, so the bot idles this cycle
    emitAction(m_actions[best], out);
}

void Genetic::onTrialEnd(float fitness)
{
    if (!m_training) return;
    Individual& ind = m_pop[m_current];
    ind.fitnessSum += fitness;
    ind.trials++;

    if (ind.trials < TRIALS_PER_INDIVIDUAL) return;   // same genome gets another trial

    if (ind.fitness() > m_bestFitness) {              // track the best AVERAGED individual
        m_bestFitness = ind.fitness();
        m_best = ind.genome;
        m_hasBest = true;
    }
    if (++m_current >= POP_SIZE) nextGeneration();
}

int Genetic::tournament()
{
    std::uniform_int_distribution<int> pick(0, POP_SIZE - 1);
    int best = pick(m_rng);
    for (int i = 1; i < TOURNAMENT_K; ++i) {
        int c = pick(m_rng);
        if (m_pop[c].fitness() > m_pop[best].fitness()) best = c;
    }
    return best;
}

void Genetic::nextGeneration()
{
    std::vector<int> order(POP_SIZE);
    for (int i = 0; i < POP_SIZE; ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&](int a, int b) { return m_pop[a].fitness() > m_pop[b].fitness(); });

    std::vector<Individual> next;
    for (int e = 0; e < ELITES; ++e) {                 // elites carried over unchanged
        Individual c; c.genome = m_pop[order[e]].genome;
        next.push_back(std::move(c));
    }
    std::uniform_real_distribution<float> chance(0.0f, 1.0f);
    std::normal_distribution<float> noise(0.0f, MUTATION_SIGMA);
    while ((int)next.size() < POP_SIZE) {
        const auto& pa = m_pop[tournament()].genome;
        const auto& pb = m_pop[tournament()].genome;
        Individual child; child.genome.resize(pa.size());
        for (size_t i = 0; i < pa.size(); ++i) {       // uniform crossover, then mutation
            child.genome[i] = (chance(m_rng) < 0.5f) ? pa[i] : pb[i];
            if (chance(m_rng) < MUTATION_RATE) child.genome[i] += noise(m_rng);
        }
        next.push_back(std::move(child));
    }
    m_pop = std::move(next);
    m_current = 0;
    m_generation++;
}