/**
 * @file      gamepad.cpp
 * @author    Evan White
 * @date      10-19-2026
 * @brief     Contains the implementation of the Gamepad class, which provides the Python (pybind11) interface for 
 *				using a gamepad controller in C++. This class allows for the initialization, state retrieval, and 
 *				button press detection of a gamepad.
 */
#include "include/gamepad.h"
#include <iostream>
#include <filesystem>
#include <pybind11/stl.h>

// "pyScriptPath" needs to be the FULL OR RELATIVE path directory of the script (header file also contains the default path)
Gamepad::Gamepad(const char* pyScriptPath)
{
    try {
        py::module_ sys = py::module_::import("sys");

        // Add the directory containing controller.py
        sys.attr("path").attr("insert")(0, pyScriptPath);

        // Debug: Print Python search paths
        py::list paths = sys.attr("path");

        std::cout << "Python search paths:" << std::endl;

        for (auto path : paths) {
            std::cout << "  " << py::str(path).cast<std::string>() << std::endl;
        }

		std::cout << "Script directory: " << pyScriptPath << std::endl;
		std::cout << "Current directory: " << std::filesystem::current_path() << std::endl;

        // Import controller.py
        gamepad = py::module_::import("controller");
    }
    catch (py::error_already_set& e) {
        std::cerr << "Failed to load Python script: "
                  << e.what() << std::endl;
    }

    if (gamepad) {
        reload_buttons();
    }
}

Gamepad::~Gamepad()
{
	// Anything that needs to happen after/when the application window is closed.
	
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

void Gamepad::applyMask(uint64_t mask)
{
	if (!gamepad) return;

	uint64_t changed = mask ^ last_mask;
	if (changed == 0) return;

	uint64_t pressed = mask & changed;
	uint64_t released = last_mask & changed;

	// 1. Standard Buttons (Bits 0–11, skipping 6 & 7 which are analog triggers)
	uint16_t press_std = 0;
	uint16_t release_std = 0;

	for (int i = 0; i < 12; ++i)
	{
		if (i == 6 || i == 7) continue;

		uint64_t bit = 1ULL << i;
		if (pressed & bit)       press_std |= standard_buttons[i];
		else if (released & bit) release_std |= standard_buttons[i];
	}

	if (press_std != 0)   press_buttons({ press_std });
	if (release_std != 0) release_buttons({ release_std });

	// 2. Analog Triggers (Bits 6–7)
	if (changed & InputMask::m_TRIGGER_L) {
		trigger_left((mask & InputMask::m_TRIGGER_L) ? 1.0f : 0.0f);
	}
	if (changed & InputMask::m_TRIGGER_R) {
		trigger_right((mask & InputMask::m_TRIGGER_R) ? 1.0f : 0.0f);
	}

	// 3. Special Buttons (Bits 12–13)
	if (changed & InputMask::m_TOUCHPAD) {
		if (pressed & InputMask::m_TOUCHPAD) press_buttons({ TOUCHPAD });
		else                                 release_buttons({ TOUCHPAD });
	}
	if (changed & InputMask::m_PS) {
		if (pressed & InputMask::m_PS) press_buttons({ PS });
		else                           release_buttons({ PS });
	}

	// 4. D-Pad (Bits 14–17)
	if (changed & InputMask::DPAD_MASK)
	{
		switch (mask & InputMask::DPAD_MASK)
		{
		case InputMask::m_DPAD_UP:    dpad(DPAD_UP);    break;
		case InputMask::m_DPAD_RIGHT: dpad(DPAD_RIGHT); break;
		case InputMask::m_DPAD_LEFT:  dpad(DPAD_LEFT);  break;
		case InputMask::m_DPAD_DOWN:  dpad(DPAD_DOWN);  break;
		case InputMask::m_DPAD_NE:    dpad(DPAD_NE);    break;
		case InputMask::m_DPAD_NW:    dpad(DPAD_NW);    break;
		case InputMask::m_DPAD_SE:    dpad(DPAD_SE);    break;
		case InputMask::m_DPAD_SW:    dpad(DPAD_SW);    break;
		default:                      dpad(DPAD_NONE);  break;
		}
	}

	// 5. Push changes and save state
	update();
	last_mask = mask;
}
