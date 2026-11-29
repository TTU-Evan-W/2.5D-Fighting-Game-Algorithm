#pragma once
/**
 * @file      Snapshot.h
 * @brief     One frame of game state (RawState), the snapshot the algorithms decide from, the
 *            20-number feature vector, and a finished match (TrialResult).
 */
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>

#include "BotConfig.h"
#include "manage_map.h"
#include "move_type.h"

constexpr int N_CATS = 7;        // LOW, MID, HIGH, OVERHEAD, THROW, NA, PARRY
constexpr int N_FEATURES = 20;
using Features = std::array<float, N_FEATURES>;

// One fighter as read from memory
struct Fighter {
    float x = 0.0f, y = 0.0f;
    float health = 1.0f;         // 0..1
    float meter = 0.0f;          // 0..1, 0.25 per bar
    bool airborne = false;
    bool hitstun = false;
    bool blocking = false;
    bool knockedDown = false;
    bool attacking = false;
    int32_t moveIds[6] = { 0, 0, 0, 0, 0, 0 };
    int currentMove = 0;         // the selector: how many move-id slots are in use (1-6)
    std::string script;          // special-move script name while attacking, else ""

    int slotsFilled() const {
        int n = 0, used = std::clamp(currentMove, 0, 6);
        for (int i = 0; i < used; ++i) if (moveIds[i] != 0) ++n;
        return n;
    }
};

struct RawState {
    uint32_t frame = 0;          // sim frame counter
    Fighter me, opp;
    bool facingRight = true;     // which way the bot faces
    bool canAct = true;          // false in intros, supermove freezes, KO, pause
};

struct Snapshot {
    float dist = 0.0f;           // |dx| / MAX_SEP, 0..1
    float dy = 0.0f;             // (opp.y - me.y) / H_MAX, -1..1
    bool shortReach = false;     // inside short reach (with hysteresis)
    bool farAway = false;        // at FAR_START or beyond (not "far": Windows.h defines far as a macro)
    MoveType oppCat = NA;
    int oppSlotsFilled = 0;
    bool oppCatChanged = false;
    float myHp = 1.0f, oppHp = 1.0f;
    float myMeter = 0.0f, oppMeter = 0.0f;
    bool meAir = false, oppAir = false;
    bool oppDown = false;        // opponent knocked down on the ground, cannot be hit
    bool oppWoke = false;        // opponent got up on this frame
    bool airEscapeOnly = false;  // airborne and in hitstun
    bool locked = false;         // grounded hitstun, blocking or knockdown
    bool hitStarted = false;     // hitstun began on this frame
    bool facingRight = true;
    float dx = 0.0f;             // horizontal distance in game units (brute force range check)
    bool oppBlocking = false;
};

class SnapshotBuilder {
public:
    explicit SnapshotBuilder(const MoveMap& oppMoves) : m_oppMoves(oppMoves) {}

    void reset() {
        m_short = false;
        m_prevCat = NA;
        m_prevHitstun = false;
        m_prevOppDown = false;
    }

    Snapshot build(const RawState& raw) {
        const Fighter& me = raw.me;
        const Fighter& opp = raw.opp;
        Snapshot s;
        float dx = std::fabs(opp.x - me.x);

        // short reach with hysteresis, so it does not flicker at the edge
        float limit = cfg::SHORT_REACH + (m_short ? cfg::REACH_HYST : -cfg::REACH_HYST);
        m_short = dx <= limit;

        MoveType cat = categoryFromMemory(m_oppMoves, opp.moveIds, opp.currentMove, opp.script);
        s.oppCatChanged = cat != m_prevCat;
        m_prevCat = cat;

        bool airOnly = me.airborne && me.hitstun;
        s.hitStarted = me.hitstun && !m_prevHitstun;
        m_prevHitstun = me.hitstun;
        s.oppWoke = m_prevOppDown && !opp.knockedDown;
        m_prevOppDown = opp.knockedDown;

        s.dist = (std::min)(1.0f, dx / cfg::MAX_SEP);
        s.dy = std::clamp((opp.y - me.y) / cfg::H_MAX, -1.0f, 1.0f);
        s.shortReach = m_short;
        s.farAway = dx >= cfg::FAR_START;
        s.oppCat = cat;
        s.oppSlotsFilled = opp.slotsFilled();
        s.myHp = me.health;
        s.oppHp = opp.health;
        s.myMeter = me.meter;
        s.oppMeter = opp.meter;
        s.meAir = me.airborne;
        s.oppAir = opp.airborne;
        s.oppDown = opp.knockedDown;
        s.airEscapeOnly = airOnly;
        s.locked = !airOnly && (me.hitstun || me.blocking || me.knockedDown);
        s.facingRight = raw.facingRight;
        s.dx = dx;
        s.oppBlocking = opp.blocking;
        return s;
    }

private:
    const MoveMap& m_oppMoves;
    bool m_short = false;
    MoveType m_prevCat = NA;
    bool m_prevHitstun = false;
    bool m_prevOppDown = false;
};

// 20 numbers: bias, 4 geometry, 2 health, 2 meter, 2 air, 2 look-ahead, 7 category one-hot
inline Features features(const Snapshot& s)
{
    Features f{};
    int i = 0;
    f[i++] = 1.0f;
    f[i++] = s.dist;
    f[i++] = s.dy;
    f[i++] = s.shortReach ? 1.0f : 0.0f;
    f[i++] = s.farAway ? 1.0f : 0.0f;
    f[i++] = s.myHp;
    f[i++] = s.oppHp;
    f[i++] = s.myMeter;
    f[i++] = s.oppMeter;
    f[i++] = s.meAir ? 1.0f : 0.0f;
    f[i++] = s.oppAir ? 1.0f : 0.0f;
    f[i++] = s.oppSlotsFilled / 6.0f;
    f[i++] = s.oppCatChanged ? 1.0f : 0.0f;
    for (int c = 0; c < N_CATS; ++c) f[i++] = (static_cast<int>(s.oppCat) == c) ? 1.0f : 0.0f;
    return f;
}

// A finished match
struct TrialResult {
    bool won = false, lost = false;
    float myHp = 0.0f;           // health left at the end
    float dealt = 0.0f;          // opponent health removed
    float t = 0.0f;              // time used, 0..1 of the match cap
    float pendingReward = 0.0f;  // damage swing since the last decision
    int whiffs = 0;              // attacks that ended with no damage dealt
    float oppHp = 1.0f;
    int frames = 0;
    double wallS = 0.0;
    int decisions = 0;
    double decideUs = 0.0;       // mean time per decision, microseconds

    // Any win beats any non-win
    float fitness() const {
        if (won) return 1.0f + 0.5f * myHp + 0.5f * (1.0f - t);
        return 0.8f * dealt + 0.2f * t;
    }
    float finalReward() const {
        float end = won ? 1.0f : (lost ? -1.0f : 0.0f);
        return pendingReward + end;
    }
};