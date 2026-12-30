#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    HWND parent = CreateWindowExA(0, "STATIC", "", WS_OVERLAPPEDWINDOW, 0, 0, 300, 200, NULL, NULL, NULL, NULL);
    HWND e = CreateWindowExA(0, "EDIT", "one\r\ntwo\r\nthree", WS_CHILD | ES_MULTILINE, 0, 0, 90, 50, parent, NULL, NULL, NULL);
    if (!parent || !e || SendMessageA(e, EM_GETLINECOUNT, 0, 0) != 3) ExitProcess(1);
    if (SendMessageA(e, EM_LINEFROMCHAR, 6, 0) != 1 || SendMessageA(e, EM_LINEINDEX, 2, 0) != 10) ExitProcess(2);
    if (SendMessageW(e, EM_LINEFROMCHAR, 4, 0) != 0 || SendMessageW(e, EM_LINEFROMCHAR, 5, 0) != 1 ||
        SendMessageW(e, EM_LINEINDEX, 3, 0) != -1) ExitProcess(3);
    SendMessageA(e, EM_SETSEL, 7, 7);
    if (SendMessageA(e, EM_LINEFROMCHAR, (WPARAM)-1, 0) != 1 || SendMessageW(e, EM_LINEINDEX, (WPARAM)-1, 0) != 5)
        ExitProcess(4);
    if (!SetWindowTextW(e, L"A\r\n\r\nB\r\n") || SendMessageW(e, EM_LINEINDEX, 3, 0) != 8 ||
        SendMessageA(e, EM_LINEFROMCHAR, 8, 0) != 3 || SendMessageA(e, EM_LINEINDEX, 1, 0) != 3) ExitProcess(5);
    if (!SetWindowTextA(e, "") || SendMessageA(e, EM_LINEFROMCHAR, 0, 0) || SendMessageA(e, EM_LINEINDEX, 0, 0) ||
        SendMessageA(e, EM_LINEINDEX, 1, 0) != -1) ExitProcess(6);
    DestroyWindow(parent);
    ExitProcess(0);
}
