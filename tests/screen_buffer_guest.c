#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static HANDLE screen(void)
{
    return CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE, 0, NULL, CONSOLE_TEXTMODE_BUFFER, NULL);
}

void entry(void)
{
    HANDLE a = screen(), b = screen(), duplicate;
    COORD pos = {3, 2}, edge = {79, 24};
    CONSOLE_SCREEN_BUFFER_INFO info;
    char text[8];
    WCHAR wide[2];
    DWORD n;
    if (a == INVALID_HANDLE_VALUE || b == INVALID_HANDLE_VALUE || a == b) ExitProcess(1);
    if (!FillConsoleOutputCharacterA(a, 'x', 5, pos, &n) || n != 5 ||
        !SetConsoleCursorPosition(a, pos) || !GetConsoleScreenBufferInfo(a, &info) ||
        info.dwCursorPosition.X != 3 || info.dwCursorPosition.Y != 2) ExitProcess(2);
    if (!ReadConsoleOutputCharacterA(a, text, 5, pos, &n) || n != 5) ExitProcess(3);
    for (unsigned i = 0; i < 5; ++i) if (text[i] != 'x') ExitProcess(4);
    if (!GetConsoleScreenBufferInfo(b, &info) || info.dwCursorPosition.X || info.dwCursorPosition.Y ||
        !ReadConsoleOutputCharacterA(b, text, 1, pos, &n) || n != 1 || text[0] != ' ') ExitProcess(5);
    if (!DuplicateHandle(GetCurrentProcess(), a, GetCurrentProcess(), &duplicate, 0, FALSE, DUPLICATE_SAME_ACCESS) ||
        !CloseHandle(a) || !ReadConsoleOutputCharacterA(duplicate, text, 1, pos, &n) || text[0] != 'x') ExitProcess(6);
    if (!FillConsoleOutputCharacterW(b, 0x3a9, 2, edge, &n) || n != 1 ||
        !ReadConsoleOutputCharacterW(b, wide, 2, edge, &n) || n != 1 || wide[0] != 0x3a9) ExitProcess(7);
    if (GetConsoleScreenBufferInfo(a, &info) || GetLastError() != ERROR_INVALID_HANDLE) ExitProcess(8);
    if (!WriteConsoleW(duplicate, L"AB", 2, &n, NULL) || n != 2 ||
        !ReadConsoleOutputCharacterA(duplicate, text, 2, pos, &n) || text[0] != 'A' || text[1] != 'B') ExitProcess(10);
    if (!FillConsoleOutputAttribute(duplicate, 14, 2, pos, &n) || n != 2 ||
        !ReadConsoleOutputAttribute(duplicate, wide, 2, pos, &n) || wide[0] != 14 || wide[1] != 14) ExitProcess(11);
    if (!CloseHandle(b) || !CloseHandle(duplicate)) ExitProcess(9);
    ExitProcess(0);
}
