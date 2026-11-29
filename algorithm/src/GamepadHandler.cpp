/**
 * @file      GamepadHandler.cpp
 * @author    Evan White
 * @date      11-22-2026
 * @brief     Source file that serves as a wrapper between gamepad input and the algorithm wrapper bridge.
 */
#include "include/GamepadHandler.h"

// void GamepadHandler::start() {
//     if (m_running.exchange(true)) {
//         return; // Already running
//     }

//     m_workerThread = THREAD(&GamepadHandler::workerLoop, this);
// }

// void GamepadHandler::stop() {
//     if (!m_running.exchange(false)) {
//         return; // Already stopped
//     }

//     if (m_workerThread.joinable()) {
//         m_workerThread.join();
//     }
// }

void GamepadHandler::start() {
    if (m_running.exchange(true)) {
        return; // Already running
    }

    m_workerThread = std::thread(&GamepadHandler::workerLoop, this);
}

void GamepadHandler::stop() {
    m_running.store(false, std::memory_order_relaxed);

    if (m_workerThread.joinable()) {
        m_workerThread.join();
    }
}

void GamepadHandler::workerLoop() {
    // Constructed AND destroyed on this thread — keeps all Python/pybind11 calls single-threaded
    //Gamepad gamepad;
    Gamepad gamepad(PYTHON_SCRIPT_DIR);

    uint64_t lastApplied = UINT64_MAX;

    while (m_running.load(std::memory_order_relaxed)) {
        uint64_t target = m_currentButtons.load(std::memory_order_relaxed);

        if (target != lastApplied) {
            gamepad.applyMask(target);
            lastApplied = target;
        }

        SLEEP_FOR(SLEEP_MS(1));
    }

    // Release all buttons before Gamepad destructs
    gamepad.applyMask(InputMask::NONE);
}