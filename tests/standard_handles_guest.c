#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    HANDLE original = GetStdHandle(STD_OUTPUT_HANDLE);
    HANDLE file = CreateFileA("cx-stdout.tmp", GENERIC_READ | GENERIC_WRITE, 0, NULL,
                              CREATE_ALWAYS, 0, NULL);
    DWORD flags, n;
    char ch;
    if (file == INVALID_HANDLE_VALUE) ExitProcess(1);
    if (!SetStdHandle(STD_OUTPUT_HANDLE, file) || GetStdHandle(STD_OUTPUT_HANDLE) != file) ExitProcess(2);
    if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), "x", 1, &n, NULL) || n != 1) ExitProcess(3);
    if (!SetStdHandle(STD_OUTPUT_HANDLE, original) || GetStdHandle(STD_OUTPUT_HANDLE) != original) ExitProcess(4);
    if (SetFilePointer(file, 0, NULL, FILE_BEGIN) != 0 ||
        !ReadFile(file, &ch, 1, &n, NULL) || n != 1 || ch != 'x') ExitProcess(5);
    if (!SetHandleInformation(file, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT) ||
        !GetHandleInformation(file, &flags) || flags != HANDLE_FLAG_INHERIT) ExitProcess(6);
    if (!SetHandleInformation(file, HANDLE_FLAG_INHERIT, 0) ||
        !GetHandleInformation(file, &flags) || flags != 0) ExitProcess(7);
    if (!CloseHandle(file) || !DeleteFileA("cx-stdout.tmp")) ExitProcess(8);
    ExitProcess(0);
}
