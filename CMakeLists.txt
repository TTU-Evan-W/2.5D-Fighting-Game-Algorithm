cmake_minimum_required(VERSION 3.21)

# ----------------------------------
# Project configuration
# ----------------------------------

set(PROJECT_NAME FightingGameSimulator)

if(WIN32) # Dependency configuration for windows only
set(DEPENDENCIES_DIR "${CMAKE_SOURCE_DIR}/.dependencies/Qt")

set(QT_VERSION "6.10.0")

set(QT_ROOT "${DEPENDENCIES_DIR}/${QT_VERSION}/mingw_64")

set(MINGW_ROOT "${DEPENDENCIES_DIR}/Tools/mingw1310_64")

# Configure compilers BEFORE project()
set(CMAKE_C_COMPILER "${MINGW_ROOT}/bin/gcc.exe")
set(CMAKE_CXX_COMPILER "${MINGW_ROOT}/bin/g++.exe")

set(CMAKE_MAKE_PROGRAM
    "${MINGW_ROOT}/bin/mingw32-make.exe"
    CACHE FILEPATH "MinGW Make program"
)

# Tell CMake where Qt is installed
set(CMAKE_PREFIX_PATH "${QT_ROOT}")

endif()

## Install pybind11 dependency

include(FetchContent)

FetchContent_Declare(
    pybind11
    GIT_REPOSITORY https://github.com/pybind/pybind11.git
    GIT_TAG v3.0.1
)

FetchContent_MakeAvailable(pybind11)

project(FightingGameSimulator VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.10 REQUIRED COMPONENTS Widgets)

# Automatically finds Python 3 and its C headers/libraries
find_package(Python3 COMPONENTS Interpreter Development REQUIRED)



qt_add_executable(FightingGameSimulator
    algorithm/src/main.cpp
    algorithm/src/include/gui.h
    algorithm/src/gui.cpp
    algorithm/src/include/json.hpp
    algorithm/src/include/manage_map.h
    algorithm/src/manage_map.cpp
    algorithm/src/include/move_type.h
)

target_compile_definitions(FightingGameSimulator PRIVATE
    PROJECT_ROOT="${CMAKE_SOURCE_DIR}"
)

target_link_libraries(FightingGameSimulator PRIVATE
    Qt6::Widgets
    Python3::Python
    pybind11::embed
)

if(WIN32)
    set_target_properties(FightingGameSimulator PROPERTIES WIN32_EXECUTABLE FALSE)
    # setting WIN32_EXECUTIBLE to false so that the 'cout' print statements are visible

    add_custom_command(TARGET FightingGameSimulator POST_BUILD
        COMMAND "${QT_ROOT}/bin/windeployqt.exe"
                --compiler-runtime
                "$<TARGET_FILE:FightingGameSimulator>"
        COMMENT "Deploying Qt runtime dependencies"
    )
endif()