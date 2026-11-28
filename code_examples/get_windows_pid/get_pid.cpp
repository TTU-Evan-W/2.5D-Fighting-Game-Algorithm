#include <windows.h>
#include <tlhelp32.h>
#include <iostream>
#include <string>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

struct GameProcess {
    std::wstring name;
    std::wstring executable;
    DWORD pid = 0;
};

int main() {

    // Games to search for
    std::vector<GameProcess> games = {
        { L"Injustice 2", L"Injustice2.exe" },
        { L"Mortal Kombat 11", L"MK11.exe" }
    };

    // Create a snapshot of all running processes
    HANDLE snapshot = CreateToolhelp32Snapshot(
        TH32CS_SNAPPROCESS, 0
    );

    if (snapshot == INVALID_HANDLE_VALUE) {
        std::wcerr << L"Failed to create process snapshot.\n";
        return 1;
    }

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(PROCESSENTRY32W);

    // Enumerate all processes
    if (Process32FirstW(snapshot, &entry)) {

        do {
            for (auto& game : games) {

                if (_wcsicmp(
                    entry.szExeFile,
                    game.executable.c_str()
                ) == 0) {

                    game.pid = entry.th32ProcessID;
                }
            }

        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);

    // Display results
    std::wcout << L"Game Process Search Results:\n\n";

    for (const auto& game : games) {

        std::wcout << game.name << L": ";

        if (game.pid != 0) {
            std::wcout << L"RUNNING (PID: "
                       << game.pid << L")\n";
        }
        else {
            std::wcout << L"NOT RUNNING\n";
        }
    }

    return 0;
}
