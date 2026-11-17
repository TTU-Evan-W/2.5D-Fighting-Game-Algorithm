cmake_minimum_required(VERSION 3.21)

project(FightingGameSimulator VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

qt_add_executable(FightingGameSimulator
    algorithm/src/main.cpp
    algorithm/src/include/gui.h
    algorithm/src/gui.cpp
    algorithm/src/include/json.hpp
    algorithm/src/include/create_map.h
    algorithm/src/create_map.cpp
)

target_link_libraries(FightingGameSimulator PRIVATE Qt6::Widgets)

if(WIN32)
    set_target_properties(FightingGameSimulator PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
