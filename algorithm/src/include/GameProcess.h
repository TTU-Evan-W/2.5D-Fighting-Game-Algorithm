#pragma once

#include <windows.h>
#include <string>

enum class Game {
    INJUSTICE_2,
    MORTAL_KOMBAT_11
};

class GameProcess {
public:
    static DWORD FindPID(Game game);
};
