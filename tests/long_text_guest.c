/* SPDX-License-Identifier: MIT */
/* Window, list and combo box texts longer than 255 characters; message-only windows. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#define CHECK(code, condition) do { if (!(condition)) ExitProcess(code); } while (0)
static WCHAR text[70001], back[70001];
static char narrow[601];

static HWND wanted;
static int found;

static BOOL CALLBACK look(HWND window, LPARAM unused)
{
    (void)unused;
    found += window == wanted;
    return TRUE;
}

static INT_PTR CALLBACK procedure(HWND window, UINT message, WPARAM w, LPARAM l)
{
    (void)window, (void)w, (void)l;
    return message == WM_INITDIALOG;
}

static void put(WORD **to, const WCHAR *string)
{
    do *(*to)++ = *string; while (*string++);
}

static int same(int length)
{
    for (int i = 0; i < length; ++i) if (back[i] != text[i]) return 0;
    return !back[length];
}

void entry(void)
{
    static const WCHAR *classes[] = {L"STATIC", L"EDIT"};
    for (int i = 0; i < 70000; ++i) text[i] = (WCHAR)(L'a' + i % 26);
    for (int k = 0; k < 2; ++k) {
        HWND window = CreateWindowExW(0, classes[k], L"", k ? ES_AUTOHSCROLL : 0, 0, 0, 9, 9, NULL, NULL, NULL, NULL);
        WCHAR saved = text[600];
        text[600] = 0;
        CHECK(1, window && SetWindowTextW(window, text) && GetWindowTextLengthW(window) == 600);
        CHECK(2, GetWindowTextW(window, back, 700) == 600 && same(600));
        CHECK(3, GetWindowTextA(window, narrow, 601) == 600 && narrow[599] == (char)text[599]);
        CHECK(4, GetWindowTextW(window, back, 300) == 299 && back[298] == text[298] && !back[299]);
        text[600] = saved;
        CHECK(5, SetWindowTextW(window, text) && GetWindowTextLengthW(window) == (k ? 70000 : 0));
        CHECK(6, SetWindowTextW(window, L"q") && GetWindowTextLengthW(window) == 1);
        if (k) {
            text[600] = 0;
            SetWindowTextW(window, text);
            text[600] = saved;
            SendMessageW(window, EM_SETSEL, 400, 500);
            SendMessageW(window, EM_REPLACESEL, 0, (LPARAM)L"--");
            CHECK(7, GetWindowTextW(window, back, 700) == 502 && back[400] == L'-' && back[402] == text[500]);
        }
        CHECK(8, DestroyWindow(window));
    }
    text[600] = 0;
    HWND created = CreateWindowExW(0, L"STATIC", text, 0, 0, 0, 9, 9, NULL, NULL, NULL, NULL);
    CHECK(9, created && GetWindowTextLengthW(created) == 600);
    HWND list = CreateWindowExW(0, L"LISTBOX", L"", LBS_HASSTRINGS, 0, 0, 9, 9, NULL, NULL, NULL, NULL);
    CHECK(10, SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)L"first") == 0 && SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)text) == 1);
    CHECK(11, SendMessageW(list, LB_GETTEXTLEN, 1, 0) == 600 && SendMessageW(list, LB_GETTEXT, 1, (LPARAM)back) == 600 && same(600));
    CHECK(12, SendMessageW(list, LB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)text) == 1 && SendMessageW(list, LB_DELETESTRING, 0, 0) == 1);
    CHECK(13, SendMessageW(list, LB_GETTEXTLEN, 0, 0) == 600);
    HWND combo = CreateWindowExW(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | CBS_HASSTRINGS, 0, 0, 9, 9, NULL, NULL, NULL, NULL);
    CHECK(14, SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)text) == 0 && SendMessageW(combo, CB_SETCURSEL, 0, 0) == 0);
    CHECK(15, GetWindowTextLengthW(combo) == 600);
    HWND message = CreateWindowExW(0, L"STATIC", L"only messages", WS_VISIBLE, 0, 0, 9, 9, HWND_MESSAGE, NULL, NULL, NULL);
    CHECK(16, message && SetWindowTextW(message, text) && GetWindowTextLengthW(message) == 600 && SetWindowTextW(message, L"only messages"));
    CHECK(17, FindWindowW(NULL, L"only messages") == message && FindWindowExW(HWND_MESSAGE, NULL, NULL, L"only messages") == message);
    wanted = message;
    CHECK(18, EnumWindows(look, 0) && !found && !IsWindowVisible(message));
    wanted = created;
    CHECK(19, EnumThreadWindows(GetCurrentThreadId(), look, 0) && found == 1 && GetAncestor(created, GA_ROOT) == created);
    SetWindowTextW(created, L"only messages"); /* ordinary windows are found first */
    CHECK(20, FindWindowW(NULL, L"only messages") == created && DestroyWindow(message) && !IsWindow(message));

    static __declspec(align(4)) WORD memory[2000];
    DLGTEMPLATE *dialog = (DLGTEMPLATE *)memory;
    dialog->style = WS_POPUP;
    dialog->cdit = 1;
    dialog->cx = dialog->cy = 20;
    WORD *at = (WORD *)(dialog + 1);
    *at++ = 0;
    *at++ = 0;
    put(&at, L"title");
    at += ((ULONG_PTR)at & 2) != 0;
    DLGITEMTEMPLATE *item = (DLGITEMTEMPLATE *)at;
    item->style = WS_CHILD | SS_LEFT;
    item->id = 7;
    at = (WORD *)(item + 1);
    *at++ = 0xffff;
    *at++ = 0x0082;
    put(&at, text);
    *at++ = 0;
    HWND shown = CreateDialogIndirectParamW(GetModuleHandleW(NULL), dialog, NULL, procedure, 0);
    CHECK(21, shown && GetWindowTextLengthW(GetDlgItem(shown, 7)) == 600);
    CHECK(22, GetDlgItemTextW(shown, 7, back, 700) == 600 && same(600) && GetAncestor(GetDlgItem(shown, 7), GA_ROOT) == shown);
    CHECK(23, DestroyWindow(shown));
    shown = CreateDialogIndirectParamA(GetModuleHandleW(NULL), dialog, NULL, procedure, 0);
    CHECK(24, shown && GetDlgItemTextW(shown, 7, back, 700) == 600 && same(600));
    ExitProcess(0);
}
