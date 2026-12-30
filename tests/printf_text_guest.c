#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <fcntl.h>
#include <io.h>

static int write_lines(void)
{
    return puts("u") < 0 || fputs("f\n", stdout) < 0 || fwrite("w\n", 1, 2, stdout) != 2 ||
           fputc('\n', stdout) != '\n' || fflush(stdout) || _write(1, "x\n", 2) != 2;
}

int main(void)
{
    DWORD count;
    if (printf("%d %d %d\n", 1, 1, 1) != 6 || fflush(stdout)) return 1;
    if (write_lines()) return 5;
    if (_setmode(1, _O_BINARY) != _O_TEXT || printf("b\n") != 2 || fflush(stdout)) return 2;
    if (write_lines()) return 6;
    if (_setmode(1, _O_TEXT) != _O_BINARY || printf("\n\r\n") != 3 || fflush(stdout)) return 3;
    if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), "w\n", 2, &count, NULL) || count != 2) return 4;
    return 0;
}
