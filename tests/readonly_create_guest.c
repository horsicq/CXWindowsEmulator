#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static void check_create(DWORD disposition)
{
    const char *path = "cx_ro.tmp";
    DWORD n, attributes;
    HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, NULL, disposition, FILE_ATTRIBUTE_READONLY, NULL);
    if (f == INVALID_HANDLE_VALUE || !WriteFile(f, "x", 1, &n, NULL) || n != 1 || !CloseHandle(f)) ExitProcess(1);
    attributes = GetFileAttributesA(path);
    if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_READONLY)) ExitProcess(2);
    f = CreateFileA(path, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE || !CloseHandle(f) || GetFileAttributesA(path) != attributes) ExitProcess(3);
    if (CreateFileA(path, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL) != INVALID_HANDLE_VALUE ||
        GetLastError() != ERROR_ACCESS_DENIED) ExitProcess(4);
    if (!SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL)) ExitProcess(5);
    f = CreateFileA(path, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_READONLY, NULL);
    if (f == INVALID_HANDLE_VALUE || !CloseHandle(f) || (GetFileAttributesA(path) & FILE_ATTRIBUTE_READONLY)) ExitProcess(6);
    if (!DeleteFileA(path)) ExitProcess(7);
}

void entry(void)
{
    check_create(CREATE_NEW);
    check_create(CREATE_ALWAYS);
    check_create(OPEN_ALWAYS);
    ExitProcess(0);
}
