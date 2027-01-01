/* SPDX-License-Identifier: MIT */
/* The extraction dialog of a WinRAR archive and the notice of a trial installer,
 * as their scripts see them. The exit code is 0 only when they were answered in
 * the way the real programs need. */
#include <windows.h>
#include <commctrl.h>
#include <string.h>

static int updates, changes;

static HWND control(HWND parent, const char *type, const char *text, int id, DWORD style)
{
    return CreateWindowExA(0, type, text, WS_CHILD | WS_VISIBLE | style, 10, 10, 120, 80, parent, (HMENU)(INT_PTR)id, GetModuleHandleA(NULL), NULL);
}

static INT_PTR CALLBACK dialog_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    char text[64] = "";
    (void)lparam;
    if (message != WM_COMMAND) return FALSE;
    if (LOWORD(wparam) == 102 && HIWORD(wparam) == CBN_EDITUPDATE) ++updates;
    if (LOWORD(wparam) == 102 && HIWORD(wparam) == CBN_EDITCHANGE) ++changes;
    if (LOWORD(wparam) != 1 || HIWORD(wparam) != BN_CLICKED) return FALSE;
    GetDlgItemTextA(window, 102, text, sizeof(text));
    /* The program hears about every change, as from a keyboard. */
    PostQuitMessage(strcmp(text, "C:/WinRAR") ? 11 : !updates || updates != changes ? 12 : 0);
    return TRUE;
}

int main(int argc, char **argv)
{
    struct {
        DLGTEMPLATE head;
        WORD more[4];
    } empty = {{WS_POPUP | WS_CAPTION | WS_VISIBLE, 0, 0, 0, 0, 200, 120}, {0}};
    MSG message;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    if (argc == 3 && !strcmp(argv[1], "-s")) return strcmp(argv[2], "-dC:\\WinRAR") ? 13 : 0;
    if (argc == 3 && !strcmp(argv[1], "/s"))
        return MessageBoxA(NULL, "This installation was created by an unregistered demo version.", "Setup", MB_OK) == IDOK ? 0 : 14;
    InitCommonControls();
    HWND window = CreateDialogIndirectParamA(GetModuleHandleA(NULL), &empty.head, NULL, dialog_proc, 0);
    if (!window) return 10;
    SetWindowTextA(window, "WinRAR self-extracting archive");
    control(window, "COMBOBOX", "", 102, CBS_DROPDOWN);
    SetDlgItemTextA(window, 102, "C:\\Old Folder");
    control(window, "BUTTON", "Bro&wse...", 103, 0);
    control(window, PROGRESS_CLASSA, "", 106, 0);
    control(window, "BUTTON", "Extract", 1, 0);
    control(window, "BUTTON", "Cancel", 2, 0);
    while (GetMessageA(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return (int)message.wParam;
}
