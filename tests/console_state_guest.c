#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    UINT old = GetConsoleOutputCP(), input = GetConsoleCP(), acp = GetACP();
    char text[20];
    WCHAR wide[20];
    if (!SetConsoleOutputCP(65001) || GetConsoleOutputCP() != 65001) ExitProcess(1);
    if (GetConsoleCP() != input || GetACP() != acp) ExitProcess(2);
    if (!SetConsoleOutputCP(old) || GetConsoleOutputCP() != old) ExitProcess(3);
    if (!SetConsoleTitleA("abc") || GetConsoleTitleA(text, sizeof(text)) != 3 ||
        text[0] != 'a' || text[1] != 'b' || text[2] != 'c' || text[3]) ExitProcess(4);
    if (!SetConsoleCP(65001) || GetConsoleCP() != 65001 || GetConsoleOutputCP() != old) ExitProcess(5);
    if (!SetConsoleCP(input) || !SetConsoleOutputCP(65001)) ExitProcess(6);
    if (!SetConsoleTitleA("\xce\xb1!") || GetConsoleTitleW(wide, 20) != 2 ||
        wide[0] != 0x3b1 || wide[1] != '!' || wide[2]) ExitProcess(7);
    if (!SetConsoleTitleW(L"\u4e2d") || GetConsoleTitleA(text, sizeof(text)) != 3 ||
        (BYTE)text[0] != 0xe4 || (BYTE)text[1] != 0xb8 || (BYTE)text[2] != 0xad || text[3]) ExitProcess(8);
    if (SetConsoleOutputCP(0xffffffffu) || GetConsoleOutputCP() != 65001) ExitProcess(9);
    text[2] = 'Z';
    if (!SetConsoleTitleW(L"abc") || GetConsoleTitleA(text, 2) != 1 || text[0] != 'a' || text[1] || text[2] != 'Z') ExitProcess(10);
    if (!SetConsoleTitleA("") || GetConsoleTitleW(wide, 20) || wide[0]) ExitProcess(11);
    ExitProcess(0);
}
