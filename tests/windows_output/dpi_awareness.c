/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <stdio.h>
typedef HANDLE C;
#define P(r, n, a)                                                                                                               \
    typedef r(WINAPI *T##n) a;                                                                                                   \
    static T##n p##n
P(C, GetThreadDpiAwarenessContext, (void));
P(C, SetThreadDpiAwarenessContext, (C));
P(C, GetWindowDpiAwarenessContext, (HWND));
P(int, GetAwarenessFromDpiAwarenessContext, (C));
P(BOOL, AreDpiAwarenessContextsEqual, (C, C));
P(BOOL, IsValidDpiAwarenessContext, (C));
P(UINT, GetDpiForWindow, (HWND));
P(UINT, GetDpiForSystem, (void));
P(UINT, GetDpiFromDpiAwarenessContext, (C));
P(BOOL, SetProcessDpiAwarenessContext, (C));
P(BOOL, IsProcessDPIAware, (void));
P(BOOL, SetProcessDPIAware, (void));
#undef GetWindowDpiAwarenessContext
#define H(n) ((C)(INT_PTR)(n))
static void name(const char *t, C c) {
    printf("%s %llx aw %d dpi %u valid %d eq", t, (unsigned long long)(size_t)c, pGetAwarenessFromDpiAwarenessContext(c),
           pGetDpiFromDpiAwarenessContext(c), pIsValidDpiAwarenessContext(c));
    for (int i = -1; i >= -6; --i)
        printf(" %d", pAreDpiAwarenessContextsEqual(c, H(i)));
    puts("");
}
int main(int n, char **v) {
    SetErrorMode(0x8007);
    HMODULE u = GetModuleHandleA("user32.dll");
#define G(f)                                                                                                                     \
    p##f = (T##f)GetProcAddress(u, #f);                                                                                          \
    if (!p##f)                                                                                                                   \
    printf("no " #f "\n")
    CreateWindowExA(0, "none", "", 0, 0, 0, 0, 0, 0, 0, 0, 0);
    G(GetThreadDpiAwarenessContext);
    G(SetThreadDpiAwarenessContext);
    G(GetWindowDpiAwarenessContext);
    G(GetAwarenessFromDpiAwarenessContext);
    G(AreDpiAwarenessContextsEqual);
    G(IsValidDpiAwarenessContext);
    G(GetDpiForWindow);
    G(GetDpiForSystem);
    G(GetDpiFromDpiAwarenessContext);
    G(SetProcessDpiAwarenessContext);
    G(IsProcessDPIAware);
    G(SetProcessDPIAware);
    int r;
    DWORD e;
    printf("aware %d\n", pIsProcessDPIAware());
    name("thread", pGetThreadDpiAwarenessContext());
    HWND w = CreateWindowA("STATIC", "x", 0, 0, 0, 9, 9, 0, 0, 0, 0);
    name("window", pGetWindowDpiAwarenessContext(w));
    printf("dpi %u %u %u\n", pGetDpiForWindow(w), pGetDpiForWindow(0), pGetDpiForSystem());
    SetLastError(7);
    C c = pGetWindowDpiAwarenessContext(0);
    e = GetLastError();
    printf("null window %llx %lu\n", (unsigned long long)(size_t)c, e);
    for (int i = 0; i >= -7; --i)
        name("pseudo", H(i));
    for (int i = -1; i >= -6; --i) {
        SetLastError(7);
        C o = pSetThreadDpiAwarenessContext(H(i));
        e = GetLastError();
        printf("set %d old %llx %lu\n", i, (unsigned long long)(size_t)o, e);
        name(" now", pGetThreadDpiAwarenessContext());
        HWND x = CreateWindowA("STATIC", "x", 0, 0, 0, 9, 9, 0, 0, 0, 0);
        name(" win", pGetWindowDpiAwarenessContext(x));
        printf(" %u %u aware %d\n", pGetDpiForWindow(x), pGetDpiForSystem(), pIsProcessDPIAware());
    }
    name("old window", pGetWindowDpiAwarenessContext(w));
    name("raw", H(0x1234));
    SetLastError(7);
    r = pSetProcessDpiAwarenessContext(H(-4));
    e = GetLastError();
    printf("process %d %lu\n", r, e);
    SetLastError(7);
    r = pSetProcessDpiAwarenessContext(H(-2));
    e = GetLastError();
    printf("process again %d %lu\n", r, e);
    printf("aware %d %d\n", pIsProcessDPIAware(), pSetProcessDPIAware());
    return 0;
}
