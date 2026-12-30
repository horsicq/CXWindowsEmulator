#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static LRESULT CALLBACK frame(HWND w, UINT m, WPARAM a, LPARAM b)
{
    return DefFrameProcA(w, NULL, m, a, b);
}

void entry(void)
{
    static WNDCLASSA f;
    static CLIENTCREATESTRUCT cc;
    HWND w, client, child, second;
    f.lpfnWndProc = frame;
    f.lpszClassName = "frame";
    if (!RegisterClassA(&f)) ExitProcess(1);
    f.lpfnWndProc = DefMDIChildProcA;
    f.lpszClassName = "child";
    if (!RegisterClassA(&f)) ExitProcess(2);
    w = CreateWindowExA(0, "frame", "t", WS_OVERLAPPEDWINDOW, 0, 0, 300, 200, NULL, NULL, NULL, NULL);
    if (!w) ExitProcess(3);
    cc.idFirstChild = 100;
    client = CreateWindowExA(0, "MDICLIENT", NULL, WS_CHILD | WS_VISIBLE, 0, 0, 200, 100, w, NULL, NULL, &cc);
    if (!client) ExitProcess(4);
    child = CreateMDIWindowA("child", "c", 0, 0, 0, 50, 50, client, NULL, 0);
    if (!child || GetParent(child) != client) ExitProcess(5);
    if ((HWND)SendMessageA(client, WM_MDIGETACTIVE, 0, 0) != child) ExitProcess(6);
    second = CreateMDIWindowA("child", "two", 0, 40, 0, 50, 50, client, NULL, 0);
    if (!second || (HWND)SendMessageA(client, WM_MDIGETACTIVE, 0, 0) != second) ExitProcess(7);
    SendMessageA(client, WM_MDIACTIVATE, (WPARAM)child, 0);
    if ((HWND)SendMessageA(client, WM_MDIGETACTIVE, 0, 0) != child) ExitProcess(8);
    {
        static MDICREATESTRUCTA create;
        BOOL maximized = FALSE;
        HWND third;
        create.szClass = "child";
        create.szTitle = "three";
        create.cx = 50;
        create.cy = 50;
        third = (HWND)SendMessageA(client, WM_MDICREATE, 0, (LPARAM)&create);
        if (!third || (HWND)SendMessageA(client, WM_MDIGETACTIVE, 0, 0) != third) ExitProcess(9);
        SendMessageA(client, WM_MDIMAXIMIZE, (WPARAM)third, 0);
        if ((HWND)SendMessageA(client, WM_MDIGETACTIVE, 0, (LPARAM)&maximized) != third || !maximized) ExitProcess(10);
        SendMessageA(client, WM_MDIDESTROY, (WPARAM)third, 0);
        if (IsWindow(third) || (HWND)SendMessageA(client, WM_MDIGETACTIVE, 0, 0) == third) ExitProcess(11);
    }
    DestroyWindow(w);
    ExitProcess(0);
}
