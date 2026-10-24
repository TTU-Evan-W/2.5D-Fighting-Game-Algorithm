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

#pragma region Buttons definitions GAMEPAD_H
#define CROSS standard_buttons[0]		// A
#define SQUARE standard_buttons[1]		// X
#define TRIANGLE standard_buttons[2]	// Y
#define CIRCLE standard_buttons[3]		// B
#define SHOULDER_L standard_buttons[4]
#define SHOULDER_R standard_buttons[5]
#define TRIGGER_L standard_buttons[6]
#define TRIGGER_R standard_buttons[7]
#define THUMB_L standard_buttons[8]
#define THUMB_R standard_buttons[9]
#define OPTIONS standard_buttons[10]
#define SHARE standard_buttons[11]

#define TOUCHPAD special_buttons[0]
#define PS special_buttons[1]

#define DPAD_NONE dpad_directions[0]
#define DPAD_UP dpad_directions[1]
#define DPAD_RIGHT dpad_directions[2]
#define DPAD_LEFT dpad_directions[3]
#define DPAD_DOWN dpad_directions[4]
#define DPAD_NE dpad_directions[5]
#define DPAD_NW dpad_directions[6]
#define DPAD_SE dpad_directions[7]
#define DPAD_SW dpad_directions[8]
#pragma endregion


class Gamepad
{
private:
	py::scoped_interpreter guard{};

	py::module_ gamepad;



public:
	std::array<uint16_t, 12> standard_buttons;
	std::array<uint16_t, 2> special_buttons;
	std::array<uint16_t, 9> dpad_directions;

	Gamepad(const char* pyScriptPath = "././Python (GamepadInput)/"); // "Source Files" -> "C++ (Algorithm)" -> "CSC2400-FinalProject" -> "Python (GamepadInput)"
	~Gamepad();

	void reload_script();

	void reload_buttons();

	// Pass through a list of any buttons you currently want to press. 
	// Note: This does not work for trigger buttons (L2, R2) or the DPAD.
	// REMEMBER TO UPDATE!
	// Ex: gamepad.press_buttons({CROSS, SQUARE});
	void press_buttons(std::initializer_list<uint16_t> buttons);

	// Pass through a list of any buttons you currently want to release. 
	// Note: This does not work for trigger buttons (L2, R2) or the DPAD.
	// REMEMBER TO UPDATE!
	// Ex: gamepad.release_buttons({CROSS, SQUARE});
	void release_buttons(std::initializer_list<uint16_t> buttons);

	// Pass through the direction you want to press on the DPAD.
	// REMEMBER TO UPDATE!
	// Ex: gamepad.dpad(DPAD_UP);
	void dpad(uint16_t direction);

	// Pass through a value between 0.0 and 1.0 to trigger the left trigger (L2).
	// REMEMBER TO UPDATE!
	// Ex: gamepad.trigger_left(0.5f);
	void trigger_left(float value);

	// Pass through a value between 0.0 and 1.0 to trigger the right trigger (R2).
	// REMEMBER TO UPDATE!
	// Ex: gamepad.trigger_right(0.5f);
	void trigger_right(float value);

	// Pass through a value between -1.0 and 1.0 for both the x and y axis of the 
	// left joystick.
	// REMEMBER TO UPDATE!
	// Ex: gamepad.joystick_left(0.5f, -0.5f);
	void joystick_left(float x, float y);

	// Pass through a value between -1.0 and 1.0 for both the x and y axis of the
	// right joystick.
	// REMEMBER TO UPDATE!
	// Ex: gamepad.joystick_right(0.5f, -0.5f);
	void joystick_right(float x, float y);

	// Must be called in order for the gamepad to start sending any changed state(s) of any
	// of the buttons, joystick, triggers, or DPAD.
	void update();
};