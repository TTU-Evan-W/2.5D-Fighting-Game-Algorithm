#pragma once
/**
 * @file      BotConfig.h
 * @brief     Every tunable for the bot in one place. 
 */
#include <cstdint>

namespace cfg {
    // ---- character (names the save files: genetic_batman.json) ----
    constexpr const char* CHARACTER = "batman";

    // ---- input timing (game frames) ----
    constexpr int  FRAME_LENGTH_PRESS = 2;
    constexpr int  FRAME_LENGTH_RELEASE = 2;
    constexpr bool WAIT_FOR_MOVE = true;   // no new decision while the bot's own attacking flag is set
    constexpr int  MOVE_WAIT_CAP = 90;     // ...unless the flag has been set this many frames in a row
    constexpr int  HOLD_MIN_FRAMES = 8;    // a hold or idle action is kept at least this long

    // ---- geometry ----
    constexpr float MAX_SEP = 850.0f;
    constexpr float H_MAX = 380.0f;
    constexpr float SHORT_REACH = 170.0f;
    constexpr float REACH_HYST = 20.0f;
    constexpr float FAR_START = 300.0f;
    constexpr bool  GATE_FAR_ATTACKS = true;     // no attacks at FAR_START or beyond
    constexpr bool  GATE_DOWNED_ATTACKS = true;  // no attacks while the opponent is knocked down

    // ---- match rules ----
    constexpr int    FPS = 60;
    constexpr int    TRIAL_FRAME_CAP = 60 * FPS;
    constexpr int    STALL_FRAMES = 15 * FPS;
    constexpr double REFILL_TIMEOUT_S = 12.0;
    constexpr double POST_KO_WAIT_S = 0.5;
    constexpr double SHARE_HOLD_S = 0.15;
    constexpr float  REFILL_JUMP = 0.3f;     // health rising this much in one frame = refill after a KO
    constexpr double LOST_GAME_S = 10.0;     // stop if the game cannot be read for this long
    constexpr int    CHECKPOINT_EVERY = 10;  // matches between autosaves while training

    // ---- MoveDEC codes (low 16 bits = direction, high 16 bits = button) ----
    constexpr uint32_t CODE_FORWARD = 1;
    constexpr uint32_t CODE_BACK = 2;
    constexpr uint32_t CODE_DOWN = 4;
    constexpr uint32_t CODE_UP = 40;         // 0x28
    constexpr uint32_t CODE_RT = 0x210000;   // meter burn
    constexpr uint32_t CODE_THROW = 0x220000;

    // ---- roll escape timing: dash forward, then meter burn ----
    enum class RollStyle { Together, Split, SplitGap };
    constexpr RollStyle ROLL_STYLE = RollStyle::Split;

    // ---- genetic ----
    constexpr int   GA_POP = 16;
    constexpr int   GA_TRIALS = 3;          // matches per individual, fitness is averaged
    constexpr int   GA_ELITE = 2;
    constexpr int   GA_TOURN = 3;
    constexpr float GA_MUT_RATE = 0.08f;
    constexpr float GA_MUT_SIGMA = 0.3f;

    // ---- q-learning ----
    constexpr float Q_ALPHA = 0.1f;
    constexpr float Q_GAMMA = 0.9f;
    constexpr float Q_EPS_START = 0.6f;
    constexpr float Q_EPS_END = 0.05f;
    constexpr float Q_EPS_DECAY = 0.99f;    // per match
    constexpr float WHIFF_PENALTY = 0.01f;  // an attack that ended with no damage dealt
}