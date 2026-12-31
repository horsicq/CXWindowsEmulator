#define _CRT_SECURE_NO_WARNINGS
#include <io.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

int main(void)
{
    char buf[16] = {0};
    DWORD n = 0;
    FILE *reopened = NULL;

    if (!freopen("in.txt", "rb", stdin)) return 1;
    if (GetStdHandle(STD_INPUT_HANDLE) != (HANDLE)_get_osfhandle(_fileno(stdin))) return 2;
    if (!ReadFile(GetStdHandle(STD_INPUT_HANDLE), buf, 4, &n, NULL) || n != 4 || memcmp(buf, "api!", 4) != 0) return 3;
    memset(buf, 0, sizeof(buf));
    if (fread(buf, 1, 3, stdin) != 3 || memcmp(buf, "crt", 3) != 0) return 4;

    if (!freopen("out.txt", "wb", stdout)) return 5;
    if (GetStdHandle(STD_OUTPUT_HANDLE) != (HANDLE)_get_osfhandle(_fileno(stdout))) return 6;
    if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), "api\n", 4, &n, NULL) || n != 4) return 7;
    if (fputs("crt", stdout) < 0 || fflush(stdout) != 0) return 8;

    if (freopen_s(&reopened, "out2.txt", "wb", stdout) != 0 || reopened != stdout) return 9;
    if (GetStdHandle(STD_OUTPUT_HANDLE) != (HANDLE)_get_osfhandle(_fileno(stdout))) return 10;
    if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), "api2\n", 5, &n, NULL) || n != 5) return 11;

    if (!freopen("err.txt", "wb", stderr)) return 12;
    if (GetStdHandle(STD_ERROR_HANDLE) != (HANDLE)_get_osfhandle(_fileno(stderr))) return 13;
    if (!WriteFile(GetStdHandle(STD_ERROR_HANDLE), "api\n", 4, &n, NULL) || n != 4) return 14;
    if (fputs("crt", stderr) < 0 || fflush(stderr) != 0) return 15;

    return 0;
}
