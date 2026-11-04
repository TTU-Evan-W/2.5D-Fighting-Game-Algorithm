/**
 * @file      gamepad.cpp
 * @author    Evan White
 * @date      10-19-2026
 * @brief     Contains the implementation of the Gamepad class, which provides the Python (pybind11) interface for 
 *				using a gamepad controller in C++. This class allows for the initialization, state retrieval, and 
 *				button press detection of a gamepad.
 */
#include "gamepad.h"

// "pyScriptPath" needs to be the FULL OR RELATIVE path directory of the script (header file also contains the default path)
Gamepad::Gamepad(const char* pyScriptPath)
{
	// Set up controller
	try {
		// Get the path for the script and add it 
		// (in case we use subdirectories)
		py::module_ sys = py::module_::import("sys");
		
		sys.attr("path").attr("append")(pyScriptPath);

		gamepad = py::module_::import("controller");
	}
	catch (py::error_already_set& e) {
		std::cerr << "Failed to load Python script: " << e.what() << std::endl;
	}

	if (gamepad) {
		// Gamepad script was loaded. Now we must get the buttons.
		reload_buttons();
	}
}

Gamepad::~Gamepad()
{
	// Anything that needs to happen after the application window is closed.
	
}

void Gamepad::reload_script()
{
	try {
		
	}
	catch (py::error_already_set& e) {
		std::cerr << "Failed to reload Python script (Syntax Error in Python?): " << e.what() << std::endl;
	}
}

void Gamepad::reload_buttons()
{
	auto std_b = gamepad.attr("get_buttons")().cast<std::vector<uint16_t>>();
	auto sp_b = gamepad.attr("get_special_buttons")().cast<std::vector<uint16_t>>();
	auto dpad_b = gamepad.attr("get_dpad_directions")().cast<std::vector<uint16_t>>();

	if (std_b.size() >= 12)
	{
		std::copy_n(std_b.begin(), 12, standard_buttons.begin());
	}
	if (sp_b.size() >= 2)
	{
		std::copy_n(sp_b.begin(), 2, special_buttons.begin());
	}
	if (dpad_b.size() >= 9)
	{
		std::copy_n(dpad_b.begin(), 9, dpad_directions.begin());
	}
}

void Gamepad::press_buttons(std::initializer_list<uint16_t> buttons)
{
	uint16_t button_mask = 0;

	for (auto button : buttons)
	{
		if (button == special_buttons[0] || button == special_buttons[1])
		{
			gamepad.attr("press_special_button")(button);
		}
		else
			button_mask |= button;
	}

	gamepad.attr("press_button")(button_mask);
}

void Gamepad::release_buttons(std::initializer_list<uint16_t> buttons)
{
	uint16_t button_mask = 0;

	for (auto button : buttons)
	{
		if (button == special_buttons[0] || button == special_buttons[1])
		{
			gamepad.attr("release_special_button")(button);
		}
		else
			button_mask |= button;
	}

	gamepad.attr("release_button")(button_mask);
}

void Gamepad::dpad(uint16_t direction)
{
	gamepad.attr("dpad")(direction);
}

void Gamepad::trigger_left(float value)
{
	gamepad.attr("l_trigger_float")(value);
}

void Gamepad::trigger_right(float value)
{
	gamepad.attr("r_trigger_float")(value);
}

void Gamepad::joystick_left(float x, float y)
{
	gamepad.attr("left_stick_float")(x, y);
}

void Gamepad::joystick_right(float x, float y)
{
	gamepad.attr("right_stick_float")(x, y);
}

void Gamepad::update()
{
	gamepad.attr("update")();
}
