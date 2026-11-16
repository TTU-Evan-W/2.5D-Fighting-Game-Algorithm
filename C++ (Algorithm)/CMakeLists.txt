add_executable(algorithm
    Header Files/gamepad.h
    Header Files/MemUtils.h
    Header Files/TCPManager.h
    Header Files/ThreadManager.h

    Source Files/main.cpp
    Source Files/gamepad.cpp
    Source Files/MemUtils.cpp
    Source Files/TCPManager.cpp
    Source Files/ThreadManager.cpp
)

set_target_properties(algorithm PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)