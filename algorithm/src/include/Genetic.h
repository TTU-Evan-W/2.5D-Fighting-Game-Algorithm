#pragma once
/**
 * @file      Genetic.h
 * @brief     Genetic algorithm. Genome = one weight row per action;
 *            score of an action = its row . features; the bot plays the best legal score.
 *            Each individual plays GA_TRIALS matches and its fitness is their average.
 */
#include <random>
#include <vector>

#include "Brain.h"

class Genetic : public Brain {
public:
    Genetic(int nActions, int nFeatures = N_FEATURES, unsigned seed = 0);

    std::string name() const override { return "genetic"; }
    void beginTrial(bool evalMode) override { m_eval = evalMode; }
    int decide(const Snapshot& s, const Features& f, const std::vector<bool>& legal, float reward) override;
    void endTrial(const TrialResult& r) override;
    std::string status() const override;
    nlohmann::json toJson() const override;
    void loadJson(const nlohmann::json& d) override;

    int generation() const { return m_generation; }

private:
    using Genome = std::vector<float>;            // nActions * nFeatures, row per action

    int m_nActions, m_nFeatures;
    std::mt19937 m_rng;
    std::vector<Genome> m_pop;
    int m_generation = 0;
    int m_idx = 0;                     // individual being tested
    std::vector<float> m_scores;       // fitness of this individual's matches so far
    std::vector<float> m_avg;          // averaged fitness of the finished individuals
    Genome m_best;                     // winner of the last finished generation
    float m_bestFit = 0.0f;
    std::vector<std::array<float, 4>> m_history;   // generation, best, mean, worst
    bool m_eval = false;

    Genome randomGenome();
    const Genome& tournament();
    void evolve();
};