/**
 * @file      gamepad.cpp
 * @author    Evan White
 * @date      10-19-2026
 * @brief     Contains the implementation of the Gamepad class, which provides the Python (pybind11) interface for 
 *				using a gamepad controller in C++. This class allows for the initialization, state retrieval, and 
 *				button press detection of a gamepad.
 */
#include "gamepad.h"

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
}

Gamepad::~Gamepad()
{

}
