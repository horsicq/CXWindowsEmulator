#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    char text[20];
    WCHAR wide[20];
    BOOL valid;
    HWND w = CreateWindowExA(0, "STATIC", "", WS_OVERLAPPEDWINDOW, 0, 0, 300, 200, NULL, NULL, NULL, NULL);
    HWND e = CreateWindowExA(0, "EDIT", "", WS_CHILD, 0, 0, 40, 20, w, (HMENU)4, NULL, NULL);
    if (!w || !e || !SetDlgItemInt(w, 4, (UINT)-12, TRUE)) ExitProcess(1);
    if (GetDlgItemTextA(w, 4, text, 20) != 3 || lstrcmpA(text, "-12") ||
        (int)GetDlgItemInt(w, 4, &valid, TRUE) != -12 || !valid) ExitProcess(2);
    if (!SetDlgItemInt(w, 4, ~0u, FALSE) || GetDlgItemTextW(w, 4, wide, 20) != 10 || lstrcmpW(wide, L"4294967295"))
        ExitProcess(3);
    if (MapVirtualKeyA('A', MAPVK_VK_TO_VSC) != 30 || MapVirtualKeyW(30, MAPVK_VSC_TO_VK) != 'A' ||
        MapVirtualKeyA('Z', MAPVK_VK_TO_CHAR) != 'Z') ExitProcess(4);
    if (!GetKeyboardLayout(0) || GetKeyboardLayout(0) != GetKeyboardLayout(GetCurrentThreadId())) ExitProcess(5);
    if (MapVirtualKeyExA(VK_RCONTROL, 4, GetKeyboardLayout(0)) != 0xe01d ||
        MapVirtualKeyW(0xe01d, MAPVK_VSC_TO_VK_EX) != VK_RCONTROL ||
        MapVirtualKeyA(0x2a, MAPVK_VSC_TO_VK) != VK_SHIFT) ExitProcess(6);
    DestroyWindow(w);
    ExitProcess(0);
}
