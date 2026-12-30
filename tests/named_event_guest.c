#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    DWORD flags = 0;
    HANDLE first = CreateEventW(NULL, TRUE, FALSE, L"xxprobe_event");
    HANDLE second = OpenEventW(EVENT_ALL_ACCESS, FALSE, L"xxprobe_event");
    if (!first || !second || first == second) ExitProcess(1);
    if (!SetEvent(second) || WaitForSingleObject(first, 0) != WAIT_OBJECT_0) ExitProcess(2);
    if (OpenEventA(EVENT_ALL_ACCESS, FALSE, "xxprobe_event2") || GetLastError() != ERROR_FILE_NOT_FOUND) ExitProcess(3);
    if (OpenEventA(EVENT_ALL_ACCESS, FALSE, "XXPROBE_EVENT")) ExitProcess(4);
    if (!CloseHandle(first)) ExitProcess(5);
    HANDLE third = OpenEventA(EVENT_ALL_ACCESS, TRUE, "Local\\xxprobe_event");
    if (!third || !GetHandleInformation(third, &flags) || !(flags & HANDLE_FLAG_INHERIT)) ExitProcess(6);
    if (WaitForSingleObject(third, 0) != WAIT_OBJECT_0 || !ResetEvent(third) ||
        WaitForSingleObject(second, 0) != WAIT_TIMEOUT) ExitProcess(7);
    CloseHandle(second);
    CloseHandle(third);
    if (OpenEventW(EVENT_ALL_ACCESS, FALSE, L"xxprobe_event")) ExitProcess(8);

    first = CreateEventA(NULL, FALSE, TRUE, "auto");
    second = OpenEventW(SYNCHRONIZE, FALSE, L"auto");
    if (!first || !second || WaitForSingleObject(second, 0) != WAIT_OBJECT_0 ||
        WaitForSingleObject(first, 0) != WAIT_TIMEOUT) ExitProcess(9);
    CloseHandle(first);
    CloseHandle(second);

    first = CreateEventW(NULL, TRUE, FALSE, L"x\u03b1");
    second = OpenEventW(EVENT_MODIFY_STATE, FALSE, L"x\u03b1");
    if (!first || !second || OpenEventW(SYNCHRONIZE, FALSE, L"x\u03b2") ||
        !SetEvent(second) || WaitForSingleObject(first, 0) != WAIT_OBJECT_0) ExitProcess(10);
    CloseHandle(first);
    CloseHandle(second);
    ExitProcess(0);
}
