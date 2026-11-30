#pragma once
/**
 * @file      Trainer.h
 * @brief     (Header only, so no new .cpp to add to the build.)
 *            The match loop shared by all three algorithms: reset with SHARE,
 *            play one match deciding whenever the bot is free, score it, hand the result to the
 *            brain, autosave while training. AlgorithmCore runs it on its worker thread.
 *            The game and the pad sit behind two small interfaces so the loop can be tested
 *            without the game (see FakeReader in the test).
 */
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "Action.h"
#include "Brain.h"
#include "Persist.h"
#include "Snapshot.h"
#include "TokenPlayer.h"

 // Where frames come from. read() returns false when nothing could be read (no match, bad pointer).
class GameReader {
public:
    virtual ~GameReader() = default;
    virtual bool read(RawState& out) = 0;
};

// Where button masks go
class GamePad {
public:
    virtual ~GamePad() = default;
    virtual void apply(uint64_t mask) = 0;
    void releaseAll() { apply(0); }
    // Tap SHARE, which resets practice mode. Override it to fake a reset in tests.
    virtual void resetMatch();
};

class Trainer {
public:
    Trainer(GameReader& reader, GamePad& pad, Brain& brain, const std::vector<Action>& actions,
        const MoveMap& oppMoves, std::string character, std::string modelDir,
        const std::atomic<bool>& running);

    // Plays matches until `running` turns false. training = learn and autosave (saves both files
    // when stopped); otherwise play the saved model greedily. Returns "" or the error that stopped it.
    std::string run(bool training);

    int matchesPlayed() const { return m_matches; }

private:
    GameReader& m_reader;
    GamePad& m_pad;
    Brain& m_brain;
    const std::vector<Action>& m_actions;
    SnapshotBuilder m_builder;
    TokenPlayer m_player;
    std::string m_character, m_modelDir;
    const std::atomic<bool>& m_running;
    int m_matches = 0;
    bool m_useShare = true;   // training: reset practice mode with SHARE; playing: wait for the game's next round

    bool resetMatch();                                    // false when stopped
    std::optional<TrialResult> runTrial(bool evalMode);   // nullopt when stopped mid-match
    void record(const TrialResult& r, bool evalMode, const std::string& status);
    void save(bool final);
};

// ==========================================
// Implementation
// ==========================================

using TrainerClock = std::chrono::steady_clock;

inline double trainerSecondsSince(TrainerClock::time_point t0)
{
    return std::chrono::duration<double>(TrainerClock::now() - t0).count();
}

inline void trainerSleep(double s)
{
    std::this_thread::sleep_for(std::chrono::duration<double>(s));
}


inline void GamePad::resetMatch()
{
    releaseAll();
    trainerSleep(cfg::POST_KO_WAIT_S);
    apply(InputMask::m_SHARE);
    trainerSleep(cfg::SHARE_HOLD_S);
    releaseAll();
}

inline Trainer::Trainer(GameReader& reader, GamePad& pad, Brain& brain, const std::vector<Action>& actions,
    const MoveMap& oppMoves, std::string character, std::string modelDir,
    const std::atomic<bool>& running)
    : m_reader(reader), m_pad(pad), m_brain(brain), m_actions(actions)
    , m_builder(oppMoves)
    , m_player([&pad](uint64_t mask) { pad.apply(mask); })
    , m_character(std::move(character)), m_modelDir(std::move(modelDir)), m_running(running)
{
}

inline bool Trainer::resetMatch()
{
    m_player.load({});
    if (!m_useShare) {
        // Not training (e.g. versus mode): never press SHARE. Play whenever the game says the
        // fighters can act (canFightersAct from the match type flags), mid-round included.
        // Both health bars above 0 keeps a KO frame from starting an empty round.
        m_pad.releaseAll();
        bool told = false;
        while (m_running.load()) {
            RawState raw;
            if (m_reader.read(raw) && raw.canAct && raw.me.health > 0.0f && raw.opp.health > 0.0f)
                return true;
            if (!told) { std::cout << "Waiting until the fighters can act..." << std::endl; told = true; }
            trainerSleep(0.05);
        }
        return false;
    }
    bool everRead = false;
    RawState last;
    for (int attempt = 0; attempt < 2; ++attempt) {
        m_pad.resetMatch();
        auto t0 = TrainerClock::now();
        while (trainerSecondsSince(t0) < cfg::REFILL_TIMEOUT_S) {
            if (!m_running.load()) return false;
            RawState raw;
            if (m_reader.read(raw)) {
                everRead = true;
                last = raw;
                if (raw.canAct && raw.me.health >= 0.99f && raw.opp.health >= 0.99f) return true;
            }
            trainerSleep(0.05);
        }
        std::cout << "SHARE reset attempt " << (attempt + 1) << " timed out, trying again" << std::endl;
    }
    // Say what the game looked like, so it is clear whether SHARE or the memory read is the problem
    std::string seen = everRead
        ? "last read: canAct " + std::to_string(last.canAct) + ", bot health " + std::to_string(last.me.health) +
        ", opponent health " + std::to_string(last.opp.health) + ", frame " + std::to_string(last.frame)
        : "the game could not be read at all";
    throw std::runtime_error("SHARE did not refill health (" + seen +
        "). Is the game window focused, and is it practice mode?");
}

inline std::optional<TrialResult> Trainer::runTrial(bool evalMode)
{
    if (!resetMatch()) return std::nullopt;
    m_builder.reset();
    m_brain.beginTrial(evalMode);

    int64_t lastFrame = -1;
    auto lastOk = TrainerClock::now();
    bool started = false;
    uint32_t start = 0;
    float startOpp = 1.0f, prevMe = 1.0f, prevOpp = 1.0f;
    uint32_t lastChange = 0;
    bool inEscape = false;
    int64_t nextDecision = 0;
    float reward = 0.0f;
    int attackFrames = 0;
    bool whiffArmed = false;            // an attack started and has not been judged yet
    float whiffFrom = 0.0f;             // opponent health when it started
    int whiffs = 0;
    int decisions = 0;
    double decideS = 0.0;
    auto wallStart = TrainerClock::now();
    float meHp = 1.0f, oppHp = 1.0f;
    int elapsed = 0;
    RawState raw;

    while (true) {
        if (!m_running.load()) {
            m_player.load({});
            m_pad.releaseAll();
            return std::nullopt;
        }
        if (!m_reader.read(raw)) {
            if (trainerSecondsSince(lastOk) > cfg::LOST_GAME_S)
                throw std::runtime_error("lost the game, is a match running?");
            trainerSleep(0.01);
            continue;
        }
        lastOk = TrainerClock::now();
        if (static_cast<int64_t>(raw.frame) == lastFrame) {
            trainerSleep(0.001);
            continue;
        }
        lastFrame = raw.frame;
        meHp = raw.me.health;
        oppHp = raw.opp.health;
        if (!started) {
            started = true;
            start = raw.frame;
            startOpp = oppHp;
            wallStart = TrainerClock::now();
            prevMe = meHp;
            prevOpp = oppHp;
            lastChange = raw.frame;
        }
        if (meHp - prevMe > cfg::REFILL_JUMP || oppHp - prevOpp > cfg::REFILL_JUMP) {
            // health jumped up: practice refilled it, so that player was KO'd
            if (meHp - prevMe > cfg::REFILL_JUMP) { meHp = 0.0f; oppHp = prevOpp; }
            else { meHp = prevMe; oppHp = 0.0f; }
            elapsed = static_cast<int>(raw.frame - start);
            break;
        }
        reward += (prevOpp - oppHp) - (prevMe - meHp);
        if (meHp != prevMe || oppHp != prevOpp) lastChange = raw.frame;
        prevMe = meHp;
        prevOpp = oppHp;
        elapsed = static_cast<int>(raw.frame - start);
        if (meHp <= 0.0f || oppHp <= 0.0f) break;
        // The 60 s cap and 15 s stall guard only apply in practice training; in versus the round
        // timer ends the round, and ending early would leave the bot idle until the next round.
        if (m_useShare && (elapsed >= cfg::TRIAL_FRAME_CAP ||
            static_cast<int>(raw.frame - lastChange) >= cfg::STALL_FRAMES)) break;

        Snapshot snap = m_builder.build(raw);
        attackFrames = raw.me.attacking ? attackFrames + 1 : 0;
        bool midMove = cfg::WAIT_FOR_MOVE && raw.me.attacking && attackFrames < cfg::MOVE_WAIT_CAP;
        if (snap.hitStarted) {
            m_player.load({});              // got hit: stop pressing the rest of the move
            inEscape = false;
        }
        if (!snap.airEscapeOnly) inEscape = false;

        bool want = raw.canAct && (
            (snap.airEscapeOnly && !inEscape) ||
            (!snap.locked && !midMove && !m_player.busy() &&
                (static_cast<int64_t>(raw.frame) >= nextDecision || snap.oppWoke)));
        if (want) {
            std::vector<bool> legal = legalMask(m_actions, snap);
            bool anyLegal = false;
            for (bool b : legal) anyLegal = anyLegal || b;
            if (anyLegal) {
                if (whiffArmed && oppHp >= whiffFrom) {    // the last attack dealt nothing
                    reward -= cfg::WHIFF_PENALTY;
                    ++whiffs;
                }
                whiffArmed = false;
                auto t0 = TrainerClock::now();
                int idx = m_brain.decide(snap, features(snap), legal, reward);
                decideS += trainerSecondsSince(t0);
                ++decisions;
                reward = 0.0f;
                const Action& act = m_actions[idx];
                m_player.load(act.tokens);
                inEscape = act.kind == ActionKind::AirEscape;
                nextDecision = static_cast<int64_t>(raw.frame) + act.minFrames();
                if (act.attack) { whiffArmed = true; whiffFrom = oppHp; }
            }
        }
        m_player.tick(raw.facingRight);
    }

    m_player.load({});
    m_pad.releaseAll();
    if (whiffArmed && oppHp >= whiffFrom) {
        reward -= cfg::WHIFF_PENALTY;
        ++whiffs;
    }
    TrialResult r;
    r.won = oppHp <= 0.0f && meHp > 0.0f;
    r.lost = meHp <= 0.0f;
    r.myHp = std::max(0.0f, meHp);
    r.dealt = std::max(0.0f, startOpp - oppHp);
    r.t = std::min(1.0f, static_cast<float>(elapsed) / cfg::TRIAL_FRAME_CAP);
    r.pendingReward = reward;
    r.whiffs = whiffs;
    r.oppHp = std::max(0.0f, oppHp);
    r.frames = elapsed;
    r.wallS = trainerSecondsSince(wallStart);
    r.decisions = decisions;
    r.decideUs = decisions ? 1e6 * decideS / decisions : 0.0;
    return r;
}

inline void Trainer::record(const TrialResult& r, bool evalMode, const std::string& status)
{
    const char* tag = r.won ? "WIN " : (r.lost ? "loss" : "time");
    char line[256];
    std::snprintf(line, sizeof line,
        "[%s %d] %s fit %.2f hp %.2f opp %.2f len %.1fs dec %.0fus whiffs %d | ",
        evalMode ? "play" : "train", m_matches, tag, r.fitness(), r.myHp, r.oppHp,
        r.frames / static_cast<double>(cfg::FPS), r.decideUs, r.whiffs);
    std::cout << line << status << std::endl;
}

inline void Trainer::save(bool final)
{
    std::string ckpt = checkpointPath(m_modelDir, m_brain, m_character);
    if (!saveBrain(m_brain, m_actions, m_character, ckpt)) std::cerr << "Could not save " << ckpt << '\n';
    if (final) {
        std::string fin = finalPath(m_modelDir, m_brain, m_character);
        if (saveBrain(m_brain, m_actions, m_character, fin)) std::cout << "Saved " << fin << std::endl;
        else std::cerr << "Could not save " << fin << '\n';
    }
}

inline std::string Trainer::run(bool training)
{
    const bool learn = training && m_brain.learns();
    m_useShare = training;   // only training resets with SHARE (practice mode); playing works in versus too
    if (m_brain.learns()) {
        // training resumes from the checkpoint first; playing uses the final model first
        std::vector<std::string> order = { finalPath(m_modelDir, m_brain, m_character),
                                           checkpointPath(m_modelDir, m_brain, m_character) };
        if (training) std::swap(order[0], order[1]);
        std::string loaded, why;
        for (const std::string& p : order) {
            if (!std::filesystem::exists(p)) continue;
            why = loadBrain(m_brain, m_actions, m_character, p);
            if (why.empty()) { loaded = p; break; }
            std::cerr << "Not loading " << p << ": " << why << '\n';
        }
        if (!loaded.empty()) std::cout << "Loaded " << loaded << std::endl;
        else if (training) std::cout << "No usable save for " << m_brain.name() << ", starting fresh" << std::endl;
        else return "no saved " + m_brain.name() + " model for " + m_character + " in " + m_modelDir +
            (why.empty() ? std::string() : " (" + why + ")");
    }
    std::cout << m_actions.size() << " actions, " << (learn ? "training " : "playing ")
        << m_brain.name() << std::endl;

    std::string error;
    try {
        while (m_running.load()) {
            std::optional<TrialResult> r = runTrial(!learn);
            if (!r) break;                                    // stopped mid-match: not scored
            ++m_matches;
            std::string status = m_brain.status();           // before endTrial moves on
            m_brain.endTrial(*r);
            record(*r, !learn, status);
            if (m_brain.genReady) {
                m_brain.genReady = false;
                std::printf("== generation %d done: best %.3f mean %.3f worst %.3f\n",
                    static_cast<int>(m_brain.genReport[0]), m_brain.genReport[1],
                    m_brain.genReport[2], m_brain.genReport[3]);
                std::fflush(stdout);
            }
            if (learn && m_matches % cfg::CHECKPOINT_EVERY == 0) save(false);
        }
    }
    catch (const std::exception& e) {
        error = e.what();
        std::cerr << "Stopped: " << error << '\n';
    }
    m_player.load({});
    m_pad.releaseAll();
    if (learn) save(true);                                    // stopping keeps both files
    return error;
}