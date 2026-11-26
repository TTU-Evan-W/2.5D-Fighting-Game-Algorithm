#pragma once
#include <cstdint>
#include <algorithm>

constexpr float MAX_SEP = 850.0f;  // max distance between characters (jitters about +/-35)
constexpr float H_MAX = 380.0f;  // max jump height difference
constexpr float SHORT_REACH = 170.0f;  // from the JSON melee ranges
constexpr float FAR_START = 300.0f;  // placeholder: start of the 'far' bucket

// Matches the MoveType enum already in AlgorithmCore.h. Keep ONE definition of this in a shared
// header, because manage_map.h defines its own MoveType too and the two will clash.
enum class MoveCat : uint8_t { Low, Mid, High, Overhead, Throw, NA, Parry, COUNT };

struct Snapshot {
    float dist = 0.0f;           // |myX - oppX|, same units as max_range in the JSON
    float heightDiff = 0.0f;     // clamp((myY - oppY) / H_MAX, -1, 1); verify which way Y increases
    MoveCat oppMove = MoveCat::NA;   // from the opponent's lookup map; NA when unknown
    int   oppMoveFrames = 0;     // frames since the opponent's move ID last changed (for the parry check)
    float myHealth = 1.0f, oppHealth = 1.0f;   // 0..1
    float myMeter = 0.0f, oppMeter = 0.0f;     // 0..1, 0.25 per bar
    bool  meAirborne = false, oppAirborne = false;
    bool  meAirHitstun = false;  // airborne AND in hitstun: only the air escapes are legal
    int   oppSlotsFilled = 0;    // how many of the opponent's six input slots are filled (depth into a string)
    bool  oppCategoryChanged = false;  // the opponent's move category changed since the last decision
    bool  inShortReach = false;  // dist <= SHORT_REACH, with hysteresis applied by the wrapper
    bool  facingRight = true;    // from isP1OnLeft() and botIsP1; used ONLY by the executor
    uint32_t frame = 0;

    float distNorm() const { return std::clamp(dist / MAX_SEP, 0.0f, 1.0f); } 
};

// Everything one call to the single switch needs. The wrapper fills it every new frame.
struct FrameInput {
    Snapshot snap;
    bool  needAction = false;  // bot can act, and nothing is queued or playing
    bool  airEscapeOnly = false; // airborne + hitstun: only the air escapes may be chosen
    bool  interrupted = false;  // bot was just hit; the wrapper already cleared the queue
    float reward = 0.0f;   // net damage swing since the last decision (RL only)
    bool  trialEnded = false;  // someone was defeated or the frame cap hit
    bool  won = false;
    float fitness = 0.0f;   // piecewise fitness, valid when trialEnded
};