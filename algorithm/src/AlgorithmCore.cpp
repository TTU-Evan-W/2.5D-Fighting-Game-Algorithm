#include "include/AlgorithmCore.h"
#include "include/CPU_Brute_AGL.h"
#include "include/Genetic.h"
#include "include/QLearning.h"
/**
 * @file      AlgorithmCore.cpp
 * @author    Evan White
 * @date      11-22-2026
 * @brief     Source file that serves as a wrapper between what algorithm you choose to run and how it handles gamepad inputs.
 *            The match loop for all three algorithms is Trainer (Trainer.h): practice mode against
 *            the CPU, every match reset with SHARE, training or not.
 */

#include <algorithm>
#include <iostream>

#ifndef MODEL_DIR
#define MODEL_DIR "models"
#endif

#ifdef _WIN32
 // 1 ms sleeps instead of about 15 ms while the bot runs. Loaded at run time so nothing new has to be linked.
static void setTimerResolution(bool fine)
{
    using Fn = unsigned(__stdcall*)(unsigned);
    static HMODULE winmm = LoadLibraryA("winmm.dll");
    if (!winmm) return;
    auto fn = reinterpret_cast<Fn>(reinterpret_cast<void*>(GetProcAddress(winmm, fine ? "timeBeginPeriod" : "timeEndPeriod")));
    if (fn) fn(1);
}
#else
static void setTimerResolution(bool) {}
#endif

// ==========================================
// MemReader
// ==========================================

Fighter MemReader::fighter(int idx, const IJ2_PlayerEntity& ent, const IJ2_PlayerInfoData& info,
    const std::string& specialMoveName)
{
    Fighter f;
    f.x = ent.x;
    f.y = ent.y;
    m_hpMax[idx] = (std::max)(m_hpMax[idx], ent.health);   // (std::max): Windows.h defines a max macro
    f.health = std::clamp(ent.health / m_hpMax[idx], 0.0f, 1.0f);
    f.meter = info.meter;
    f.airborne = ent.isAirborne();
    f.attacking = ent.isAttacking();
    f.hitstun = ent.isHitstun();
    f.blocking = ent.isBlocking();
    f.knockedDown = ent.isGroundedKD();
    f.moveIds[0] = info.moveId_1;
    f.moveIds[1] = info.moveId_2;
    f.moveIds[2] = info.moveId_3;
    f.moveIds[3] = info.moveId_4;
    f.moveIds[4] = info.moveId_5;
    f.moveIds[5] = info.moveId_6;
    f.currentMove = info.currentMove;
    if (f.attacking) f.script = specialMoveName;   // read by readPlayerDataInjustice; only used mid-attack, like the Python
    return f;
}

bool MemReader::read(RawState& out)
{
    if (!m_mem.readPlayerDataInjustice(m_map)) return false;
    if (m_map.p1Info.objPtr == 0 || m_map.p2Info.objPtr == 0) return false;

    Fighter f1 = fighter(0, m_map.p1, m_map.p1Info, m_map.p1SpecialMoveName);
    Fighter f2 = fighter(1, m_map.p2, m_map.p2Info, m_map.p2SpecialMoveName);
    bool p1OnLeft = f1.x < f2.x;
    out.frame = m_map.gameInfo.simFrame;
    out.me = m_botIsP1 ? f1 : f2;
    out.opp = m_botIsP1 ? f2 : f1;
    out.facingRight = (m_botIsP1 == p1OnLeft);
    out.canAct = m_map.gameInfo.canFightersAct();
    return true;
}

// ==========================================
// AlgorithmCore
// ==========================================

AlgorithmCore::AlgorithmCore(GamepadHandler& gamepad, int pID, const std::string& pName, chosen_alg chosenAlgorithm, bool botIsP1, const std::unordered_map<uint64_t, Move>& botMoves, const std::unordered_map<uint64_t, Move>& oppMoves, bool isTraining)
    : map_data{}
    , m_mem(pID, pName)
    , m_state(m_mem)
    , m_gamepad(&gamepad)
    , m_botMoves(botMoves)
    , m_oppMoves(oppMoves)
    , m_algorithm(chosenAlgorithm)
    , m_botIsP1(botIsP1)
    , m_isTraining(isTraining)
    , m_actions(buildActions(botMoves))
    , m_reader(m_mem, map_data, botIsP1)
    , m_pad(gamepad)
{
    switch (m_algorithm) {
    case alg_Genetic:   m_brain = std::make_unique<Genetic>(static_cast<int>(m_actions.size())); break;
    case alg_QLearning: m_brain = std::make_unique<QLearning>(static_cast<int>(m_actions.size())); break;
    case alg_BruteForce:
    default:            m_brain = std::make_unique<CPUAlgorithm>(m_actions); break;
    }
}

AlgorithmCore::~AlgorithmCore()
{
    stop();
}

void AlgorithmCore::run()
{
    if (m_running.exchange(true)) {
        return; // Already running
    }
    if (m_workerThread.joinable()) {
        m_workerThread.join();   // a previous run that ended on its own
    }

    m_workerThread = std::thread(&AlgorithmCore::processLoop, this);

    // If needed later, set thread priority, since we are running on a 16.667 ms time budget
    // SetThreadPriority(m_workerThread.native_handle(), THREAD_PRIORITY_ABOVE_NORMAL);
}

void AlgorithmCore::stop() noexcept
{
    m_running.store(false);

    if (m_workerThread.joinable()) {
        m_workerThread.join();   // the trainer saves before the thread ends
    }
    m_gamepad->releaseAll();
}

bool AlgorithmCore::isReady() const noexcept
{
    return (m_mem.isProcessOpen && m_mem.isBaseAddressValid);
}

void AlgorithmCore::processLoop()
{
    if (!isReady()) {
        std::cerr << "AlgorithmCore: could not open the game process\n";
        m_running.store(false);
        return;
    }
    setTimerResolution(true);

    // Loads the save (genetic / Q-learning), then plays matches until stop() is called
    Trainer trainer(m_reader, m_pad, *m_brain, m_actions, m_oppMoves, cfg::CHARACTER, MODEL_DIR, m_running);
    std::string error = trainer.run(m_isTraining);
    if (!error.empty()) std::cerr << "AlgorithmCore stopped: " << error << '\n';

    setTimerResolution(false);
    m_gamepad->releaseAll();
    m_running.store(false);
}