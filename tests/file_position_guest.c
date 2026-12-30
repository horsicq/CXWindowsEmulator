#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static void check(DWORD access, int reposition, UINT code)
{
    const char *path = "cx-file-position.bin";
    char b[4];
    DWORD n;
    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (h == INVALID_HANDLE_VALUE || !WriteFile(h, "ab", 2, &n, NULL) || n != 2 || !CloseHandle(h))
        ExitProcess(code + 1);

    h = CreateFileA(path, access, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE || !ReadFile(h, b, 1, &n, NULL) || n != 1 || b[0] != 'a')
        ExitProcess(code + 2);
    if (reposition && SetFilePointer(h, 1, NULL, FILE_BEGIN) != 1) ExitProcess(code + 3);
    if (!WriteFile(h, "X", 1, &n, NULL) || n != 1 || !CloseHandle(h)) ExitProcess(code + 4);

    h = CreateFileA(path, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (h == INVALID_HANDLE_VALUE || !ReadFile(h, b, sizeof b, &n, NULL) ||
        n != 2 || b[0] != 'a' || b[1] != 'X' || !CloseHandle(h)) ExitProcess(code + 5);
}

void entry(void)
{
    check(GENERIC_READ | GENERIC_WRITE, 0, 0);
    check(GENERIC_READ | GENERIC_WRITE, 1, 10);
    check(MAXIMUM_ALLOWED, 0, 20);
    check(MAXIMUM_ALLOWED, 1, 30);
    ExitProcess(0);
}
