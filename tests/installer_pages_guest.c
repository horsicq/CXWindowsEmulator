/* SPDX-License-Identifier: MIT */
/* The pages of two installers, as their scripts see them. The exit code is 0
 * only when every page was answered in the way the real installer needs. */
#include <windows.h>
#include <commctrl.h>
#include <string.h>

enum { START_TIMER = 1, WORK_TIMER, TICKS = 20 };

static HWND frame, page;
static int create_install, step, ticks, failure;
static volatile unsigned work;

static HWND control(HWND parent, const char *type, const char *text, int id, DWORD style)
{
    return CreateWindowExA(0, type, text, WS_CHILD | WS_VISIBLE | style, 10, 10, 120, 20, parent, (HMENU)(INT_PTR)id, GetModuleHandleA(NULL), NULL);
}

static void clear(HWND parent)
{
    HWND child;
    while ((child = GetWindow(parent, GW_CHILD)) != NULL) DestroyWindow(child);
}

static void stop(int code)
{
    failure = code;
    DestroyWindow(frame);
    PostQuitMessage(code);
}

static void show_step(HWND buttons)
{
    clear(page);
    if (create_install) {
        /* Each page of CreateInstall 8 has its own buttons. */
        control(page, "BUTTON", step == 3 ? "&Finish" : "&Next >", 1008, 0);
        if (step != 3) control(page, "BUTTON", "Cancel", 2, 0);
        if (step == 0) control(page, "STATIC", "Welcome", 2001, 0);
        if (step == 1) {
            control(page, "BUTTON", "Folder", 2002, BS_GROUPBOX);
            control(page, "EDIT", "Q:\\Some Folder\\Installer Pages", 2003, 0);
            control(page, "BUTTON", "Browse", 2004, 0);
        }
        if (step == 2) {
            control(page, "STATIC", "Copying", 2001, 0);
            control(page, "STATIC", "app.exe", 2003, 0);
            control(page, "STATIC", "", 2008, 0);
            SetTimer(frame, START_TIMER, 20, NULL);
        }
        return;
    }
    if (step == 1) {
        control(page, PROGRESS_CLASSA, "", 1020, 0);
        SetTimer(frame, WORK_TIMER, 20, NULL);
    }
    /* The last page of Clickteam has no text. It hides Next and Back. */
    EnableWindow(GetDlgItem(buttons, 1), step == 0);
    ShowWindow(GetDlgItem(buttons, 1), step == 2 ? SW_HIDE : SW_SHOW);
    ShowWindow(GetDlgItem(buttons, 1045), step == 2 ? SW_HIDE : SW_SHOW);
}

static INT_PTR CALLBACK dialog_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    (void)lparam;
    if (message == WM_TIMER) {
        /* Timers alone are not enough: the emulator skips idle time, and the script would never see the page. */
        for (unsigned i = 0; i < 1000000u; ++i) work += i;
        if (++ticks < TICKS) return TRUE;
        ticks = 0;
        KillTimer(window, wparam);
        if (wparam == START_TIMER) {
            /* The copying begins: the button goes away, a click before that would cancel it. */
            ShowWindow(GetDlgItem(page, 1008), SW_HIDE);
            SetTimer(window, WORK_TIMER, 20, NULL);
        } else {
            ++step;
            show_step(window);
        }
        return TRUE;
    }
    if (message != WM_COMMAND || HIWORD(wparam) != BN_CLICKED) return FALSE;
    if (create_install && LOWORD(wparam) == 1008) {
        if (step == 1) {
            char text[260] = "";
            GetDlgItemTextA(page, 2003, text, sizeof(text));
            if (strcmp(text, "C:\\Installer Pages")) {
                stop(11);
                return TRUE;
            }
        }
        if (step == 2) stop(12);
        else if (step == 3) stop(0);
        else {
            ++step;
            show_step(window);
        }
    } else if (!create_install && LOWORD(wparam) == 1) {
        ++step;
        show_step(window);
    } else if (!create_install && LOWORD(wparam) == 2) stop(step == 2 ? 0 : 13);
    return TRUE;
}

static HWND dialog(HWND parent, const char *title, DWORD style)
{
    struct {
        DLGTEMPLATE head;
        WORD more[4];
    } empty = {{0, 0, 0, 0, 0, 200, 120}, {0}};
    HWND window;
    empty.head.style = style | WS_VISIBLE;
    window = CreateDialogIndirectParamA(GetModuleHandleA(NULL), &empty.head, parent, dialog_proc, 0);
    SetWindowTextA(window, title);
    return window;
}

int main(int argc, char **argv)
{
    WNDCLASSA type = {0};
    HWND owner = NULL;
    MSG message;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    create_install = argc > 1 && !strcmp(argv[1], "createinstall");
    if (!create_install) {
        /* A full-screen Clickteam package: the main window is only a background. */
        InitCommonControls();
        type.lpfnWndProc = DefWindowProcA;
        type.hInstance = GetModuleHandleA(NULL);
        type.lpszClassName = "InstItClass";
        RegisterClassA(&type);
        owner = CreateWindowExA(0, "InstItClass", "Installer Pages", WS_POPUP | WS_VISIBLE, 0, 0, 600, 400, NULL, NULL, type.hInstance, NULL);
        EnableWindow(owner, FALSE);
    }
    frame = dialog(owner, "Installer Pages", WS_POPUP | WS_CAPTION);
    page = dialog(frame, "", WS_CHILD);
    if (!frame || !page) return 10;
    if (!create_install) {
        control(frame, "BUTTON", "&Next >", 1, 0);
        control(frame, "BUTTON", "E&xit", 2, 0);
        control(frame, "BUTTON", "< &Back", 1045, WS_DISABLED);
    }
    show_step(frame);
    while (GetMessageA(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return failure;
}
