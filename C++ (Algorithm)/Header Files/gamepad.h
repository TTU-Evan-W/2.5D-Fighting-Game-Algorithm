#pragma once
/**
 * @file      gamepad.h
 * @author    Evan White
 * @date      10-19-2026
 * @brief     Header file for 'gamepad.cpp' -> see 'gamepad.cpp' for more information.
 */

#include <pybind11/embed.h>
#include <iostream>

namespace py = pybind11;



class Gamepad
{
private:
	py::scoped_interpreter guard{};

	py::module_ gamepad;

public:
	Gamepad(const char* pyScriptPath);
	~Gamepad();


};