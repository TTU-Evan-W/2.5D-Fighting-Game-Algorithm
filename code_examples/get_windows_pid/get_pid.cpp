#include <windows.h>
#include <iostream>
#include <vector>
#include <string>

// Callback function executed for every top-level window found
BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam) {
    // Filter 1: Skip windows that are hidden or invisible
    if (!IsWindowVisible(hwnd)) {
        return TRUE;
    }

    // Filter 2: Skip windows without titles
    int length = GetWindowTextLengthW(hwnd);
    if (length == 0) {
        return TRUE;
    }

    // Filter 3: Prevent capturing sub-panes/child controls 
    HWND owner = GetWindow(hwnd, GW_OWNER);
    if (owner != NULL) {
        return TRUE;
    }

    // Retrieve the window title text
    std::vector<wchar_t> title(length + 1);
    GetWindowTextW(hwnd, title.data(), length + 1);
    std::wstring windowTitle(title.data());

    // Filter 4: Ignore the Windows Desktop shell itself
    if (windowTitle == L"Program Manager" || windowTitle == L"Start") {
        return TRUE;
    }

    // Optional: Get the Process ID linked to this specific window
    DWORD processId;
    GetWindowThreadProcessId(hwnd, &processId);

    // Print the valid open application window
    std::wcout << L"Window: " << windowTitle << L" (PID: " << processId << L")\n";

    return TRUE; // Continue enumerating windows
}

int main() {
    std::wcout << L"Listing all active application windows:\n";
    
    // Start the enumeration loop
    EnumWindows(EnumWindowsProc, 0);

    return 0;
}
