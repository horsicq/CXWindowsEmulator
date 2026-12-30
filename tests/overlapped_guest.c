#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    static OVERLAPPED o;
    char data[4];
    DWORD n;
    HANDLE h = CreateFileA("cx-offset.bin", GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           CREATE_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (h == INVALID_HANDLE_VALUE || !WriteFile(h, "0123456789", 10, &n, NULL) || n != 10) ExitProcess(1);

    o.Offset = 2;
    o.hEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (!o.hEvent || !ReadFile(h, data, 3, &n, &o) || n != 3 ||
        data[0] != '2' || data[1] != '3' || data[2] != '4') ExitProcess(2);
    if (o.Internal || o.InternalHigh != 3 || WaitForSingleObject(o.hEvent, 0) != WAIT_OBJECT_0) ExitProcess(3);
    if (!ReadFile(h, data, 1, &n, NULL) || n != 1 || data[0] != '5') ExitProcess(4);
    o.Offset = 1;
    if (!WriteFile(h, "AB", 2, &n, &o) || n != 2 || o.InternalHigh != 2) ExitProcess(5);
    if (!ReadFile(h, data, 1, &n, NULL) || n != 1 || data[0] != '3') ExitProcess(6);
    if (!ReadFile(h, data, 2, NULL, &o) || data[0] != 'A' || data[1] != 'B') ExitProcess(7);
    o.Offset = 9;
    if (!ReadFile(h, data, 3, &n, &o) || n != 1 || data[0] != '9') ExitProcess(8);
    if (!ReadFile(h, data, 3, &n, NULL) || n != 0) ExitProcess(9);
    o.OffsetHigh = 1;
    n = 99;
    if (ReadFile(h, data, 1, &n, &o) || GetLastError() != ERROR_HANDLE_EOF || n != 0) ExitProcess(10);
    CloseHandle(o.hEvent);
    CloseHandle(h);

    /* Overlapped handles can omit the immediate result pointer. */
    h = CreateFileA("cx-result.bin", GENERIC_READ | GENERIC_WRITE, 0, NULL,
                    CREATE_ALWAYS, FILE_FLAG_OVERLAPPED | FILE_FLAG_DELETE_ON_CLOSE, NULL);
    o.Offset = o.OffsetHigh = 0;
    o.hEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (h == INVALID_HANDLE_VALUE || !o.hEvent) ExitProcess(11);
    if (!WriteFile(h, "abc", 3, NULL, &o) && GetLastError() != ERROR_IO_PENDING) ExitProcess(12);
    n = 0;
    if (!GetOverlappedResult(h, &o, &n, TRUE) || n != 3) ExitProcess(13);
    o.Offset = 1;
    if (!ReadFile(h, data, 3, NULL, &o) && GetLastError() != ERROR_IO_PENDING) ExitProcess(14);
    if (!GetOverlappedResult(h, &o, &n, TRUE) || n != 2 || data[0] != 'b' || data[1] != 'c') ExitProcess(15);
    n = 99;
    if (!GetOverlappedResult(h, &o, &n, FALSE) || n != 2) ExitProcess(16);
    o.Offset = 4;
    if (ReadFile(h, data, 1, NULL, &o)) ExitProcess(17);
    if (GetOverlappedResult(h, &o, &n, TRUE) || GetLastError() != ERROR_HANDLE_EOF || n) ExitProcess(18);
    o.Internal = 0x103; /* STATUS_PENDING */
    if (GetOverlappedResult(h, &o, &n, FALSE) || GetLastError() != ERROR_IO_INCOMPLETE) ExitProcess(19);
    CloseHandle(o.hEvent);
    CloseHandle(h);
    ExitProcess(0);
}
