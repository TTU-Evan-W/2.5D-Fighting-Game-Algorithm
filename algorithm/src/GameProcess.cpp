
#include "include/GameProcess.h"
#include <tlhelp32.h>

DWORD GameProcess::FindPID(Game game) {

    std::wstring executable;

    // Determine executable name
    switch (game) {

        case Game::INJUSTICE_2:
            executable = L"Injustice2.exe";
            break;

        case Game::MORTAL_KOMBAT_11:
            executable = L"MK11.exe";
            break;

        default:
            return 0;
    }

    // Create process snapshot
    HANDLE snapshot = CreateToolhelp32Snapshot(
        TH32CS_SNAPPROCESS, 0
    );

    if (snapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(PROCESSENTRY32W);

    DWORD pid = 0;

    // Search processes
    if (Process32FirstW(snapshot, &entry)) {

        do {

            if (_wcsicmp(
                entry.szExeFile,
                executable.c_str()
            ) == 0) {

                pid = entry.th32ProcessID;
                break;
            }

        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);

    return pid;
}
