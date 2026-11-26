#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <deque>
#include "Snapshot.h"

enum class ActionKind : uint8_t {
    Normal,       // defensive moves, JSON attacks, roll escape: legal whenever the bot can act
    AirEscape,    // up/away escape: legal ONLY when airborne and in hitstun
    Parry,        // legal when the opponent is attacking and the character has a parry
    ThrowEscape   // legal ONLY when the opponent's move is a throw; the input is the throw button (LB), same for every character
};

struct Token {
    uint32_t code = 0;     // move decimal for InputMask::fromMoveDec (button in the top 16 bits, direction in the low 16)
    bool hold = false;     // true: held for the whole press+release cycle (walk, block)
};

struct Action {
    std::string name;
    std::vector<Token> tokens;      // each token plays as one press/release cycle
    ActionKind kind = ActionKind::Normal;
    float meterCost = 0.0f;         // 0.25 per bar: roll escape 0.25, air escapes 0.5
};

// One check in one place. The algorithms call this and never pick an illegal action.
inline bool isLegal(const Action& a, const Snapshot& s, bool airEscapeOnly)
{
    if (airEscapeOnly) return a.kind == ActionKind::AirEscape && s.myMeter >= a.meterCost;
    if (a.kind == ActionKind::AirEscape) return false;
    if (a.kind == ActionKind::ThrowEscape) return s.oppMove == MoveCat::Throw;   // blocking and crouching do not stop a throw; this does
    if (a.kind == ActionKind::Parry) {
        // never parry a parry, a throw, or when the opponent is not in a move
        return s.oppMove != MoveCat::Parry && s.oppMove != MoveCat::Throw && s.oppMove != MoveCat::NA;
    }
    return s.myMeter >= a.meterCost;
}

inline void emitAction(const Action& a, std::deque<Token>& out) {
    for (const Token& t : a.tokens) out.push_back(t);
}