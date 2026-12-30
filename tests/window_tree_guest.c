#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    HWND w = CreateWindowExA(0, "STATIC", "", WS_OVERLAPPEDWINDOW, 10, 10, 300, 200, NULL, NULL, NULL, NULL);
    HWND a = CreateWindowExA(0, "BUTTON", "A", WS_CHILD | WS_VISIBLE, 5, 6, 40, 20, w, NULL, NULL, NULL);
    HWND b = CreateWindowExA(0, "BUTTON", "B", WS_CHILD | WS_VISIBLE, 5, 36, 40, 20, w, NULL, NULL, NULL);
    static WINDOWPLACEMENT p = {sizeof(WINDOWPLACEMENT)};
    POINT z = {1, 1};
    if (!w || !a || !b || GetWindow(w, GW_CHILD) != a || GetWindow(a, GW_HWNDNEXT) != b) ExitProcess(1);
    if (!IsChild(w, a) || IsChild(a, w) || IsChild(w, w) || GetWindow(b, GW_HWNDPREV) != a) ExitProcess(2);
    if (!GetWindowPlacement(w, &p) || p.rcNormalPosition.right - p.rcNormalPosition.left != 300) ExitProcess(3);
    MapWindowPoints(a, w, &z, 1);
    if (z.x != 6 || z.y != 7) ExitProcess(4);
    MapWindowPoints(w, a, &z, 1);
    if (z.x != 1 || z.y != 1 || SetParent(a, NULL) != w || IsChild(w, a)) ExitProcess(5);
    SetParent(a, b);
    if (!IsChild(w, a) || !IsChild(b, a) || GetParent(a) != b) ExitProcess(6);
    p.showCmd = SW_SHOWNORMAL;
    p.rcNormalPosition.right += 30;
    if (!SetWindowPlacement(w, &p) || !GetWindowPlacement(w, &p) || p.rcNormalPosition.right - p.rcNormalPosition.left != 330)
        ExitProcess(7);
    if (SetParent(b, a) || GetParent(b) != w) ExitProcess(8);
    p.showCmd = SW_SHOWMAXIMIZED;
    if (!SetWindowPlacement(w, &p) || !IsZoomed(w)) ExitProcess(9);
    z.x = z.y = 0;
    if (!ScrollWindow(w, 7, -1, NULL, NULL)) ExitProcess(10);
    MapWindowPoints(b, w, &z, 1);
    if (z.x != 12 || z.y != 35) ExitProcess(11);
    DestroyWindow(w);
    ExitProcess(0);
}
