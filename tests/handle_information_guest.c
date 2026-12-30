#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    char path[MAX_PATH], file[MAX_PATH];
    HANDLE previous = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD flags = 0, count = 0;
    if (!GetTempPathA(MAX_PATH, path) || !GetTempFileNameA(path, "hif", 0, file)) ExitProcess(1);
    HANDLE handle = CreateFileA(file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (handle == INVALID_HANDLE_VALUE) ExitProcess(2);
    if (!GetHandleInformation(handle, &flags) || flags != 0) ExitProcess(3);
    if (!SetStdHandle(STD_OUTPUT_HANDLE, handle) || GetStdHandle(STD_OUTPUT_HANDLE) != handle) ExitProcess(4);
    if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), "ok", 2, &count, NULL) || count != 2) ExitProcess(5);
    if (!SetStdHandle(STD_OUTPUT_HANDLE, previous) || GetStdHandle(STD_OUTPUT_HANDLE) != previous) ExitProcess(6);
    if (!SetHandleInformation(handle, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT) ||
        !GetHandleInformation(handle, &flags) || flags != HANDLE_FLAG_INHERIT) ExitProcess(7);
    if (!SetHandleInformation(handle, HANDLE_FLAG_INHERIT, 0) ||
        !GetHandleInformation(handle, &flags) || flags != 0) ExitProcess(8);
    if (!CloseHandle(handle) || GetFileAttributesA(file) != INVALID_FILE_ATTRIBUTES) ExitProcess(9);
    ExitProcess(0);
}
