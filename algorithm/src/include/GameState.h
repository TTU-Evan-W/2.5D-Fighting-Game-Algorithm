#pragma once
/**
 * @file      GameState.h
 * @author    Evan White
 * @date      11-21-2026
 * @brief     Algorithm-facing wrapper between MemUtil and IJ2_MapPlayers. Specifically, it contains the implementation for opening processing player data and doing memory handshakes via "MemUtils.h". No source file.
 */

#include "MemUtils.h"
#include <cmath>
#include <cstdint>

class GameState {
public:
    // Public so algorithms can directly access raw structs for niche logic/inputs
    IJ2_MapPlayers map{};

    // MemUtil needs to be declared inside algorithm
    explicit GameState(MemUtil& memUtil)
        : m_mem(memUtil) {}

    // Pulls fresh memory into `map` via MemUtil::readPlayerDataInjustice
    bool update() {
        m_isValid = m_mem.readPlayerDataInjustice(map);
        return m_isValid;
    }

    void update(IJ2_MapPlayers _map) {
        map = _map;
    }

    // --- Connection & Match State ---
    bool isValid() const noexcept {
        return m_isValid && m_mem.isProcessOpen && m_mem.isBaseAddressValid;
    }

    bool canPlayersFight() const noexcept {
        return isValid() && map.gameInfo.canFightersAct();
    }

    uint32_t simFrame() const noexcept {
        return map.gameInfo.simFrame;
    }

    // --- Side-Agnostic Accessors (defaults to Bot = P1) ---
    const IJ2_PlayerEntity& self(bool botIsP1 = true) const noexcept {
        return botIsP1 ? map.p1 : map.p2;
    }

    const IJ2_PlayerEntity& opponent(bool botIsP1 = true) const noexcept {
        return botIsP1 ? map.p2 : map.p1;
    }

    const IJ2_PlayerInfoData& selfInfo(bool botIsP1 = true) const noexcept {
        return botIsP1 ? map.p1Info : map.p2Info;
    }

    const IJ2_PlayerInfoData& opponentInfo(bool botIsP1 = true) const noexcept {
        return botIsP1 ? map.p2Info : map.p1Info;
    }

    // --- Spatial & Range Helpers ---
    float distanceX() const noexcept {
        if (F_NAN(map.p1.x) || F_NAN(map.p2.x)) return 0.0f;
        return std::fabs(map.p1.x - map.p2.x);
    }

    float distanceY() const noexcept {
        if (F_NAN(map.p1.y) || F_NAN(map.p2.y)) return 0.0f;
        return std::fabs(map.p1.y - map.p2.y);
    }

    bool isP1OnLeft() const noexcept {
        return map.p1.x < map.p2.x;
    }

    // Matches your JSON convention where -1 = infinite range
    bool isInRange(float maxRange) const noexcept {
        if (maxRange < 0.0f) return true;
        return distanceX() <= maxRange;
    }

    // --- Move Lookup ---
    int32_t getActiveMoveId(const IJ2_PlayerInfoData& info) const noexcept {
        switch (info.currentMove) {
        case 1:  return info.moveId_1;
        case 2:  return info.moveId_2;
        case 3:  return info.moveId_3;
        case 4:  return info.moveId_4;
        case 5:  return info.moveId_5;
        case 6:  return info.moveId_6;
        default: return 0;
        }
    }

private:
    MemUtil& m_mem;
    bool     m_isValid = false;
};