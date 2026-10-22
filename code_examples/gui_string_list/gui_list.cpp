
#include <windows.h>
#include <string>

#define ID_LISTBOX  1001
#define ID_SELECT   1002

HWND hListBox;
HWND hSelectButton;

// Handle window messages
LRESULT CALLBACK WindowProc(
    HWND hwnd,
    UINT uMsg,
    WPARAM wParam,
    LPARAM lParam)
{
    switch (uMsg)
    {
        case WM_CREATE:
        {
            // Create the list box
            hListBox = CreateWindowExW(
                WS_EX_CLIENTEDGE,
                L"LISTBOX",
                nullptr,
                WS_CHILD | WS_VISIBLE |
                LBS_NOTIFY | WS_VSCROLL |
                LBS_STANDARD,
                20, 20, 260, 150,
                hwnd,
                (HMENU)ID_LISTBOX,
                GetModuleHandleW(nullptr),
                nullptr
            );

            // Add strings to the list
            SendMessageW(hListBox, LB_ADDSTRING, 0,
                         (LPARAM)L"Option One");
            SendMessageW(hListBox, LB_ADDSTRING, 0,
                         (LPARAM)L"Option Two");
            SendMessageW(hListBox, LB_ADDSTRING, 0,
                         (LPARAM)L"Option Three");
            SendMessageW(hListBox, LB_ADDSTRING, 0,
                         (LPARAM)L"Option Four");

            // Create the Select button
            hSelectButton = CreateWindowExW(
                0,
                L"BUTTON",
                L"Select",
                WS_CHILD | WS_VISIBLE |
                WS_TABSTOP | BS_PUSHBUTTON,
                20, 185, 100, 30,
                hwnd,
                (HMENU)ID_SELECT,
                GetModuleHandleW(nullptr),
                nullptr
            );

            return 0;
        }

        case WM_COMMAND:
        {
            if (LOWORD(wParam) == ID_SELECT &&
                HIWORD(wParam) == BN_CLICKED)
            {
                // Get the selected list index
                int index = (int)SendMessageW(
                    hListBox, LB_GETCURSEL, 0, 0
                );

                if (index == LB_ERR)
                {
                    MessageBoxW(
                        hwnd,
                        L"Please select an item first.",
                        L"No Selection",
                        MB_OK | MB_ICONWARNING
                    );
                    return 0;
                }

                // Retrieve the selected string
                wchar_t text[256] = {};

                SendMessageW(
                    hListBox,
                    LB_GETTEXT,
                    index,
                    (LPARAM)text
                );

                // Display the selected string
                MessageBoxW(
                    hwnd,
                    (std::wstring(L"You selected: ") + text).c_str(),
                    L"Selection",
                    MB_OK | MB_ICONINFORMATION
                );
            }

            return 0;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE,
    LPSTR,
    int nCmdShow)
{
    const wchar_t CLASS_NAME[] = L"MyWin32Window";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    if (!RegisterClassW(&wc))
        return 1;

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"Win32 String Selector",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        330, 280,
        nullptr,
        nullptr,
        hInstance,
        nullptr
    );

    if (!hwnd)
        return 1;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // Standard Windows message loop
    MSG msg = {};

    while (GetMessageW(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return (int)msg.wParam;
}
