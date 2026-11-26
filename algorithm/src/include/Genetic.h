// Genetic.h
#pragma once
#include <vector>
#include <deque>
#include <random>
#include "Snapshot.h"
#include "Action.h"

class Genetic {
public:
    static constexpr int NUM_FEATURES = 20;
    static constexpr int POP_SIZE = 16;
    static constexpr int TRIALS_PER_INDIVIDUAL = 3;
    static constexpr int ELITES = 2;
    static constexpr int TOURNAMENT_K = 3;
    static constexpr float MUTATION_RATE = 0.05f;   // chance per weight
    static constexpr float MUTATION_SIGMA = 0.2f;

    explicit Genetic(const std::vector<Action>& actions, unsigned seed = 12345);

    // Called when FrameInput.needAction is true.
    void decide(const Snapshot& s, bool airEscapeOnly, std::deque<Token>& out);
    // Called when FrameInput.trialEnded is true.
    void onTrialEnd(float fitness);

    // Training off: always play the best genome found so far.
    void setTraining(bool on) { m_training = on; }
    const std::vector<float>& bestGenome() const { return m_best; }
    void loadBest(const std::vector<float>& g) { if (g.size() == m_best.size()) { m_best = g; m_hasBest = true; } }

    int generation() const { return m_generation; }
    int individual() const { return m_current; }

private:
    struct Individual { std::vector<float> genome; float fitnessSum = 0.0f; int trials = 0; float fitness() const { return trials ? fitnessSum / trials : 0.0f; } };

    const std::vector<Action>& m_actions;
    std::vector<Individual> m_pop;
    std::vector<float> m_best;   // best averaged genome seen so far (sized like a genome)
    float m_bestFitness = -1.0f;
    bool  m_hasBest = false, m_training = true;
    int   m_current = 0, m_generation = 0;
    std::mt19937 m_rng;

    void buildFeatures(const Snapshot& s, float* f) const;
    const std::vector<float>& activeGenome() const;
    void nextGeneration();
    int  tournament();
};