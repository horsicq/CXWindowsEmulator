#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    static MENUITEMINFOW info;
    WCHAR text[32];
    HMENU bar = CreateMenu(), file = CreatePopupMenu();
    if (!bar || !file || !AppendMenuA(file, 0, 5, "Open") || !InsertMenuA(file, 0, MF_BYPOSITION, 6, "New"))
        ExitProcess(1);
    if (!AppendMenuA(bar, MF_POPUP, (UINT_PTR)file, "&File") || GetSubMenu(bar, 0) != file) ExitProcess(2);
    if (GetMenuItemCount(file) != 2 || GetMenuItemID(file, 0) != 6 || GetMenuItemID(bar, 0) != (UINT)-1)
        ExitProcess(3);
    if (CheckMenuItem(file, 5, MF_CHECKED) || EnableMenuItem(file, 5, MF_GRAYED) ||
        GetMenuState(file, 5, MF_BYCOMMAND) != 9) ExitProcess(4);
    if (!ModifyMenuA(file, 5, 0, 7, "Save") || !DeleteMenu(file, 7, MF_BYCOMMAND) || GetMenuItemCount(file) != 1)
        ExitProcess(5);
    if (!InsertMenuW(file, (UINT)-1, MF_BYPOSITION, 8, L"Close") || !ModifyMenuW(file, 1, MF_BYPOSITION, 9, L"Exit") ||
        GetMenuStringW(bar, 9, text, 32, MF_BYCOMMAND) != 4 || lstrcmpW(text, L"Exit")) ExitProcess(6);
    info.cbSize = sizeof(info);
    info.fMask = MIIM_ID | MIIM_STATE | MIIM_STRING;
    info.fState = MFS_CHECKED;
    info.wID = 10;
    info.dwTypeData = L"Options";
    if (!InsertMenuItemW(file, 1, TRUE, &info) || GetMenuItemID(file, 1) != 10 ||
        GetMenuState(file, 1, MF_BYPOSITION) != MF_CHECKED) ExitProcess(7);
    if (!RemoveMenu(bar, 0, MF_BYPOSITION) || GetMenuItemCount(bar) != 0 || GetMenuItemCount(file) != 3)
        ExitProcess(8);
    if (!AppendMenuA(bar, MF_POPUP, (UINT_PTR)file, "Again") || AppendMenuA(file, MF_POPUP, (UINT_PTR)bar, "Cycle") ||
        !DeleteMenu(bar, 0, MF_BYPOSITION) || IsMenu(file)) ExitProcess(9);
    DestroyMenu(bar);
    {
        HWND w = CreateWindowExA(0, "STATIC", "", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, NULL, NULL, NULL, NULL);
        HMENU system = GetSystemMenu(w, FALSE);
        if (!system || !DeleteMenu(system, SC_CLOSE, MF_BYCOMMAND) || GetSystemMenu(w, FALSE) != system ||
            !DrawMenuBar(w) || GetSystemMenu(w, TRUE) || IsMenu(system)) ExitProcess(10);
        DestroyWindow(w);
    }
    ExitProcess(0);
}
