#pragma once

#include <cstdint>

// Move classification
enum MoveType : uint8_t {
    LOW,
    MID,
    HIGH,
    OVERHEAD,
    THROW,
    NA,
    PARRY
};