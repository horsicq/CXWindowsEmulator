#define _CRT_SECURE_NO_WARNINGS
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <windows.h>

int main(int argc, char **argv)
{
    int nul_fd, dup_fd, file_fd;
    HANDLE hr = NULL, hw = NULL;
    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, TRUE};
    STARTUPINFOA si = {sizeof(si)};
    PROCESS_INFORMATION pi = {0};
    char cmd[512];
    DWORD code = 1;
    FILE *nul_fp, *reopened;

    if (argc > 1 && strcmp(argv[1], "pipe") == 0) {
        if (_isatty(0) != 0 || _isatty(1) != 0) return 10;
        return 0;
    }

    nul_fd = _open("NUL", _O_WRONLY);
    if (nul_fd < 0 || _isatty(nul_fd) == 0) return 1;

    dup_fd = _dup(nul_fd);
    if (dup_fd < 0 || _isatty(dup_fd) == 0) return 2;
    _close(nul_fd);
    if (_isatty(dup_fd) == 0) return 3;
    _close(dup_fd);

    nul_fp = fopen("NUL", "w");
    if (!nul_fp || _isatty(_fileno(nul_fp)) == 0) return 4;
    fclose(nul_fp);

    file_fd = _open("isatty_reg.txt", _O_WRONLY | _O_CREAT | _O_TRUNC, _S_IREAD | _S_IWRITE);
    if (file_fd < 0 || _isatty(file_fd) != 0) return 5;
    _close(file_fd);
    _unlink("isatty_reg.txt");

    if (!CreatePipe(&hr, &hw, &sa, 0)) return 6;
    if (GetModuleFileNameA(NULL, cmd, sizeof(cmd) - 16) == 0) return 7;
    strcat(cmd, " pipe");
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = hr;
    si.hStdOutput = hw;
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    if (!CreateProcessA(NULL, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) return 8;
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(hr);
    CloseHandle(hw);
    if (code != 0) return 9;

    reopened = freopen("NUL", "w", stdout);
    if (!reopened || _isatty(_fileno(stdout)) == 0) return 11;

    return 0;
}
