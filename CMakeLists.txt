cmake_minimum_required(VERSION 3.21)

# ----------------------------------
# Project configuration
# ----------------------------------

set(PROJECT_NAME FightingGameSimulator)

# ----------------------------------
# Windows dependency configuration
# ----------------------------------

if(WIN32)
    set(DEPENDENCIES_DIR "${CMAKE_SOURCE_DIR}/.dependencies/Qt")

    set(QT_VERSION "6.10.0")
    set(QT_ROOT "${DEPENDENCIES_DIR}/${QT_VERSION}/mingw_64")
    set(MINGW_ROOT "${DEPENDENCIES_DIR}/Tools/mingw1310_64")

    set(CMAKE_C_COMPILER "${MINGW_ROOT}/bin/gcc.exe")
    set(CMAKE_CXX_COMPILER "${MINGW_ROOT}/bin/g++.exe")

    set(CMAKE_MAKE_PROGRAM
        "${MINGW_ROOT}/bin/mingw32-make.exe"
        CACHE FILEPATH "MinGW Make program"
    )

    set(CMAKE_PREFIX_PATH "${QT_ROOT}")

    # ----------------------------------
    # Visual studio runs the compiler without MinGW's bin folder on PATH, so 
    # g++ fails silently. This fixes that.
    # ----------------------------------
    file(TO_NATIVE_PATH "${MINGW_ROOT}/bin" MINGW_BIN)
    set(ENV{PATH} "${MINGW_BIN};$ENV{PATH}")
    set(CMAKE_C_COMPILER_LAUNCHER   "${CMAKE_COMMAND}" -E env "PATH=${MINGW_BIN}")
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CMAKE_COMMAND}" -E env "PATH=${MINGW_BIN}")
    set(CMAKE_CXX_LINKER_LAUNCHER   "${CMAKE_COMMAND}" -E env "PATH=${MINGW_BIN}")
endif()

# ----------------------------------
# Initialize project
# ----------------------------------

project(FightingGameSimulator VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# ----------------------------------
# Python configuration
# ----------------------------------

find_package(Python COMPONENTS Interpreter Development REQUIRED)

# # Get Python executable path
# set(PYTHON_EXE_PATH "${Python3_EXECUTABLE}")

# Tell Pybind11 to use modern FindPython mode
set(PYBIND11_FINDPYTHON ON)

# ----------------------------------
# Dependencies
# ----------------------------------

include(FetchContent)

# Pybind11
FetchContent_Declare(
    pybind11
    GIT_REPOSITORY https://github.com/pybind/pybind11.git
    GIT_TAG v3.0.1
)

# Standalone Asio
FetchContent_Declare(
    asio
    GIT_REPOSITORY https://github.com/chriskohlhoff/asio.git
    GIT_TAG asio-1-30-2
)

FetchContent_MakeAvailable(pybind11 asio)

add_library(asio INTERFACE)

target_include_directories(asio SYSTEM INTERFACE
    "${asio_SOURCE_DIR}/asio/include"
)

target_compile_definitions(asio INTERFACE
    ASIO_STANDALONE
)

find_package(Qt6 6.10 REQUIRED COMPONENTS Widgets)

# ----------------------------------
# Executable
# ----------------------------------

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS 
    "algorithm/src/*.cpp"
    "algorithm/src/include/*.h"
    "algorithm/src/include/*.hpp"
    "algorithm/src/python/*.py"
)
foreach(f ${SOURCES})
    message(STATUS "src: ${f}")
endforeach()
qt_add_executable(FightingGameSimulator
    ${SOURCES}
)

target_compile_definitions(FightingGameSimulator PRIVATE
    PROJECT_ROOT="${CMAKE_SOURCE_DIR}"
    QT_NO_KEYWORDS
    ASIO_STANDALONE
    PYTHON_SCRIPT_DIR="${CMAKE_SOURCE_DIR}/algorithm/src/python"
    JSON_DIR="${CMAKE_SOURCE_DIR}/algorithm/json_files"
    MODEL_DIR="${CMAKE_SOURCE_DIR}/algorithm/model"
)

target_link_libraries(FightingGameSimulator PRIVATE 
    ws2_32 wsock32
    Qt6::Widgets
    Python::Python
    pybind11::embed
    asio
)

# ----------------------------------
# Windows deployment
# ----------------------------------

if(WIN32)
    set_target_properties(FightingGameSimulator PROPERTIES
        WIN32_EXECUTABLE FALSE
    )

    add_custom_command(TARGET FightingGameSimulator POST_BUILD
        COMMAND "${QT_ROOT}/bin/windeployqt.exe"
                --compiler-runtime
                "$<TARGET_FILE:FightingGameSimulator>"
        COMMENT "Deploying Qt runtime dependencies"
    )
endif()