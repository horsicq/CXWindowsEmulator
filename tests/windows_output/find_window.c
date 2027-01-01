/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <stdio.h>
static DWORD error;
static const char *nm(HWND h) {
    static char b[4][64];
    static int i;
    i = (i + 1) & 3;
    if (!h)
        return "null";
    b[i][0] = 0;
    GetWindowTextA(h, b[i], 64);
    return b[i];
}
#define S(e) (SetLastError(77), r = (e), error = GetLastError(), printf("%s: %s %lu\n", #e, nm(r), error))
int main(void) {
    HWND r, p, a, b, c, d, g;
    SetErrorMode(0x8007);
    p = CreateWindowExA(0, "STATIC", "parent", WS_OVERLAPPEDWINDOW, 0, 0, 200, 200, 0, 0, 0, 0);
    a = CreateWindowExA(0, "BUTTON", "one", WS_CHILD, 0, 0, 10, 10, p, (HMENU)1, 0, 0);
    b = CreateWindowExA(0, "EDIT", "two", WS_CHILD, 0, 0, 10, 10, p, (HMENU)2, 0, 0);
    c = CreateWindowExA(0, "BUTTON", "three", WS_CHILD, 0, 0, 10, 10, p, (HMENU)3, 0, 0);
    d = CreateWindowExA(0, "BUTTON", "one", WS_CHILD, 0, 0, 10, 10, p, (HMENU)4, 0, 0);
    g = CreateWindowExA(0, "BUTTON", "grand", WS_CHILD, 0, 0, 10, 10, a, (HMENU)5, 0, 0);
    S(FindWindowExA(p, 0, 0, 0));
    S(FindWindowExA(p, a, 0, 0));
    S(FindWindowExA(p, 0, "button", 0));
    S(FindWindowExA(p, a, "Button", 0));
    S(FindWindowExW(p, c, L"BUTTON", 0));
    S(FindWindowExA(p, d, 0, 0));
    S(FindWindowExA(p, 0, 0, "ONE"));
    S(FindWindowExA(p, a, 0, "one"));
    printf("%d\n", FindWindowExA(p, a, 0, "one") == d);
    S(FindWindowExA(p, 0, "EDIT", "one"));
    S(FindWindowExA(p, 0, 0, "grand"));
    S(FindWindowExA(a, 0, 0, 0));
    S(FindWindowExA(p, g, 0, 0));
    S(FindWindowExA(p, p, 0, 0));
    S(FindWindowExA((HWND)0x1234568, 0, 0, 0));
    S(FindWindowExA(p, (HWND)0x1234568, 0, 0));
    S(FindWindowExA(0, 0, "STATIC", "parent"));
    S(FindWindowExA(GetDesktopWindow(), 0, "STATIC", "parent"));
    S(FindWindowExA(0, 0, 0, "two"));
    S(FindWindowExA(p, 0, "nosuchclass", 0));
    S(FindWindowExA(p, 0, 0, ""));
    return 0;
}
