# 2.5D Fighting Game Algorithm

[![Test Compile Algorithm (Windows x86-64)](https://github.com/TTU-Evan-W/2.5D-Fighting-Game-Algorithm/actions/workflows/test-compile-algorithm.yml/badge.svg)](https://github.com/TTU-Evan-W/2.5D-Fighting-Game-Algorithm/actions/workflows/test-compile-algorithm.yml)

[![Test Compile Code Examples (Linux x86-64)](https://github.com/TTU-Evan-W/2.5D-Fighting-Game-Algorithm/actions/workflows/test-compile-code-examples.yml/badge.svg)](https://github.com/TTU-Evan-W/2.5D-Fighting-Game-Algorithm/actions/workflows/test-compile-code-examples.yml)

- [Link for OneDrive](https://1drv.ms/f/c/ba75609cba595f10/IgBD6nVoV04BRK2kAuBUs4URAe62DG9nNTJidyVIyzaSasA) (DELETE & PRIVATE LINK WHEN PROJECT IS MADE PUBLIC)

## Team Members & Contributors
- Matt Nokes - GUI implementation, json + map parsing functionality, CI/CD build tests, CMake and other build tools
- Zach Seitner - C++ json and brute force implementation. 
- Evan White - Python implementation of TCP control and Gamepad (Controller) input, memory scanning and interpretation, and thread managing.

## Problem Description
...

## Repository Structure
```
├── /.dependencies              # Additional C++ Libraries used (Created during installation instructions)
├── /algorithm                  # Modular C++ source and header files as well as JSON files of character move info (Memory scanning, Parser, Algorithms)
├── /code_examples              # C++ code examples for GUI
├── /Python (GamepadInput)      # Modular Python source files (GamepadInput handling, TCP gamepad pass-thru)
├── /Results                    # Presentation slide decks and recordings for project delivery
├── /Docs                       # Contains the project proposal
├── README.md                   # Project overview and reproduction instructions
├── requirements_machine1.txt   # Python system dependencies for environment replication on machine 1
└── requirements_machine2.txt   # Python system dependencies for environment replication on machine 2
```

## Libraries used

- **C++ Libraries**
  - [asio](https://github.com/chriskohlhoff/asio)
	- For TCP communication between the two machines.
  - [nlohmann/json](https://github.com/nlohmann/json)
	- For parsing JSON files containing character move information.
  - [pybind11](https://github.com/pybind/pybind11)
	- For running Python code in C++. Specifically controlling gamepad input.
  - [QT (GUI)](https://doc.qt.io/qt-6/)
	- For running a GUI.

- **Python Libraries**
  - [vgamepad](https://pypi.org/project/vgamepad/)
	- For gamepad input into the game on machine 2.
  - [inputs](https://pypi.org/project/inputs/)
	- For reading gamepad input on machine 1.
  - aqinstall
	- Used for installing C++ Libraries

## Instructions for Installation and Execution

### 1. Prerequisites
Ensure you have access to two machines:
1. **Machine 1**: A Windows machine with a gamepad (controller) connected to it. This machine will run the Python script that captures gamepad input and sends it over TCP to Machine 2. (***Only for menu/character selection of bot***)
2. **Machine 2**: A Windows machine that will...
	a. Receive the gamepad input via TCP from Machine 1 for pass-thru. (***Only for menu/character selection of bot***)
	b. Has the game running. (Injustice 2)
		i. Ensure your machine is powerful enough.
	c. Reads memory and interprets the game state to something the algorithm can parse.
	d. Runs the algorithm to determine the next move.

Ensure you have **Python 3.9+** and 'pip' installed on your machines.

### 2. Environment Setup


**<u>Machine 1</u>** (Sends gamepad inputs to Machine 2)

Run the following commands in your terminal:
```bash
# Clone the repository
git clone https://github.com/TTU-Evan-W/2.5D-Fighting-Game-Algorithm.git

# Move into root directory
cd "2.5D-Fighting-Game-Algorithm"

# Install python dependencies
pip install -r requirements_machine1.txt

# Connect your gamepad (controller) to Machine 1 and...
# ensure it is recognized by the system.
cd "Python (GamepadInput)"

# When the TCP server is running (see ...) on our C++ program,
# run the following command to start the gamepad input script:
python -m tcp_control.py
# NOTE: You will need to re-run the command anytime you stop/start 
# the TCP server.
```

**<u>Machine 2</u>** (Runs game + algorithm)

Run the following commands in your terminal:
```bash
# Clone the repository
git clone https://github.com/TTU-Evan-W/2.5D-Fighting-Game-Algorithm.git

# Move into root directory
cd "2.5D-Fighting-Game-Algorithm"

# Download pybind11-3.1.0 & asio (for C++ Libraries)
git clone --branch v3.1.0 --depth 1 https://github.com/pybind/pybind11.git ".dependencies/pybind11-3.1.0"
git clone --branch asio-1-38-2 --depth 1 https://github.com/chriskohlhoff/asio.git ".dependencies/asio-master"

# Install python dependencies
pip install -r requirements_machine2.txt
```
Follow the wizard for *vgamepad* and install the driver.

Then, restart your machine.

Following the restart, run this script in your powershell terminal:
```bash
powershell -ExecutionPolicy Bypass -File .\scripts\setup_windows.ps1
```

Wait until the script says "Installation completed successfully."

---

### How to Build and Run from Source ###

<b> 1. Install Prerequisites </b>

Prerequisites:
1. Install Visual C++ build tools @ https://visualstudio.microsoft.com/visual-cpp-build-tools/
- <i>When the setup window pops up, do not install anything extra, just click the Install button at the bottom right </i>
2. Install Python 3.14 (Or any version between that and 3.9)
- <i> Do not install version 3.15; it will fail to install project dependencies as it is too new for the necessary python programs </i>
- <i> Check the box to install python to path </i>
3. Install CMake
4. Install git

Once the prerequisites are satisfied:
1. Open powershell and `cd` into the root directory of this project
2. Run this powershell script: `powershell -ExecutionPolicy Bypass -File .\scripts\setup_windows.ps1`

<b> 2. Build </b>

Powershell method:
1. `cd` into project root folder
2. run `cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release`
3. run `cmake --build build`
- <i> If the project fails to build, re-run the setup_windows.ps1 script and then try the cmake commands again. </i>

VSCode method:
1. Open VSCode
2. Install VSCode extensions for CMake, Python, C++, and Qt Extension Pack
3. In VSCode do ctrl+shift+p and type CMake: Select a Kit and press enter
4. Click Scan for Kits recursively in specific directories
5. Navigate to .dependencies/Qt/Tools and click Ok
6. ctrl+slift+p and type again: CMake: Select a Kit and press enter
7. Select the GCC 13.1.0-x86-64-w64-mingw32 (should have a file path to the right that includes '.dependencies' in the file path)
8. Click the play button at the bottom left of the VSCode window. This will compile and run the project

<b> 3. Run </b>

Powershell method:
- Run: `.\build\FightingGameSimulator.exe`

VSCode method:

- Click the play button at the bottom left of the VSCode window.

---
**Generative AI Statement:**

The development of this repository involved the collaborative assistance of generative AI models (including Gemini, Claude, and ChatGPT).


**Scope of Assistance:**

- Document formatting for organization and clarity.

- Commit Messages for conciseness and clarity.

- Memory mapping and understanding of certain C++ libraries and functions were aided by generative AI models. The AI models provided suggestions and insights that helped in understanding the structure and functionality of the codebase. 

- Basic GUI design

- Script guidance on creating the setup_windows.ps1 script that installs Qt6 dependencies

- CMake dependency troubleshooting

- Windows runner YAML file

The human authors remain fully responsible for all final decisions regarding the implementation, design, and execution of the algorithm.
