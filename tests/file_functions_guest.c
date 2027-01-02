#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>

static int called, done;

static DWORD CALLBACK progress(LARGE_INTEGER total, LARGE_INTEGER transferred, LARGE_INTEGER stream,
                               LARGE_INTEGER stream_done, DWORD index, DWORD reason, HANDLE from, HANDLE to, LPVOID context)
{
    if (total.QuadPart != 4 || stream.QuadPart != 4 || transferred.QuadPart != stream_done.QuadPart ||
        index != 1 || !from || !to || context != &called) ExitProcess(30);
    if (reason == CALLBACK_STREAM_SWITCH) ++called;
    if (reason == CALLBACK_CHUNK_FINISHED && transferred.QuadPart == 4) ++done;
    return PROGRESS_CONTINUE;
}

void entry(void)
{
    static OVERLAPPED o;
    static char name[400];
    static WCHAR wide[400];
    DWORD n;
    BOOL cancel = TRUE;
    HANDLE h = CreateFileA("cx-file.txt", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                          NULL, CREATE_ALWAYS, 0, NULL);
    if (h == INVALID_HANDLE_VALUE || !WriteFile(h, "test", 4, &n, NULL)) ExitProcess(1);
    if (!LockFile(h, 0, 0, 5, 0) || LockFile(h, 1, 0, 1, 0) || GetLastError() != ERROR_LOCK_VIOLATION) ExitProcess(2);
    HANDLE second = CreateFileA("cx-file.txt", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (second == INVALID_HANDLE_VALUE || ReadFile(second, name, 1, &n, NULL) || GetLastError() != ERROR_LOCK_VIOLATION) ExitProcess(3);
    if (!UnlockFile(h, 0, 0, 5, 0) || UnlockFile(h, 0, 0, 5, 0) || GetLastError() != ERROR_NOT_LOCKED) ExitProcess(4);
    o.Offset = 2;
    if (!LockFileEx(h, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 3, 0, &o) ||
        !UnlockFileEx(h, 0, 3, 0, &o)) ExitProcess(5);
    /* Consecutive guest events cover both parities, including an odd
     * handle whose low bit would select another live event if cleared. */
    HANDLE events[3];
    for (int i = 0; i < 3; ++i) {
        events[i] = CreateEventA(NULL, TRUE, FALSE, NULL);
        if (!events[i]) ExitProcess(40);
    }
    for (int i = 0; i < 3; ++i) {
        o.hEvent = events[i];
        if (!LockFileEx(h, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 3, 0, &o) ||
            WaitForSingleObject(o.hEvent, 0) != WAIT_OBJECT_0 || !ResetEvent(o.hEvent)) ExitProcess(41);
        if (!UnlockFileEx(h, 0, 3, 0, &o) || WaitForSingleObject(o.hEvent, 0) != WAIT_TIMEOUT) ExitProcess(42);
        for (int j = 0; j < 3; ++j)
            if (WaitForSingleObject(events[j], 0) != WAIT_TIMEOUT) ExitProcess(43);
    }
    /* With no live odd neighbour, the tagged even event still works. */
    int even = (int)((ULONG_PTR)events[0] & 1);
    for (int i = 0; i < 3; ++i)
        if (i != even) CloseHandle(events[i]);
    o.hEvent = (HANDLE)((ULONG_PTR)events[even] | 1);
    if (!LockFileEx(h, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 3, 0, &o) ||
        WaitForSingleObject(events[even], 0) != WAIT_OBJECT_0 || !ResetEvent(events[even]) ||
        !UnlockFileEx(h, 0, 3, 0, &o) || WaitForSingleObject(events[even], 0) != WAIT_TIMEOUT) ExitProcess(45);
    CloseHandle(events[even]);
    o.hEvent = second;
    if (!LockFileEx(h, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 3, 0, &o) ||
        !UnlockFileEx(h, 0, 3, 0, &o)) ExitProcess(44); /* not an event */
    n = GetFinalPathNameByHandleA(h, name, sizeof(name), 0);
    if (n < 15 || name[0] != '\\' || name[2] != '?' || name[n] || GetFinalPathNameByHandleW(h, wide, 400, 0) != n ||
        GetFinalPathNameByHandleA(h, NULL, 0, 0) != n ||
        GetFinalPathNameByHandleW(h, NULL, 0, 0) != n + 1 || GetLastError() != ERROR_NOT_ENOUGH_MEMORY) ExitProcess(6);
    if (!LockFile(h, 0, 0, 5, 0) || !CloseHandle(h) || !LockFile(second, 0, 0, 5, 0)) ExitProcess(7);
    CloseHandle(second);
    if (CopyFileExA("cx-file.txt", "cx-copy.txt", NULL, NULL, &cancel, 0) || GetLastError() != ERROR_REQUEST_ABORTED)
        ExitProcess(8);
    if (!CopyFileExA("cx-file.txt", "cx-copy.txt", NULL, NULL, NULL, 0) ||
        !CopyFileExW(L"cx-file.txt", L"cx-temp.txt", progress, &called, NULL, 0) || !called || !done) ExitProcess(9);
    h = CreateFileA("cx-copy.txt", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (h == INVALID_HANDLE_VALUE || !WriteFile(h, "old", 3, &n, NULL) || !CloseHandle(h)) ExitProcess(14);
    if (!ReplaceFileA("cx-copy.txt", "cx-temp.txt", "cx-back.txt", 0, NULL, NULL)) ExitProcess(10);
    h = CreateFileA("cx-copy.txt", GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (!ReadFile(h, name, 5, &n, NULL) || n != 4 || name[0] != 't' || !CloseHandle(h)) ExitProcess(15);
    if (!ReplaceFileW(L"cx-copy.txt", L"cx-back.txt", NULL, 0, NULL, NULL)) ExitProcess(16);
    h = CreateFileA("cx-copy.txt", GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (!ReadFile(h, name, 5, &n, NULL) || n != 3 || name[0] != 'o' || !CloseHandle(h)) ExitProcess(17);
    /* The name after a folder is missing, or the same file is given twice. */
    static WIN32_FIND_DATAW data;
    h = CreateFileA("cx-temp.txt", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (h == INVALID_HANDLE_VALUE || !CloseHandle(h)) ExitProcess(18);
    if (FindFirstFileW(L"cx-none\\", &data) != INVALID_HANDLE_VALUE || GetLastError() != ERROR_INVALID_PARAMETER ||
        FindFirstFileW(L"C:\\", &data) != INVALID_HANDLE_VALUE || GetLastError() != ERROR_FILE_NOT_FOUND ||
        FindFirstFileW(L"cx-none\\*", &data) != INVALID_HANDLE_VALUE || GetLastError() != ERROR_PATH_NOT_FOUND) ExitProcess(19);
    if (ReplaceFileW(L"cx-copy.txt", L"cx-copy.txt", NULL, 0, NULL, NULL) || GetLastError() != ERROR_SHARING_VIOLATION ||
        ReplaceFileW(L"cx-copy.txt", L"cx-temp.txt", L"cx-copy.txt", 0, NULL, NULL) || GetLastError() != ERROR_UNABLE_TO_MOVE_REPLACEMENT ||
        ReplaceFileW(L"cx-copy.txt", L"cx-temp.txt", L"cx-temp.txt", 0, NULL, NULL) || GetLastError() != ERROR_UNABLE_TO_REMOVE_REPLACED ||
        ReplaceFileW(NULL, L"cx-temp.txt", NULL, 0, NULL, NULL) || GetLastError() != ERROR_INVALID_PARAMETER) ExitProcess(20);
    if (!DeleteFileA("cx-temp.txt")) ExitProcess(21);
    if (CreateHardLinkA("cx-link.txt", "cx-file.txt", NULL)) {
        if (!CreateHardLinkW(L"cx-link2.txt", L"cx-file.txt", NULL) ||
            !DeleteFileA("cx-link.txt") || !DeleteFileA("cx-link2.txt")) ExitProcess(11);
    } else if (GetLastError() != ERROR_NOT_SUPPORTED || CreateHardLinkW(L"cx-link2.txt", L"cx-file.txt", NULL) ||
               GetLastError() != ERROR_NOT_SUPPORTED) ExitProcess(12);
    if (!DeleteFileA("cx-copy.txt") || !DeleteFileA("cx-file.txt")) ExitProcess(13);
    ExitProcess(0);
}
