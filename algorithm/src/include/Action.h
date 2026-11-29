#pragma once
/**
 * @file      Action.h
 * @brief     The action list (fixed actions + every usable attack from the JSON) and which actions
 *            are legal right now. A model saved by this code can be loaded if made in python.
 */
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "BotConfig.h"
#include "gamepad.h"      // InputMask::fromMoveDec
#include "Snapshot.h"
#include "manage_map.h"

enum class ActionKind : uint8_t {
    Normal,
    AirEscape,    // legal ONLY when airborne and in hitstun
    Parry,        // legal when the opponent is in a move that can be parried
    ThrowEscape   // legal ONLY when the opponent's move is a throw
};

struct Token {
    uint32_t code = 0;     // MoveDEC for InputMask::fromMoveDec; 0 = a blank token (nothing pressed)
    bool hold = false;     // held until the next action is loaded (walk, block)
    bool operator==(const Token& o) const { return code == o.code && hold == o.hold; }
};

struct Action {
    std::string name;
    std::vector<Token> tokens;
    ActionKind kind = ActionKind::Normal;
    float meterCost = 0.0f;   // 0.25 per bar
    bool attack = false;      // from the JSON attack list, so the range and knockdown gates apply
    bool hasMove = false;     // attacks: `move` holds the JSON data (damage, range, startup)
    Move move;

    // Frames to wait before deciding again (holds and idle have no queue to wait on)
    int minFrames() const {
        if (tokens.empty()) return cfg::HOLD_MIN_FRAMES;
        for (const Token& t : tokens) if (t.hold) return cfg::HOLD_MIN_FRAMES;
        return 0;
    }
};

inline std::vector<Token> rollTokens(cfg::RollStyle style = cfg::ROLL_STYLE)
{
    using namespace cfg;
    switch (style) {
    case RollStyle::Together: return { { CODE_FORWARD },{ CODE_FORWARD | CODE_RT } };
    case RollStyle::SplitGap: return { { CODE_FORWARD },{ CODE_FORWARD },{ 0 },{ CODE_RT } };
    case RollStyle::Split:
    default:                  return { { CODE_FORWARD },{ CODE_FORWARD },{ CODE_RT } };
    }
}

inline std::vector<std::string> actionNames(const std::vector<Action>& actions)
{
    std::vector<std::string> names;
    for (const Action& a : actions) names.push_back(a.name);
    return names;
}

inline int actionIndex(const std::vector<Action>& actions, const std::string& name)
{
    for (size_t i = 0; i < actions.size(); ++i) if (actions[i].name == name) return static_cast<int>(i);
    return -1;
}

// Fixed actions first, then every attack that passes the rule-based filter:
// basic_attacks and combo_attacks only, real mappings only, every input decodes, not the parry.
// `botMoves` = the bot's loadCharacterMoves(...) map. Attacks come out in JSON file order.
inline std::vector<Action> buildActions(const MoveMap& botMoves)
{
    std::vector<const Move*> moves;
    for (const auto& kv : botMoves) moves.push_back(&kv.second);
    std::sort(moves.begin(), moves.end(), [](const Move* x, const Move* y) { return x->order < y->order; });

    using namespace cfg;
    auto tok = [](uint32_t code, bool hold = false) { return Token{ code, hold }; };
    auto make = [](std::string name, std::vector<Token> tokens,
        ActionKind kind = ActionKind::Normal, float cost = 0.0f) {
            Action a;
            a.name = std::move(name);
            a.tokens = std::move(tokens);
            a.kind = kind;
            a.meterCost = cost;
            return a;
        };

    std::vector<Action> out = {
        make("idle",{}),
        make("holdBack",{ tok(CODE_BACK, true) }),
        make("holdBackDown",{ tok(CODE_BACK, true), tok(CODE_DOWN, true) }),   // no single code for back+down
        make("walkForward",{ tok(CODE_FORWARD, true) }),
        make("dashForward",{ tok(CODE_FORWARD), tok(CODE_FORWARD) }),
        make("dashBack",{ tok(CODE_BACK), tok(CODE_BACK) }),
        make("rollEscape", rollTokens(), ActionKind::Normal, 0.25f),
        make("airEscapeUp",{ tok(CODE_UP | CODE_RT) }, ActionKind::AirEscape, 0.5f),
        make("airEscapeAway",{ tok(CODE_BACK | CODE_RT) }, ActionKind::AirEscape, 0.5f),
        make("throwEscape",{ tok(CODE_THROW) }, ActionKind::ThrowEscape, 0.0f),
    };

    auto hasTokens = [](const Move& m) {
        if (m.commands.empty()) return false;
        for (uint32_t c : m.commands) if (c == 0) return false;
        return true;
        };

    // The parry: the first move with inputs that is marked parry (Batman: Cape Counter)
    const Move* parry = nullptr;
    for (const Move* m : moves) {
        if (m->category.find('/') == std::string::npos && hasTokens(*m) && m->isParry) { parry = m; break; }
    }
    if (parry) {
        std::vector<Token> t;
        for (uint32_t c : parry->commands) t.push_back(tok(c));
        out.push_back(make("parry", t, ActionKind::Parry));
    }

    for (const Move* mp : moves) {
        const Move& m = *mp;
        if (m.category != "basic_attacks" && m.category != "combo_attacks") continue;
        if (!hasTokens(m) || mp == parry) continue;
        bool decodable = true;
        for (uint32_t c : m.commands) if (InputMask::fromMoveDec(c, true) == InputMask::NONE) decodable = false;
        if (!decodable) continue;

        Action a;
        a.name = m.name;
        for (uint32_t c : m.commands) a.tokens.push_back(tok(c));
        a.attack = true;
        a.hasMove = true;
        a.move = m;
        out.push_back(std::move(a));
    }
    return out;
}

// One bool per action for this snapshot
inline std::vector<bool> legalMask(const std::vector<Action>& actions, const Snapshot& s)
{
    std::vector<bool> out;
    out.reserve(actions.size());
    for (const Action& a : actions) {
        bool ok;
        if (s.airEscapeOnly)                                   ok = a.kind == ActionKind::AirEscape;
        else if (a.kind == ActionKind::AirEscape)              ok = false;
        else if (a.kind == ActionKind::Parry)                  ok = s.oppCat != PARRY && s.oppCat != THROW && s.oppCat != NA;
        else if (a.kind == ActionKind::ThrowEscape)            ok = s.oppCat == THROW;
        else if (a.attack && cfg::GATE_FAR_ATTACKS && s.farAway)   ok = false;
        else if (a.attack && cfg::GATE_DOWNED_ATTACKS && s.oppDown) ok = false;
        else                                                   ok = true;
        out.push_back(ok && s.myMeter >= a.meterCost);
    }
    return out;
}