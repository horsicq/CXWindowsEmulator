#define _CRT_SECURE_NO_WARNINGS
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <windows.h>

static int run_child(const char *arg, int use_std_handles, HANDLE h_in, HANDLE h_out, HANDLE h_err)
{
    char cmd[512];
    STARTUPINFOA si = {sizeof(si)};
    PROCESS_INFORMATION pi = {0};
    DWORD code = 1;
    if (GetModuleFileNameA(NULL, cmd, sizeof(cmd) - 32) == 0) return 1;
    strcat(cmd, " ");
    strcat(cmd, arg);
    if (use_std_handles) {
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = h_in;
        si.hStdOutput = h_out;
        si.hStdError = h_err;
    }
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
        const char *mode = argv[1];
        if (!ReadFile(GetStdHandle(STD_INPUT_HANDLE), buf, (DWORD)strlen(mode), &n, NULL) || n != strlen(mode) ||
            memcmp(buf, mode, n) != 0)
            return 10;
        if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), mode, (DWORD)strlen(mode), &n, NULL) || n != strlen(mode))
            return 11;
        if (!WriteFile(GetStdHandle(STD_ERROR_HANDLE), mode, (DWORD)strlen(mode), &n, NULL) || n != strlen(mode))
            return 12;
        return 0;
    }

    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, TRUE};
    HANDLE saved_in = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE saved_out = GetStdHandle(STD_OUTPUT_HANDLE);
    HANDLE saved_err = GetStdHandle(STD_ERROR_HANDLE);

    /* 1. SetStdHandle without STARTF_USESTDHANDLES */
    HANDLE h_in = CreateFileA("set_in.txt", GENERIC_READ, FILE_SHARE_READ, &sa, OPEN_EXISTING, 0, NULL);
    HANDLE h_out = CreateFileA("set_out.txt", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, 0, NULL);
    HANDLE h_err = CreateFileA("set_err.txt", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, 0, NULL);
    if (h_in == INVALID_HANDLE_VALUE || h_out == INVALID_HANDLE_VALUE || h_err == INVALID_HANDLE_VALUE) return 1;
    SetStdHandle(STD_INPUT_HANDLE, h_in);
    SetStdHandle(STD_OUTPUT_HANDLE, h_out);
    SetStdHandle(STD_ERROR_HANDLE, h_err);
    if (run_child("set", 0, NULL, NULL, NULL) != 0) return 2;

    /* 4. STARTF_USESTDHANDLES overrides parent's SetStdHandle */
    HANDLE exp_in = CreateFileA("exp_in.txt", GENERIC_READ, FILE_SHARE_READ, &sa, OPEN_EXISTING, 0, NULL);
    HANDLE exp_out = CreateFileA("exp_out.txt", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, 0, NULL);
    HANDLE exp_err = CreateFileA("exp_err.txt", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, 0, NULL);
    if (exp_in == INVALID_HANDLE_VALUE || exp_out == INVALID_HANDLE_VALUE || exp_err == INVALID_HANDLE_VALUE) return 3;
    if (run_child("exp", 1, exp_in, exp_out, exp_err) != 0) return 4;
    CloseHandle(exp_in); CloseHandle(exp_out); CloseHandle(exp_err);

    SetStdHandle(STD_INPUT_HANDLE, saved_in);
    SetStdHandle(STD_OUTPUT_HANDLE, saved_out);
    SetStdHandle(STD_ERROR_HANDLE, saved_err);
    CloseHandle(h_in); CloseHandle(h_out); CloseHandle(h_err);

    /* 2. _dup2 without STARTF_USESTDHANDLES */
    int fd_in = _open("dup_in.txt", _O_RDONLY | _O_BINARY);
    int fd_out = _open("dup_out.txt", _O_WRONLY | _O_CREAT | _O_TRUNC | _O_BINARY, _S_IREAD | _S_IWRITE);
    int fd_err = _open("dup_err.txt", _O_WRONLY | _O_CREAT | _O_TRUNC | _O_BINARY, _S_IREAD | _S_IWRITE);
    if (fd_in < 0 || fd_out < 0 || fd_err < 0) return 5;
    if (_dup2(fd_in, 0) || _dup2(fd_out, 1) || _dup2(fd_err, 2)) return 6;
    _close(fd_in); _close(fd_out); _close(fd_err);
    if (run_child("dup", 0, NULL, NULL, NULL) != 0) return 7;

    /* 3. freopen without STARTF_USESTDHANDLES */
    if (!freopen("fr_in.txt", "rb", stdin) || !freopen("fr_out.txt", "wb", stdout) || !freopen("fr_err.txt", "wb", stderr))
        return 8;
    if (run_child("fre", 0, NULL, NULL, NULL) != 0) return 9;

    return 0;
}
