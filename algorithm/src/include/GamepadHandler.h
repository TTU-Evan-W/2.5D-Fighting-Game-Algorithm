#pragma once
/**
 * @file      GamepadHandler.h
 * @author    Evan White
 * @date      11-22-2026
 * @brief     Header file for 'GamepadHandler.cpp' -> see 'GamepadHandler.cpp' for more information.
 */
#include "Gamepad.h"
#include "ThreadManager.h"
#include <atomic>
#include <cstdint>
#include <thread>

#define CROUCH (uint64_t)InputMask::m_DPAD_DOWN
#define MOVE_LEFT (uint64_t)InputMask::m_DPAD_LEFT
#define MOVE_RIGHT (uint64_t)InputMask::m_DPAD_RIGHT


class GamepadHandler {
public:
    GamepadHandler() = default;
    ~GamepadHandler() { stop(); }

    // Non-copyable (owns a thread)
    GamepadHandler(const GamepadHandler&) = delete;
    GamepadHandler& operator=(const GamepadHandler&) = delete;

    void start();
    void stop();

    // Thread-safe interface for AlgorithmCore, TCPManager, and GUI
    void setInput(uint64_t mask) noexcept {
        m_currentButtons.store(mask, std::memory_order_relaxed);
    }

    uint64_t getInput() const noexcept {
        return m_currentButtons.load(std::memory_order_relaxed);
    }

    bool isPressed(uint64_t mask) const noexcept {
        return (getInput() & mask) == mask;
    }

    void releaseAll() noexcept {
        m_currentButtons.store(InputMask::NONE, std::memory_order_relaxed);
    }

    bool isRunning() const noexcept {
        return m_running.load(std::memory_order_relaxed);
    }

private:
    std::atomic<uint64_t> m_currentButtons{ InputMask::NONE };
    std::atomic<bool>     m_running{ false };
    std::thread           m_workerThread;

    void workerLoop();
};