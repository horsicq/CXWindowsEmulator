#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>

static DWORD owner, callbacks;

static VOID CALLBACK tick(PVOID context, BOOLEAN timer)
{
    if (!timer || GetCurrentThreadId() == owner) ExitProcess(10);
    if (++callbacks == 3) SetEvent((HANDLE)context);
}

static DWORD WINAPI work(PVOID context)
{
    if (GetCurrentThreadId() == owner) ExitProcess(11);
    SetEvent((HANDLE)context);
    return 0;
}

void entry(void)
{
    LARGE_INTEGER delay;
    delay.QuadPart = -100000;
    HANDLE t = CreateWaitableTimerA(NULL, TRUE, "cx-timer");
    HANDLE other = OpenWaitableTimerW(SYNCHRONIZE, FALSE, L"cx-timer");
    if (!t || !other || !SetWaitableTimer(t, &delay, 0, NULL, NULL, FALSE) ||
        WaitForSingleObject(other, 1000) != WAIT_OBJECT_0 || WaitForSingleObject(t, 0) != WAIT_OBJECT_0) ExitProcess(1);
    CloseHandle(t);
    CloseHandle(other);
    t = CreateWaitableTimerW(NULL, FALSE, NULL);
    if (!t || !SetWaitableTimer(t, &delay, 10, NULL, NULL, FALSE) || WaitForSingleObject(t, 1000) != WAIT_OBJECT_0 ||
        WaitForSingleObject(t, 1000) != WAIT_OBJECT_0 || !CancelWaitableTimer(t) ||
        WaitForSingleObject(t, 50) != WAIT_TIMEOUT) ExitProcess(2);
    CloseHandle(t);
    owner = GetCurrentThreadId();
    HANDLE event = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (!QueueUserWorkItem(work, event, 0) || WaitForSingleObject(event, 1000) != WAIT_OBJECT_0) ExitProcess(3);
    HANDLE queue = CreateTimerQueue(), timer;
    if (!queue || !CreateTimerQueueTimer(&timer, queue, tick, event, 10, 10, 0)) ExitProcess(4);
    if (WaitForSingleObject(event, 1000) != WAIT_OBJECT_0 || callbacks < 3) ExitProcess(5);
    if (!DeleteTimerQueueEx(queue, INVALID_HANDLE_VALUE)) ExitProcess(6);
    DWORD previous = callbacks;
    Sleep(50);
    if (previous != callbacks) ExitProcess(7);
    callbacks = 2;
    if (!CreateTimerQueueTimer(&timer, NULL, tick, event, 1000, 0, 0) ||
        !ChangeTimerQueueTimer(NULL, timer, 1, 0) || WaitForSingleObject(event, 100) != WAIT_OBJECT_0 ||
        callbacks != 3 || !DeleteTimerQueueTimer(NULL, timer, INVALID_HANDLE_VALUE)) ExitProcess(8);
    CloseHandle(event);
    ExitProcess(0);
}
