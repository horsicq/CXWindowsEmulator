#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <fcntl.h>
#include <io.h>

int main(void)
{
    DWORD count;
    if (printf("%d %d %d\n", 1, 1, 1) != 6 || fflush(stdout)) return 1;
    if (_setmode(1, _O_BINARY) != _O_TEXT || printf("b\n") != 2 || fflush(stdout)) return 2;
    if (_setmode(1, _O_TEXT) != _O_BINARY || printf("\n\r\n") != 3 || fflush(stdout)) return 3;
    if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), "w\n", 2, &count, NULL) || count != 2) return 4;
    return 0;
}
