#define _CRT_SECURE_NO_WARNINGS
#include <io.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

static int spawn_child(const char *arg, HANDLE h_in, HANDLE h_out, HANDLE h_err)
{
    char cmd[512];
    STARTUPINFOA si = {sizeof(si)};
    PROCESS_INFORMATION pi = {0};
    DWORD code = 1;
    if (GetModuleFileNameA(NULL, cmd, sizeof(cmd) - 32) == 0) return 1;
    strcat(cmd, " ");
    strcat(cmd, arg);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = h_in;
    si.hStdOutput = h_out;
    si.hStdError = h_err;
    if (!CreateProcessA(NULL, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) return 2;
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return (int)code;
}

int main(int argc, char **argv)
{
    if (argc > 1) {
        char buf[32] = {0};
        DWORD n = 0;
        if (strcmp(argv[1], "c1") == 0) {
            if (_isatty(0) == 0 || _isatty(1) != 0 || _isatty(2) == 0) return 10;
            if (!ReadFile(GetStdHandle(STD_INPUT_HANDLE), buf, sizeof(buf), &n, NULL) || n != 0) return 11;
            if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), "out1", 4, &n, NULL) || n != 4) return 12;
            if (!WriteFile(GetStdHandle(STD_ERROR_HANDLE), "ignored", 7, &n, NULL) || n != 7) return 13;
            return 0;
        }
        if (strcmp(argv[1], "c2") == 0) {
            if (_isatty(0) != 0 || _isatty(1) == 0 || _isatty(2) != 0) return 20;
            if (!ReadFile(GetStdHandle(STD_INPUT_HANDLE), buf, 3, &n, NULL) || n != 3 || memcmp(buf, "in2", 3) != 0) return 21;
            if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), "ignored", 7, &n, NULL) || n != 7) return 22;
            if (!WriteFile(GetStdHandle(STD_ERROR_HANDLE), "err2", 4, &n, NULL) || n != 4) return 23;
            return 0;
        }
        if (strcmp(argv[1], "c3") == 0) {
            if (_isatty(0) == 0 || _isatty(1) != 0 || _isatty(2) == 0) return 30;
            if (!ReadFile(GetStdHandle(STD_INPUT_HANDLE), buf, sizeof(buf), &n, NULL) || n != 0) return 31;
            if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), "pipe_ok", 7, &n, NULL) || n != 7) return 32;
            return 0;
        }
        return 99;
    }

    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, TRUE};
    HANDLE nul_r = CreateFileA("NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, NULL);
    HANDLE nul_w = CreateFileA("NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, NULL);
    HANDLE f_out = CreateFileA("nul_out1.txt", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, 0, NULL);
    HANDLE f_in = CreateFileA("nul_in2.txt", GENERIC_READ, FILE_SHARE_READ, &sa, OPEN_EXISTING, 0, NULL);
    HANDLE f_err = CreateFileA("nul_err2.txt", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, 0, NULL);
    HANDLE pr = NULL, pw = NULL;
    char pbuf[16] = {0};
    DWORD pn = 0;

    if (nul_r == INVALID_HANDLE_VALUE || nul_w == INVALID_HANDLE_VALUE ||
        f_out == INVALID_HANDLE_VALUE || f_in == INVALID_HANDLE_VALUE || f_err == INVALID_HANDLE_VALUE)
        return 1;

    if (spawn_child("c1", nul_r, f_out, nul_w) != 0) return 2;
    if (spawn_child("c2", f_in, nul_w, f_err) != 0) return 3;

    if (!CreatePipe(&pr, &pw, &sa, 0)) return 4;
    if (spawn_child("c3", nul_r, pw, nul_w) != 0) return 5;
    CloseHandle(pw);
    if (!ReadFile(pr, pbuf, 7, &pn, NULL) || pn != 7 || memcmp(pbuf, "pipe_ok", 7) != 0) return 6;
    CloseHandle(pr);

    CloseHandle(nul_r); CloseHandle(nul_w);
    CloseHandle(f_out); CloseHandle(f_in); CloseHandle(f_err);
    return 0;
}
