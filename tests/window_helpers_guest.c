#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    char text[50];
    WCHAR wide[50];
    HWND owner = CreateWindowExA(0, "STATIC", "", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, NULL, NULL, NULL, NULL);
    HWND edit = CreateWindowExA(0, "EDIT", "one", WS_CHILD | ES_MULTILINE, 0, 0, 90, 90, owner, NULL, NULL, NULL);
    HWND combo = CreateWindowExA(0, "COMBOBOX", "", WS_CHILD | CBS_DROPDOWNLIST, 0, 0, 90, 90, owner, NULL, NULL, NULL);
    RECT r = {0, 0, 100, 100}, m = {0, 0, 100, 100}, plain = {0, 0, 100, 100};
    HMENU menu = CreateMenu();
    if (!owner || !edit || !combo || !menu) ExitProcess(1);
    if (SendMessageA(edit, EM_GETLINECOUNT, 0, 0) != 1) ExitProcess(2);
    if (!SetWindowTextA(edit, "one\r\ntwo\r\n") || SendMessageW(edit, EM_GETLINECOUNT, 0, 0) != 3) ExitProcess(3);
    if (SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)"item") != 0 ||
        SendMessageA(combo, CB_SETCURSEL, 0, 0) != 0) ExitProcess(4);
    if (GetWindowTextA(combo, text, 50) != 4 || lstrcmpA(text, "item")) ExitProcess(5);
    if (GetWindowTextW(combo, wide, 50) != 4 || lstrcmpW(wide, L"item")) ExitProcess(6);
    if (!AppendMenuA(menu, MF_STRING, 42, "it") || GetMenuStringA(menu, 0, text, 50, MF_BYPOSITION) != 2 ||
        lstrcmpA(text, "it")) ExitProcess(7);
    if (GetMenuStringW(menu, 42, wide, 2, MF_BYCOMMAND) != 1 || wide[0] != 'i' || wide[1]) ExitProcess(8);
    if (GetMenuStringW(menu, 42, NULL, 0, MF_BYCOMMAND) != 2) ExitProcess(9);
    if (!AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE) || r.left != -8 || r.top != -31 ||
        r.right != 108 || r.bottom != 108) ExitProcess(10);
    if (!AdjustWindowRectEx(&m, WS_OVERLAPPEDWINDOW, TRUE, WS_EX_CLIENTEDGE) ||
        m.left != -10 || m.top != -52 || m.right != 110 || m.bottom != 110) ExitProcess(11);
    if (!AdjustWindowRectEx(&plain, WS_POPUP, FALSE, 0) || plain.left || plain.top ||
        plain.right != 100 || plain.bottom != 100) ExitProcess(12);
    if (!AdjustWindowRectEx(&plain, WS_OVERLAPPEDWINDOW, FALSE, 0) || plain.left != r.left ||
        plain.top != r.top || plain.right != r.right || plain.bottom != r.bottom) ExitProcess(13);
    if (!SetWindowTextA(edit, "") || SendMessageA(edit, EM_GETLINECOUNT, 0, 0) != 1) ExitProcess(14);
    if (SendMessageA(combo, CB_RESETCONTENT, 0, 0) != 0 || GetWindowTextLengthA(combo)) ExitProcess(15);
    if (SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)L"bird") != 0 ||
        SendMessageW(combo, CB_SETCURSEL, 0, 0) != 0) ExitProcess(16);
    if (GetWindowTextA(combo, text, 50) != 4 || lstrcmpA(text, "bird") ||
        GetWindowTextW(combo, wide, 50) != 4 || lstrcmpW(wide, L"bird")) ExitProcess(17);
    if (SendMessageW(combo, CB_GETLBTEXT, 0, (LPARAM)wide) != 4 || lstrcmpW(wide, L"bird") ||
        SendMessageW(combo, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)L"bird") != 0) ExitProcess(18);
    combo = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | CBS_DROPDOWNLIST, 0, 0, 90, 90, owner, NULL, NULL, NULL);
    if (!combo || SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)L"fish") != 0 ||
        SendMessageA(combo, CB_INSERTSTRING, 0, (LPARAM)"cat") != 0 ||
        SendMessageA(combo, CB_SETCURSEL, 0, 0) != 0) ExitProcess(19);
    if (GetWindowTextW(combo, wide, 50) != 3 || lstrcmpW(wide, L"cat") ||
        SendMessageA(combo, CB_GETLBTEXT, 1, (LPARAM)text) != 4 || lstrcmpA(text, "fish") ||
        SendMessageA(combo, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)"fish") != 1) ExitProcess(20);
    DestroyMenu(menu);
    DestroyWindow(owner);
    ExitProcess(0);
}
