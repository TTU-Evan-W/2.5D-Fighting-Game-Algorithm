cmake_minimum_required(VERSION 3.16)

project(2.5D-FIghting-Game_algorithm VERSION 1.0 LANGUAGES CXX)

find_package(Python3 COMPONENTS Interpreter REQUIRED)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)

add_subdirectory("C++ (Algorithm)")