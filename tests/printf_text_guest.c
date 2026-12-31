#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <fcntl.h>
#include <io.h>
#include <locale.h>

static int write_lines(void)
{
    return puts("u") < 0 || fputs("f\n", stdout) < 0 || fwrite("w\n", 1, 2, stdout) != 2 ||
           fputc('\n', stdout) != '\n' || fflush(stdout) || _write(1, "x\n", 2) != 2;
}

int main(int argc, char **argv)
{
    DWORD count;
    if (argc > 1 && argv[1][0] == 'n') {
        int err = argv[1][1] == 'e';
        HANDLE device = GetStdHandle(err ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE);
        HANDLE other = GetStdHandle(err ? STD_OUTPUT_HANDLE : STD_ERROR_HANDLE);
        DWORD mode;
        if (GetFileType(device) != FILE_TYPE_CHAR || !_isatty(err ? 2 : 1)) return 15;
        if (GetFileType(other) != FILE_TYPE_DISK || _isatty(err ? 1 : 2)) return 16;
        if (GetConsoleMode(device, &mode) || GetLastError() != ERROR_INVALID_HANDLE) return 17;
        if (WriteConsoleA(device, "x", 1, &count, NULL) || WriteConsoleW(device, L"x", 1, &count, NULL)) return 18;
        if (!WriteFile(device, "x", 1, &count, NULL) || count != 1) return 19;
        return 0;
    }
    if (argc > 1 && argv[1][0] == 'c') {
        /* Native pipe consumer. Preserve CR and LF independently. */
        char bytes[128];
        int n;
        if (_setmode(0, _O_BINARY) < 0 || _setmode(1, _O_BINARY) < 0) return 12;
        while ((n = _read(0, bytes, sizeof(bytes))) > 0)
            if (_write(1, bytes, n) != n) return 13;
        return n < 0 ? 14 : 0;
    }
    if (argc > 1) {
        HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode, type = argv[1][0] == 'p' ? FILE_TYPE_PIPE : FILE_TYPE_DISK;
        if (GetFileType(out) != type || _isatty(1)) return 7;
        if (GetConsoleMode(out, &mode) || GetLastError() != ERROR_INVALID_HANDLE) return 8;
        if (printf("%.2f\n", 1.5) != 5 || fflush(stdout)) return 9;
        if (!setlocale(LC_ALL, "de-DE") || localeconv()->decimal_point[0] != ',') return 10;
        return printf("%.2f\n", 1.5) == 5 && !fflush(stdout) ? 0 : 11;
    }
    if (printf("%d %d %d\n", 1, 1, 1) != 6 || fflush(stdout)) return 1;
    if (write_lines()) return 5;
    if (_setmode(1, _O_BINARY) != _O_TEXT || printf("b\n") != 2 || fflush(stdout)) return 2;
    if (write_lines()) return 6;
    if (_setmode(1, _O_TEXT) != _O_BINARY || printf("\n\r\n") != 3 || fflush(stdout)) return 3;
    if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), "w\n", 2, &count, NULL) || count != 2) return 4;
    return 0;
}
