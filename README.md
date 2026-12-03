# 2.5D Fighting Game Algorithm

[![Test Compile Algorithm (Windows x86-64)](https://github.com/TTU-Evan-W/2.5D-Fighting-Game-Algorithm/actions/workflows/test-compile-algorithm.yml/badge.svg)](https://github.com/TTU-Evan-W/2.5D-Fighting-Game-Algorithm/actions/workflows/test-compile-algorithm.yml)

[![Test Compile Code Examples (Linux x86-64)](https://github.com/TTU-Evan-W/2.5D-Fighting-Game-Algorithm/actions/workflows/test-compile-code-examples.yml/badge.svg)](https://github.com/TTU-Evan-W/2.5D-Fighting-Game-Algorithm/actions/workflows/test-compile-code-examples.yml)

## Table of Contents
- [Team Members & Contributors](#team-members--contributors)
- [Problem Description](#problem-description)
- [Repository Structure](#repository-structure)
- [Libraries Used](#libraries-used)
- [Installation and Execution](#installation-and-execution)
- [Using the Bot](#using-the-bot)
- [Troubleshooting](#troubleshooting)
- [Future Work](#future-work)
- [Generative AI Statement](#generative-ai-statement)

## Team Members & Contributors
- **Matt Nokes** - GUI implementation, JSON + map parsing functionality, CI/CD build tests, CMake and other build tools
- **Zach Seitner** - C++ JSON and brute force implementation
- **Evan White** - Python implementation of TCP control and gamepad (controller) input, memory scanning and interpretation, and thread managing

## Problem Description
This project is a bot that plays **Injustice 2**, a 2.5D fighting game, on PC. The bot reads the live game state directly from the game's process memory, including player positions, health, meter, current move IDs and state flags. An algorithm uses that state to choose the next move, and the move is sent to the game through a virtual DualShock 4 (PlayStation) controller (vgamepad, called from C++ through pybind11). Character move data, such as inputs, damage, startup and frame advantage, is stored in per-character JSON files and loaded into a move lookup table.

The goal is to compare different algorithmic approaches to the same real-time decision problem. Training and evaluation are done in the game's practice mode against the in-game CPU.

The Qt GUI lets you:
- **Choose the bot's character and the opponent's character**
- **Choose which player the bot controls** (Player 1 or Player 2)
- **Choose a mode:**
  - **Manual Control** — Not an algorithm. Passes controller input from Machine 1 through to the game over TCP. Used for menu navigation and character selection.
  - **Brute Force** — Scores every available move from the character's move data and performs the best one.
  - **Genetic** — Play a trained individual, or train a new population. Each individual is a set of weights over game-state features, and fitness is scored from match results (win/loss, health and match length).
  - **Q-Learning** — Play a trained Q-table, or train one. The bot learns from a simplified, bucketed game state (distance, opponent's move type, health standing, meter, opponent airborne), with rewards based on damage dealt versus damage taken and on winning or losing.

## Repository Structure
```
├── .github/workflows/          # CI build tests (Windows algorithm build, Linux code examples)
├── algorithm/
│   ├── json_files/             # Character move data, standard input mappings, character map
│   ├── model/                  # Saved Genetic / Q-Learning models (see "Saved models")
│   ├── src/                    # C++ source files (.cpp): GUI, memory reading, algorithms, threads
│   │   ├── include/            # C++ header files
│   │   └── python/             # controller.py (vgamepad, used by the bot); gui_control.py / tcp_control.py (Machine 1 clients)
│   ├── CppProperties.json
│   └── brute_force_psydo.txt   # Brute force pseudocode
├── code_examples/              # Small standalone C++ examples (GUI, JSON loading, hash map, PID lookup)
├── Results/                    # Presentation slide decks, recordings and evaluation results
├── scripts/
│   ├── setup_windows.ps1       # Installs Qt 6.10.0 and MinGW 13.1.0 for Machine 2
│   └── build_windows.ps1       # Builds FightingGameSimulator.exe into build/
├── .dependencies/              # Third-party C++ libraries, Qt and MinGW (created during setup, not in git)
├── CMakeLists.txt              # Build configuration
├── LICENSE
├── README.md                   # Project overview and reproduction instructions
├── requirements_machine1.txt   # Python dependencies for Machine 1
└── requirements_machine2.txt   # Python dependencies for Machine 2
```

## Libraries Used

- **C++ Libraries**
  - [asio](https://github.com/chriskohlhoff/asio)
    - For TCP communication between the two machines.
  - [nlohmann/json](https://github.com/nlohmann/json)
    - For parsing JSON files containing character move information and saving trained models.
  - [pybind11](https://github.com/pybind/pybind11)
    - For running Python code in C++. Specifically controlling gamepad input.
  - [Qt 6 (GUI)](https://doc.qt.io/qt-6/)
    - For running a GUI.

- **Python Libraries**
  - [vgamepad](https://pypi.org/project/vgamepad/)
    - For gamepad input into the game on Machine 2.
  - [inputs](https://pypi.org/project/inputs/)
    - For reading gamepad input on Machine 1.
  - [aqtinstall](https://pypi.org/project/aqtinstall/)
    - For installing Qt and the MinGW compiler (used by the setup script).

## Installation and Execution

### Overview
This project uses two Windows machines:

1. **Machine 1** — Runs a Python script that sends controller inputs over TCP to Machine 2, either from a physical gamepad or from an on-screen window. Must be on the same LAN as Machine 2. (***Only needed for menu/character selection of the bot***)
2. **Machine 2** — Runs Injustice 2 and the bot program, which:
    - Receives gamepad input from Machine 1 over TCP for pass-thru. (***Only for menu/character selection of the bot***)
    - Reads game memory and interprets the game state into something the algorithm can parse.
    - Runs the algorithm to determine the next move.

> Make sure Machine 2 is powerful enough to run Injustice 2 and the bot at the same time. The bot reads game memory, runs the algorithm and drives the virtual controller on separate threads while the game runs, and training sessions can last a long time. So Machine 2 needs some headroom above what the game alone requires.

**Estimated recommended specs for Machine 2:**

| Component | Injustice 2 alone (official recommended) | Game + bot (our estimate) |
|---|---|---|
| OS | 64-bit Windows 7 / 10 | 64-bit Windows 10 / 11 |
| CPU | Intel Core i3-2100 / AMD FX-6300 / Ryzen 5 1400 | 4+ cores / 8 threads (e.g., Intel Core i5-8400 / Ryzen 5 2600 or newer) |
| RAM | 8 GB | 16 GB |
| GPU | GTX 780 or GTX 1060 6GB / Radeon R9 290 or RX 570 | GTX 1060 6GB / RX 570 or better |
| Storage | 60 GB | ~70 GB (game + Qt, MinGW and build files) |

The game alone should hold 60 FPS at 1080p on the official recommended hardware. The bot's estimate is ours and hasn't been benchmarked. Machine 1 only runs a small Python script, so almost any Windows PC works.

---

### Machine 2 (Runs game + algorithm)

#### 1. Install prerequisites
1. [Visual C++ Build Tools](https://visualstudio.microsoft.com/visual-cpp-build-tools/)
    - *When the setup window pops up, do not install anything extra, just click the Install button at the bottom right.*
2. Python 3.9 – 3.14, 64-bit, from [python.org](https://www.python.org/downloads/windows/) (or the Python install manager)
    - *Do not install 3.15; it is too new for some of the project's Python dependencies.*
    - *Do not use the Microsoft Store version. The bot needs a Python install that includes `include\Python.h` and a `libs` folder.*
    - *Check the box to add Python to PATH.*
    - *Turn off the Store stubs: Settings → Apps → Advanced app settings → App execution aliases → turn off `python.exe` and `python3.exe`.*
3. CMake (3.21 or newer)
4. Git

#### 2. Clone the repository and dependencies
Open PowerShell and run:
```powershell
# Clone the repository and move into it
git clone https://github.com/TTU-Evan-W/2.5D-Fighting-Game-Algorithm.git
cd "2.5D-Fighting-Game-Algorithm"

# Download pybind11 v3.1.0 & asio (header-only C++ libraries)
git clone --branch v3.1.0 --depth 1 https://github.com/pybind/pybind11.git ".dependencies/pybind11-3.1.0"
git clone --branch asio-1-38-2 --depth 1 https://github.com/chriskohlhoff/asio.git ".dependencies/asio-master"

# Install Python dependencies (vgamepad)
py -m pip install -r requirements_machine2.txt
```

A **ViGEmBus driver installer** will pop up while vgamepad installs. Follow the wizard to install the driver, then **restart your machine**.

> vgamepad must be installed into the **same Python** that the bot embeds (the one CMake finds). If you have more than one Python installed, `py -0p` lists them; install with that exact interpreter, e.g. `& "<python folder>\python.exe" -m pip install vgamepad`.

#### 3. Run the setup script
After restarting, open PowerShell in the project root and run:
```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\setup_windows.ps1
```

This installs aqtinstall, then uses it to install Qt 6.10.0 and MinGW-w64 13.1.0 into `.dependencies/Qt`. Wait until it prints "Installation completed successfully." The script is safe to re-run; anything already installed is skipped.

#### 4. Build

**PowerShell method** (from the project root):
```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\build_windows.ps1
```

**VSCode method:**
1. Open the project folder in VSCode.
2. Install the VSCode extensions for CMake, Python, C++, and the Qt Extension Pack.
3. Press `Ctrl+Shift+P`, type **CMake: Select a Kit**, and press Enter.
4. Click **Scan for Kits recursively in specific directories**.
5. Navigate to `.dependencies/Qt/Tools` and click OK.
6. Press `Ctrl+Shift+P` and run **CMake: Select a Kit** again.
7. Select **GCC 13.1.0 x86_64-w64-mingw32** (the file path to the right should include `.dependencies`).
8. Click the play button at the bottom left of the VSCode window. This compiles and runs the project.

**Visual Studio method** (CMake presets + Ninja):

1. Create `CMakePresets.json` in the repo root with the content below, then **fully restart Visual Studio** (reopening the folder is not enough).
2. Pick **MinGW Debug (Qt)** as the configuration, then **Project → Delete Cache and Reconfigure**. Output → CMake should end in "Generating done".
3. Pick **FightingGameSimulator.exe** as the startup item next to the Run arrow.
4. Create `.vs/launch.vs.json` (right-click the project → Add Debug Configuration → Default) using the content below, so the program can find Python when it starts.

```json
{
  "version": 3,
  "configurePresets": [
    {
      "name": "mingw-base",
      "hidden": true,
      "generator": "Ninja",
      "binaryDir": "${sourceDir}/out/build/${presetName}",
      "installDir": "${sourceDir}/out/install/${presetName}",
      "cacheVariables": {
        "CMAKE_C_COMPILER": "${sourceDir}/.dependencies/Qt/Tools/mingw1310_64/bin/gcc.exe",
        "CMAKE_CXX_COMPILER": "${sourceDir}/.dependencies/Qt/Tools/mingw1310_64/bin/g++.exe"
      },
      "environment": {
        "PATH": "${sourceDir}/.dependencies/Qt/Tools/mingw1310_64/bin;${sourceDir}/.dependencies/Qt/6.10.0/mingw_64/bin;$penv{PATH}",
        "PYTHONHOME": "",
        "PYTHONPATH": ""
      },
      "condition": { "type": "equals", "lhs": "${hostSystemName}", "rhs": "Windows" }
    },
    { "name": "mingw-debug", "displayName": "MinGW Debug (Qt)", "inherits": "mingw-base", "cacheVariables": { "CMAKE_BUILD_TYPE": "Debug" } },
    { "name": "mingw-release", "displayName": "MinGW Release (Qt)", "inherits": "mingw-base", "cacheVariables": { "CMAKE_BUILD_TYPE": "Release" } }
  ]
}
```

`.vs/launch.vs.json` (replace `<python folder>` with your Python install folder, with doubled backslashes; deleting the `.vs` folder deletes this file):
```json
{
  "version": "0.2.1",
  "configurations": [
    {
      "type": "default",
      "project": "CMakeLists.txt",
      "projectTarget": "FightingGameSimulator.exe",
      "name": "FightingGameSimulator.exe",
      "env": {
        "PYTHONHOME": "<python folder>",
        "PATH": "<python folder>;${env.PATH}"
      }
    }
  ]
}
```

- If CMake can't find Python on its own, add `Python_EXECUTABLE`, `Python_INCLUDE_DIR`, `Python_LIBRARY` and `Python_ROOT_DIR` to the preset's `cacheVariables` (see [Troubleshooting](#troubleshooting)).
- If the shared `CMakePresets.json` must stay untouched, save the same content as `CMakeUserPresets.json` and hide it from git with `Add-Content .git\info\exclude "CMakeUserPresets.json"`.

**Terminal build with Ninja** (uses Visual Studio's bundled Ninja; `-DCMAKE_MAKE_PROGRAM` is required because `CMakeLists.txt` caches mingw32-make as the make program):
```powershell
$ninja = (Get-ChildItem "C:\Program Files\Microsoft Visual Studio" -Recurse -Filter ninja.exe | Select-Object -First 1).FullName
$env:PATH = "$(Split-Path $ninja);$PWD\.dependencies\Qt\Tools\mingw1310_64\bin;$env:PATH"
cmake --preset mingw-debug -DCMAKE_MAKE_PROGRAM="$ninja"
cmake --build out/build/mingw-debug
```

> If you hit build issues, see [Troubleshooting](#troubleshooting).

#### 5. Run
- **PowerShell:** `.\build\FightingGameSimulator.exe`
- **VSCode:** Click the play button at the bottom left of the VSCode window.
- **Visual Studio:** Click the Run arrow with **FightingGameSimulator.exe** selected.

> If the program won't start or can't find Python, see [Troubleshooting](#troubleshooting).

---

### Machine 1 (Sends gamepad inputs to Machine 2)

Requires Python 3.9 – 3.14 and Git. Machine 1 and Machine 2 must be on the **same local network (LAN)**. Run:
```powershell
git clone https://github.com/TTU-Evan-W/2.5D-Fighting-Game-Algorithm.git
cd "2.5D-Fighting-Game-Algorithm"
py -m pip install -r requirements_machine1.txt
cd algorithm\src\python
```

There are two client scripts in this folder. Both send inputs to Machine 2 the same way; pick one:
- **`gui_control.py`** — Windowed version. **No physical controller needed**; inputs are sent from the window.
- **`tcp_control.py`** — Terminal version. **Requires a physical gamepad (controller)** connected to Machine 1 and recognized by Windows.

**Start Machine 2 first.** Machine 2 (FightingGameSimulator) is the TCP **server**, and the script is the **client**. The server is only listening while **Manual Control** is selected and active in the GUI. If you connect before Manual Control is active, the connection fails with a "connection refused" error.

1. On Machine 2, open FightingGameSimulator and select/start **Manual Control**.
2. On Machine 1, run one of:
    ```powershell
    python gui_control.py
    python tcp_control.py
    ```
3. Enter Machine 2's IP address (in the window for `gui_control.py`, or at the `TCP IP` prompt for `tcp_control.py`). The connection uses port **4527**, so make sure Machine 2's firewall allows it. To find Machine 2's IP, run `ipconfig` on Machine 2 and use its **IPv4 Address** (usually something like `192.168.x.x`).

> If you leave Manual Control or stop the server, the connection drops and you will need to reconnect after Manual Control is active again.

---

## Using the Bot

**Before you press Run:** after starting a mode, you have **5 seconds to click into the Injustice 2 window** so the game receives the bot's controller input.

**Training modes** (Genetic (Training), Q-Learning (Training)):
- Use Injustice 2 **practice mode** against a CPU Batman.
- Every match is reset with the SHARE button. A match also ends after 60 seconds, or after 15 seconds with no change in health.
- Progress autosaves every 10 matches, and both save files are written when you press STOP.

**Playing modes** (Brute Force, Genetic, Q-Learning):
- Never press SHARE and have no time limits, so they work in versus or practice mode and can be started mid-round.
- The bot acts whenever the fighters can act and both have health above 0. Between rounds, during intros and after KOs it waits ("Waiting until the fighters can act...").
- Genetic and Q-Learning play the saved model for the selected character.

**Console output:** one line per match/round (result, health, length, decision time, whiffs). Genetic training also prints one line per generation. Errors (game closed, memory unreadable for 10 seconds mid-round, SHARE didn't refill health while training, no saved model) are printed to the console and stop the run. **The GUI doesn't show these errors**, so keep the console visible.

**Saved models** (`algorithm/model/`):
- `<algorithm>_<character>.json` is the final save and `<algorithm>_<character>_ckpt.json` is the latest checkpoint (e.g., `genetic_batman.json`).
- Training resumes from the checkpoint (otherwise the final save, otherwise starts fresh). Playing loads the final save (otherwise the checkpoint).
- The format matches our Python training prototype, so Python-trained saves can be copied in.
- A save is refused if the bot's action list has changed since it was trained.

---

## Troubleshooting

### Running the program

**`python3XX.dll` was not found / the program won't start after building**

The bot embeds Python through pybind11, so `FightingGameSimulator.exe` needs the Python DLL. The DLL is named after your Python version: Python 3.13 uses `python313.dll`, Python 3.12 uses `python312.dll`, and so on. The build (windeployqt) only copies Qt's DLLs, not Python's. Either put your Python folder on PATH (see the next entry, or `launch.vs.json` for Visual Studio), or copy the DLL next to the exe by hand:

1. Find your Python install folder:
    ```powershell
    py -c "import sys; print(sys.base_prefix)"
    ```
    This is usually something like `C:\Users\<you>\AppData\Local\Programs\Python\Python313`.
2. Copy `python3XX.dll` from that folder into the folder that holds `FightingGameSimulator.exe` (e.g., `build\`). Use the DLL that matches the Python version CMake found during the build.

If you upgrade Python or switch versions later, copy the new DLL again.

**"Failed to import encodings module" at startup**

PYTHONHOME isn't set for the program. In Visual Studio, set it in `launch.vs.json`. From PowerShell, point the program at your Python install for that session, then run it (from the project root):
```powershell
$py = py -c "import sys; print(sys.base_prefix)"
$env:PYTHONHOME = $py
$env:PATH = "$py;$PWD\.dependencies\Qt\6.10.0\mingw_64\bin;$env:PATH"
.\build\FightingGameSimulator.exe
```
Don't set PYTHONHOME system-wide.

**"No module named vgamepad"**

vgamepad was installed into a different Python than the one the bot uses. `py -0p` lists your installs; install vgamepad with that exact `python.exe -m pip`.

**"Python was not found; run without arguments to install from the Microsoft Store"**

A Microsoft Store stub ran instead of the real Python. Turn off the app execution aliases (see [prerequisites](#1-install-prerequisites)) and call Python by its full path. pip run through the Store Python installs into a sandbox the bot never sees.

**"Failed to load Python script"**

The script path passed to the gamepad handler must be the folder (`algorithm/src/python`), not `.../controller.py`.

**Bot stops with "SHARE did not refill health"**

While training, make sure the game is in practice mode and the game window is focused. Playing modes never press SHARE.

**`gui_control.py` / `tcp_control.py` fails with "connection refused"**

Machine 2's TCP server only listens while **Manual Control** is active. Start Manual Control on Machine 2 first, then connect from Machine 1. Also make sure both machines are on the same LAN, the IP is Machine 2's IPv4 address from `ipconfig`, and Machine 2's firewall allows port 4527.

### Building

**The build ignores changes to `CMakeLists.txt` or fails after changing kits**

The build folder caches the CMake configuration. Delete the `build` folder (or `out/build` for Visual Studio, or use **Delete Cache and Reconfigure**) and build again.

**PowerShell build fails or picks the wrong compiler/generator**

If `build_windows.ps1` doesn't work, delete the `build` folder and try building by hand, putting the bundled MinGW compiler on PATH and naming the generator explicitly (from the project root):
```powershell
# Put the bundled MinGW compiler on PATH for this session
$env:PATH = "$PWD\.dependencies\Qt\Tools\mingw1310_64\bin;$env:PATH"

cmake -B build -G "MinGW Makefiles"
cmake --build build
```
If the project folder's path contains spaces, MinGW Makefiles can break; build with Ninja instead (see the terminal Ninja build in the Visual Studio method).

**"C++ compiler is not able to compile a simple test program" / build stops with a bare "Error 1"**

g++ can't find its DLLs because the MinGW `bin` folder isn't on PATH. Add it as shown in the entry above (or use the Visual Studio presets). If the project path has spaces, build with Ninja instead of MinGW Makefiles.

**"Could NOT find Python (missing: Python_EXECUTABLE ...)"**

CMake can't locate Python (the Python install manager doesn't register where CMake looks). Pass the paths yourself, either as `-D` options or in the preset's `cacheVariables`: `Python_EXECUTABLE`, `Python_INCLUDE_DIR`, `Python_LIBRARY` (e.g., `...\libs\python312.lib`) and `Python_ROOT_DIR`.

**Visual Studio: "Could NOT find Python (missing: Interpreter Development ...)" while the same preset works from a terminal**

Visual Studio passes Python environment variables to CMake that break the interpreter check. Set `"PYTHONHOME": ""` and `"PYTHONPATH": ""` in the preset's `environment` (already in the preset above), then Delete Cache and Reconfigure.

**"The detected version of Ninja (GNU Make 4.2.1) is less than ... required"**

`CMakeLists.txt` caches mingw32-make as the make program. Pass `-DCMAKE_MAKE_PROGRAM=<path to ninja.exe>` (Visual Studio does this itself).

**CMake uses cl.exe / "No rule to make target '/p:Configuration=Debug'"**

Wrong generator. Delete the build folder and configure again with `-G "MinGW Makefiles"` or `-G Ninja`.

**Visual Studio only shows "x64 Debug" (no MinGW Debug (Qt))**

`CMakePresets.json` is missing or not picked up. Add it and fully restart Visual Studio. Also check that Tools → Options → CMake → General isn't set to "Never use CMake Presets", and that the file wasn't saved as `.json.txt`.

**"Cannot find source file: .../algorithm/src/include/<file>.h" (but the file exists)**

Visual Studio's "add file to target" popup edited Qt's `.dependencies/Qt/6.10.0/mingw_64/lib/cmake/Qt6Core/Qt6CoreMacros.cmake` (around line 747). Restore that line to `add_executable("${target}" ${ARGN})` and reconfigure. Answer **No** to that popup in future; `CMakeLists.txt` picks up new files on its own.

**"target missing executable" on Run**

The build failed or the wrong startup item is selected. Check Output → CMake / Build.

**Hundreds of red errors in Qt headers**

These are IntelliSense warnings (E-codes), not compiler errors (G-codes). Set the Error List to "Build Only", and Delete Cache and Reconfigure after a successful configure.

---

## Future Work

**Priority: train across CPU difficulty levels and add wall distance to the state.** In our evaluations, Q-Learning's share of damage dealt dropped from 52% against the Hard CPU to 15% against Very Hard, and Q-Learning often got pinned against walls because its state has no way to know it is cornered.

**State and awareness**
- Add wall distance and stage information to the state.
- Finer distance buckets (e.g., an extra edge at 200 for heavy-attack range).
- Height difference as its own feature, not only "opponent airborne".
- Knockdown and wake-up timing in the state itself, not only as an attack gate.
- Exact per-move ranges instead of distance buckets (a likely cause of whiffs).

**Training**
- Train against multiple CPU difficulties to reduce overfitting to Hard.
- Tune the reward toward aggression. Training only on Hard may have made the bot defensive (heavy roll-escape and parry use).
- Add a juggle reward for keeping the opponent airborne in hitstun, kept well below the damage reward.
- Tune the whiff penalty (0.01) and the win/loss bonus (±1) using training logs.
- More Genetic generations and more matches per individual (fitness from 3 matches is noisy).
- More evaluation matches and multiple training seeds for statistical confidence.
- A decaying learning rate for Q-Learning, to meet its convergence conditions.
- Save and restore epsilon correctly when reloading a Q-Learning checkpoint.

**Move set and defense**
- Character power (Summon Bats, Release Bats, Bat Swarm); the data is already in the JSON.
- Meter burns, specials, supers and cancels (grapples, batarangs, slide kick, cancel windows).
- Stage interactions (memory already exposes whether a stage action is available).
- Better blocking of lows vs. overheads, better parry use, and predicting the next hit of a string.

**Scope and engineering**
- Other characters, starting with Bane (held-direction moves).
- Other NetherRealm games such as Mortal Kombat 11.
- Show algorithm errors in the GUI, not only the console.

---

## Generative AI Statement

The development of this repository involved the assistance of generative AI models (Gemini, Claude, and ChatGPT). AI was used as a support tool; all code and design decisions were reviewed, tested, and finalized by the team.

**Scope of assistance:**

- **Algorithm design guidance** — discussing approaches for the brute-force, genetic, and Q-learning algorithms, including state/feature selection, reward and fitness function design, and the move lookup table structure.
- **C++ algorithm implementation** — help writing the C++ code for the genetic and Q-learning algorithms (training loop, state and reward handling, saving and loading trained models) and the move map key/lookup code.
- **Memory reading** — Memory scanning was done by the team with Cheat Engine and our own C++ memory-scanning code. AI helped in three narrower ways:
  - It suggested reading large blocks of game memory directly into structs instead of reading values one at a time.
  - It helped us interpret an existing community IJ2 frame data project's mapping of the game's memory.
  - It suggested likely locations for values in memory dumps we exported to CSV. We then checked those addresses live ourselves.
- **C++ libraries** — understanding certain C++ libraries and functions used in the project.
- **Debugging** — help diagnosing runtime and build issues.
- **GUI** — basic GUI design, and `gui_control.py` (the windowed TCP client for Machine 1) was written with AI assistance.
- **Build and setup** — guidance on the `setup_windows.ps1` script, CMake dependency troubleshooting, and the Windows runner YAML file for CI.
- **Documentation** — formatting this README and writing concise commit messages.

The human authors remain fully responsible for all final decisions regarding the implementation, design, and execution of the algorithm.
