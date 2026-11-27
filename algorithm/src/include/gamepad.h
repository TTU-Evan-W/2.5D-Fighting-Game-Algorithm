#pragma once
/**
 * @file      gamepad.h
 * @author    Evan White
 * @date      10-19-2026
 * @brief     Header file for 'gamepad.cpp' -> see 'gamepad.cpp' for more information.
 */


 // test start
// #ifdef slots 
// #undef slots
// #endif

// #include <pybind11/embed.h>
// test end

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

namespace InputMask {
	constexpr uint64_t NONE = 0ULL;

	// --- Standard Buttons (Bits 0–11) ---
	constexpr uint64_t m_CROSS = 1ULL << 0;  // A
	constexpr uint64_t m_SQUARE = 1ULL << 1;  // X
	constexpr uint64_t m_TRIANGLE = 1ULL << 2;  // Y
	constexpr uint64_t m_CIRCLE = 1ULL << 3;  // B
	constexpr uint64_t m_SHOULDER_L = 1ULL << 4;  // LB
	constexpr uint64_t m_SHOULDER_R = 1ULL << 5;  // RB
	constexpr uint64_t m_TRIGGER_L = 1ULL << 6;  // LT
	constexpr uint64_t m_TRIGGER_R = 1ULL << 7;  // RT
	constexpr uint64_t m_THUMB_L = 1ULL << 8;  // LS
	constexpr uint64_t m_THUMB_R = 1ULL << 9;  // RS
	constexpr uint64_t m_OPTIONS = 1ULL << 10; // Start
	constexpr uint64_t m_SHARE = 1ULL << 11; // Back

	// --- Special Buttons (Bits 12–13) ---
	constexpr uint64_t m_TOUCHPAD = 1ULL << 12;
	constexpr uint64_t m_PS = 1ULL << 13;

	// --- D-Pad Cardinals (Bits 14–17) ---
	constexpr uint64_t m_DPAD_NONE = 0ULL;
	constexpr uint64_t m_DPAD_UP = 1ULL << 14;
	constexpr uint64_t m_DPAD_RIGHT = 1ULL << 15;
	constexpr uint64_t m_DPAD_LEFT = 1ULL << 16;
	constexpr uint64_t m_DPAD_DOWN = 1ULL << 17;

	// --- D-Pad Diagonals (Composite) ---
	constexpr uint64_t m_DPAD_NE = m_DPAD_UP | m_DPAD_RIGHT;
	constexpr uint64_t m_DPAD_NW = m_DPAD_UP | m_DPAD_LEFT;
	constexpr uint64_t m_DPAD_SE = m_DPAD_DOWN | m_DPAD_RIGHT;
	constexpr uint64_t m_DPAD_SW = m_DPAD_DOWN | m_DPAD_LEFT;

	// --- Group Masks (Helpful for clearing/extracting) ---
	constexpr uint64_t STANDARD_MASK = 0x0FFFULL;          // Bits 0–11
	constexpr uint64_t SPECIAL_MASK = 0x3000ULL;          // Bits 12–13
	constexpr uint64_t DPAD_MASK = m_DPAD_UP | m_DPAD_RIGHT | m_DPAD_LEFT | m_DPAD_DOWN;



	// Converts a MoveDEC value (e.g., 983041 for F+X) into an InputMask.
	// Set facingRight = false when on P2 side so Forward/Back flip automatically.
	constexpr uint64_t fromMoveDec(uint32_t moveDec, bool facingRight = true) noexcept
	{
		uint64_t mask = NONE;

		// 1. Decode Action / Attack (upper 16 bits)
		switch (moveDec & 0xFFFF0000u)
		{
		case 0x00000000u: break;                                      // Direction-only (D, F, B, U, FU, BU)
		case 0x000F0000u: mask |= m_SQUARE;                    break; // 1 / X
		case 0x00100000u: mask |= m_TRIANGLE;                  break; // 2 / Y
		case 0x00110000u: mask |= m_CROSS;                     break; // 3 / A

			// Extensions for moves in batman_moves_with_binary.json
		case 0x00200000u: mask |= m_CIRCLE;                    break; // 4 / B (Character Power)  -> dec 2097152
		case 0x00210000u: mask |= m_TRIGGER_R;                 break; // MB (Meter Burn)          -> dec 2162688
		case 0x00220000u: mask |= m_SHOULDER_L;                break; // Throw (LB)               -> dec 2228224
		case 0x00230000u: mask |= m_TRIGGER_L | m_TRIGGER_R;   break; // Super Move (LT + RT)     -> dec 2293760
		default:          return NONE;
		}

		// 2. Decode Direction (lower 16 bits)
		const uint64_t forward = facingRight ? m_DPAD_RIGHT : m_DPAD_LEFT;
		const uint64_t back = facingRight ? m_DPAD_LEFT : m_DPAD_RIGHT;

		switch (moveDec & 0x0000FFFFu)
		{
		case 0x00u: break;
		case 0x01u: mask |= forward;              break; // F
		case 0x02u: mask |= back;                 break; // B
		case 0x04u: mask |= m_DPAD_DOWN;          break; // D
		case 0x28u: mask |= m_DPAD_UP;            break; // U
		case 0x26u: mask |= forward | m_DPAD_UP;  break; // F + U
		case 0x27u: mask |= back | m_DPAD_UP;  break; // B + U
		default:    return NONE;
		}

		return mask;
	}
}

class Gamepad
{
private:
	py::scoped_interpreter guard{};

	py::module_ gamepad;

	uint64_t last_mask = InputMask::NONE;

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

	// Apply Inputs through a mask
	void applyMask(uint64_t);
};