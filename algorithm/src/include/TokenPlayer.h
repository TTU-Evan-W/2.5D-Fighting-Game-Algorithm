#pragma once
/**
 * @file      TokenPlayer.h
 * @brief     Plays an action's tokens one game frame at a time.
 *            Each token is pressed for FRAME_LENGTH_PRESS frames and released for
 *            FRAME_LENGTH_RELEASE. A hold token stays pressed until the next load().
 */
#include <cstdint>
#include <deque>
#include <functional>
#include <vector>

#include "Action.h"
#include "BotConfig.h"
#include "gamepad.h"      // InputMask::fromMoveDec

class TokenPlayer {
public:
    // `apply` receives the full button mask for this frame (e.g. GamepadHandler::setInput)
    explicit TokenPlayer(std::function<void(uint64_t)> apply) : m_apply(std::move(apply)) {}

    bool busy() const { return m_hasCur || !m_queue.empty(); }

    // Replace whatever is playing. An empty list releases everything.
    void load(const std::vector<Token>& tokens) {
        if (!tokens.empty() && allHold(tokens) && tokens == m_active) {
            return;                                   // same hold again: keep holding, do not re-press
        }
        m_active = tokens;
        m_queue.assign(tokens.begin(), tokens.end());
        m_hasCur = false;
        m_held.clear();
        if (tokens.empty()) m_apply(InputMask::NONE);
    }

    // Call once per new game frame
    void tick(bool facingRight) {
        uint64_t held = heldMask(facingRight);        // held directions flip if the sides swap
        if (!m_hasCur) {
            if (m_queue.empty()) { m_apply(held); return; }
            m_cur = m_queue.front();
            m_queue.pop_front();
            m_hasCur = true;
            m_mask = InputMask::fromMoveDec(m_cur.code, facingRight);
            m_pressing = true;
            m_left = cfg::FRAME_LENGTH_PRESS;
        }
        if (m_pressing) {
            m_apply(held | m_mask);
            if (--m_left <= 0) {
                if (m_cur.hold) { m_held.push_back(m_cur); m_hasCur = false; }
                else { m_pressing = false; m_left = cfg::FRAME_LENGTH_RELEASE; }
            }
        }
        else {
            m_apply(held);
            if (--m_left <= 0) m_hasCur = false;
        }
    }

private:
    std::function<void(uint64_t)> m_apply;
    std::deque<Token> m_queue;
    Token m_cur;
    bool m_hasCur = false;
    bool m_pressing = true;
    int m_left = 0;
    uint64_t m_mask = 0;
    std::vector<Token> m_held;     // held tokens, re-read every frame
    std::vector<Token> m_active;   // the action that was loaded last

    static bool allHold(const std::vector<Token>& t) {
        for (const Token& x : t) if (!x.hold) return false;
        return true;
    }
    uint64_t heldMask(bool facingRight) const {
        uint64_t m = 0;
        for (const Token& t : m_held) m |= InputMask::fromMoveDec(t.code, facingRight);
        return m;
    }
};