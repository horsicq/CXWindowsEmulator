#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "resource_dialog_ids.h"

enum { MODAL_INIT = 0x1357, MODELESS_INIT = 0x2468, APPLIED = 21, TYPED_ADA = 22, FINISHED = 27, IDC_STATUS = 2001 };

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_CREATE && ((const CREATESTRUCTW *)lparam)->lpCreateParams != (void *)0x3579) ExitProcess(71);
    return DefWindowProcW(window, message, wparam, lparam);
}

static INT_PTR CALLBACK modal_proc(HWND dialog, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_INITDIALOG) {
        if (lparam != MODAL_INIT ||
            !SetDlgItemTextW(dialog, IDC_RESOURCE_PROMPT, L"Enter a name, then select Apply."))
            ExitProcess(61);
        return TRUE;
    }
    if (message == WM_COMMAND && LOWORD(wparam) == IDOK) {
        char name[16];
        UINT size = GetDlgItemTextA(dialog, IDC_RESOURCE_INPUT, name, sizeof(name));
        int is_ada = size == 3 && name[0] == 'A' && name[1] == 'd' && name[2] == 'a';
        EndDialog(dialog, is_ada ? TYPED_ADA : APPLIED);
        return TRUE;
    }
    if (message == WM_CLOSE || (message == WM_COMMAND && LOWORD(wparam) == IDCANCEL)) {
        EndDialog(dialog, IDCANCEL);
        return TRUE;
    }
    return FALSE;
}

static INT_PTR CALLBACK modeless_proc(HWND dialog, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_INITDIALOG) {
        if (lparam != MODELESS_INIT) ExitProcess(62);
        return TRUE;
    }
    if (message == WM_CLOSE || (message == WM_COMMAND && LOWORD(wparam) == IDOK)) {
        if (!DestroyWindow(dialog)) ExitProcess(63);
        PostQuitMessage(FINISHED);
        return TRUE;
    }
    return FALSE;
}

void entry(void)
{
    HINSTANCE module = GetModuleHandleA(NULL);
    if (!module) ExitProcess(64);
    if (CreateDialogParamW(module, L"NO_SUCH_DIALOG", NULL, modeless_proc, 0) || GetLastError() != ERROR_RESOURCE_NAME_NOT_FOUND)
        ExitProcess(65);
    if (DialogBoxParamA(module, "NO_SUCH_DIALOG", NULL, modal_proc, 0) != -1 || GetLastError() != ERROR_RESOURCE_NAME_NOT_FOUND)
        ExitProcess(66);

    WNDCLASSEXW window_class = {sizeof(window_class), 0, window_proc, 0, 0, module,
                                NULL, NULL, NULL, NULL, L"CXResourceTestWindow", NULL};
    if (!RegisterClassExW(&window_class)) ExitProcess(72);
    HWND window = CreateWindowExW(0, L"CXResourceTestWindow", L"Resource test window", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                  40, 35, 560, 390, NULL, NULL, module, (void *)0x3579);
    if (!window) ExitProcess(73);
    if (!CreateWindowExA(0, "STATIC", "Created with CreateWindowEx", WS_CHILD | WS_VISIBLE,
                         24, 270, 245, 24, window, (HMENU)(INT_PTR)IDC_STATUS, module, NULL)) ExitProcess(75);

    INT_PTR selected = DialogBoxParamW(module, MAKEINTRESOURCEW(IDD_RESOURCE_MODAL), window, modal_proc, MODAL_INIT);
    if (selected == IDCANCEL) ExitProcess(IDCANCEL);
    if (selected != APPLIED && selected != TYPED_ADA) ExitProcess(67);
    HWND dialog = CreateDialogParamA(module, "CX_MODELESS", window, modeless_proc, MODELESS_INIT);
    if (!dialog) ExitProcess(68);
    if (!SetDlgItemTextA(dialog, IDC_RESOURCE_PROMPT, selected == TYPED_ADA ? "The guest received Ada." : "No matching text was entered."))
        ExitProcess(69);

    MSG message;
    for (;;) {
        BOOL next = GetMessageA(&message, NULL, 0, 0);
        if (next < 0) ExitProcess(70);
        if (next == 0) {
            if (!DestroyWindow(window)) ExitProcess(74);
            ExitProcess((UINT)message.wParam);
        }
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
}
