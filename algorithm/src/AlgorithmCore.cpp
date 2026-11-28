#include "include/AlgorithmCore.h"
#include "include/move_type.h"
/**
 * @file      AlgorithmCore.cpp
 * @author    Evan White
 * @date      11-22-2026
 * @brief     Source file that serves as a wrapper between what algorithm you choose to run and how it handles gamepad inputs.
 */

AlgorithmCore::AlgorithmCore(GamepadHandler& gamepad, int pID, const std::string& pName, chosen_alg chosenAlgorithm, bool botIsP1, const std::unordered_map<uint64_t, Move>& botMoves, const std::unordered_map<uint64_t, Move>& oppMoves, bool isTraining)
    : m_mem(pID, pName)
    , m_state(m_mem)
    , m_botMoves(std::move(botMoves))
    , m_oppMoves(std::move(m_oppMoves))
{
    m_algorithm = chosenAlgorithm;
    m_gamepad = &gamepad;
    m_botIsP1 = botIsP1;
}

void AlgorithmCore::run()
{
    if (m_running.exchange(true)) {
        return; // Already running
    }

    m_workerThread = THREAD(&AlgorithmCore::processLoop, this);

    // If needed later, set thread priority, since we are running on a 16.667 ms time budget
    // SetThreadPriority(m_workerThread.native_handle(), THREAD_PRIORITY_ABOVE_NORMAL);
}

void AlgorithmCore::stop() noexcept
{
    if (!m_running.exchange(false)) {
        return; // Already stopped
    }

    if (m_workerThread.joinable()) {
        m_workerThread.join();
    }
}



bool AlgorithmCore::isReady() const noexcept
{
    return (m_mem.isProcessOpen && m_mem.isBaseAddressValid);
}

void AlgorithmCore::processLoop()
{
    // Any setup/local variables
    bool releasedButtons = false;
    int phase = 0; // At which point we are within a button press

    // Inputs/Outputs
    float magDistX;
    
    // BruteForce
    uint64_t mask;

    // Process loop for data
    while (m_running.load(std::memory_order_relaxed)) {
        // Scan memory for data
        m_mem.readPlayerDataInjustice(map_data);
        m_state.update(map_data);
        
        magDistX = map_data.p1.x - map_data.p2.x;
        m_facingRight = magDistX < 0;
        magDistX = abs(magDistX);

        // Check if we are in a game
        if (map_data.gameInfo.inActiveFight())
        {
            // Check if we are at shield break or frozen by supermove cinematic
            if (map_data.gameInfo.isShieldBreakActive() || map_data.gameInfo.isSupermoveFrozen())
            {
                // Check if we have already released all buttons
                if (!releasedButtons)
                {
                    releasedButtons = true;
                    m_gamepad->releaseAll();
                }
            }
            // Else check if we are in active combat (including supermove startup, cinematic, etc)
            else if (map_data.gameInfo.canFightersAct())
            {
                // Check if we can do an action
                if (m_state.self().isBlocking() || m_state.self().isHitstun() || m_state.self().isGroundedKD())
                {
                    // If we can't, we have to wait...
                    continue;
                }
                // Reset local variable
                releasedButtons = false;

                // Check if we have processed this frame...
                if (prevFrame != map_data.gameInfo.simFrame)
                {
                    prevFrame = map_data.gameInfo.simFrame;

                    switch (m_algorithm) {
                        case alg_BruteForce:

                            break;
                        case alg_Genetic:

                            break;
                        case alg_QLearning:

                            break;
                        default:
                            break;
                    }
                }
            }
            // Else if we are not in supermove lockup then release all buttons just in case
            else if (!map_data.gameInfo.isSupermoveFrozen())
            {
                // Check if we have already released all buttons
                if (!releasedButtons)
                {
                    releasedButtons = true;
                    m_gamepad->releaseAll();
                }
            }
        }
    }
}

void AlgorithmCore::playInput()
{
    if (!m_playing) {
        if (m_queue.empty()) { m_gamepad->releaseAll(); return; }   // nothing chosen: idle frame
        m_current = m_queue.front();
        m_queue.pop_front();
        m_playing = true;
        m_phase = 0;
    }
    const bool pressed = m_current.hold || m_phase < FRAME_LENGTH_PRESS;
    // facing is resolved here and nowhere else: fromMoveDec flips forward/back for us
    const uint64_t mask = pressed ? InputMask::fromMoveDec(m_current.code, m_facingRight) : InputMask::NONE;
    m_gamepad->setInput(mask);
    if (++m_phase >= FRAME_LENGTH_PRESS + FRAME_LENGTH_RELEASE) m_playing = false;
}
