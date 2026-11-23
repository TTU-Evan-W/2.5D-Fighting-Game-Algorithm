#include "AlgorithmCore.h"
/**
 * @file      AlgorithmCore.cpp
 * @author    Evan White
 * @date      11-22-2026
 * @brief     Source file that serves as a wrapper between what algorithm you choose to run and what 
 */

AlgorithmCore::AlgorithmCore(GamepadHandler& gamepad, int pID, const std::string& pName, chosen_alg chosenAlgorithm)
    : m_mem(pID, pName)
    , m_state(m_mem)
    , m_gamepad()
{
    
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
    

    // Process loop for data
    while (m_running.load(std::memory_order_relaxed)) {
        // Scan memory for data
        m_mem.readPlayerDataInjustice(map_data);
    
        // Check if we are in a game
        if (map_data.gameInfo.inActiveFight())
        {
            // Check if we are at shield break
            if (map_data.gameInfo.isShieldBreakActive())
            {
                // Check if we have already released all buttons
                if (!releasedButtons)
                {
                    releasedButtons = true;
                    m_gamepad.releaseAll();
                }
            } 
            // Else check if we are in active combat (including supermove startup, cinematic, etc)
            else if (map_data.gameInfo.canFightersAct())
            {
                // Reset local variable
                releasedButtons = false;

                // Check if we have processed this frame...
                if (prevFrame != map_data.gameInfo.simFrame)
                {
                    prevFrame = map_data.gameInfo.simFrame;

                    switch (m_algorithm) {
                    BruteForce:

                        break;
                    Genetic:

                        break;
                    QLearning:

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
                    m_gamepad.releaseAll();
                }
            }
        }
    }
}


