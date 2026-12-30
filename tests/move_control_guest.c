#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static volatile DWORD command;
static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM w, LPARAM l)
{
    if (message == WM_COMMAND) { command = (DWORD)w; return 0; }
    return DefWindowProcA(hwnd, message, w, l);
}

void entry(void)
{
    static ACCEL keys[] = {{FVIRTKEY, 'A', 5}, {FVIRTKEY | FCONTROL, 'B', 7}};
    static ACCEL copy[2];
    static WNDCLASSA wc;
    RECT r;
    DWORD_PTR value = 99;
    HACCEL table;
    HWND w, e;
    wc.lpfnWndProc = window_proc;
    wc.lpszClassName = "q";
    RegisterClassA(&wc);
    w = CreateWindowExA(0, "q", "", WS_OVERLAPPEDWINDOW, 0, 0, 300, 200, NULL, NULL, NULL, NULL);
    e = CreateWindowExA(0, "BUTTON", "abc", WS_CHILD, 0, 0, 90, 50, w, NULL, NULL, NULL);
    if (!w || !e || !MoveWindow(e, 5, 6, 70, 80, FALSE) || !GetClientRect(e, &r) || r.right != 70 || r.bottom != 80)
        ExitProcess(1);
    if (!SendMessageTimeoutA(w, WM_NULL, 0, 0, SMTO_NORMAL, 100, &value) || value) ExitProcess(2);
    if (!SendMessageTimeoutW(e, WM_GETTEXTLENGTH, 0, 0, SMTO_NORMAL, 100, &value) || value != 3) ExitProcess(3);
    table = CreateAcceleratorTableA(keys, 2);
    if (!table || CopyAcceleratorTableA(table, NULL, 0) != 2 || CopyAcceleratorTableW(table, copy, 2) != 2 ||
        copy[0].key != 'A' || copy[1].cmd != 7 || copy[1].fVirt != (FCONTROL | FVIRTKEY)) ExitProcess(4);
    {
        static MSG msg;
        msg.hwnd = w;
        msg.message = WM_KEYDOWN;
        msg.wParam = 'A';
        if (!TranslateAcceleratorA(w, table, &msg) || command != 0x10005) ExitProcess(5);
        msg.wParam = 'B';
        if (TranslateAcceleratorW(w, table, &msg)) ExitProcess(6);
    }
    if (!DestroyAcceleratorTable(table)) ExitProcess(7);
    DestroyWindow(w);
    ExitProcess(0);
}
