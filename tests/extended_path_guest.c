#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    static char path[512] = "\\\\?\\";
    static WCHAR wide[512];
    DWORD length, n;
    HANDLE h;
    char data;
    length = GetFullPathNameA("cx-directory", 480, path + 4, NULL);
    if (!length || length > 240) ExitProcess(1);
    length += 4;
    for (; length < 140; ++length) path[length] = 'a' + (length & 15);
    if (!CreateDirectoryA(path + 4, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) ExitProcess(2);
    DWORD split = length;
    path[length++] = '\\';
    for (; length < 310; ++length) path[length] = 'a' + (length & 15);
    for (DWORD i = 0; i <= length; ++i) wide[i] = path[i];

    h = CreateFileA(path, MAXIMUM_ALLOWED, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (h == INVALID_HANDLE_VALUE || !WriteFile(h, "A", 1, &n, NULL) || n != 1 || !CloseHandle(h)) ExitProcess(3);
    h = CreateFileW(wide, MAXIMUM_ALLOWED, 0, NULL, OPEN_EXISTING, FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (h == INVALID_HANDLE_VALUE || !ReadFile(h, &data, 1, &n, NULL) || n != 1 || data != 'A') ExitProcess(4);
    if (!WriteFile(h, "B", 1, &n, NULL) || n != 1 || !CloseHandle(h)) ExitProcess(5);
    path[split] = 0;
    if (!RemoveDirectoryA(path + 4)) ExitProcess(6);
    if (CreateFileA("cx.txt:stream", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL) != INVALID_HANDLE_VALUE ||
        GetLastError() != ERROR_INVALID_NAME) ExitProcess(7);
    if (CreateFileW(L"cx.txt:stream", GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL) != INVALID_HANDLE_VALUE ||
        GetLastError() != ERROR_INVALID_NAME) ExitProcess(8);
    /* A maximum request on an immutable file still grants read access. */
    if (!GetModuleFileNameA(NULL, path, sizeof(path))) ExitProcess(9);
    h = CreateFileA(path, MAXIMUM_ALLOWED, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE || !ReadFile(h, &data, 1, &n, NULL) || n != 1 || data != 'M') ExitProcess(10);
    if (WriteFile(h, "B", 1, &n, NULL) || GetLastError() != ERROR_ACCESS_DENIED) ExitProcess(11);
    CloseHandle(h);
    ExitProcess(0);
}
