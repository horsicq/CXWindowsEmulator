#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0600
#include <windows.h>

static CRITICAL_SECTION lock;
static CONDITION_VARIABLE cond;
static int ready;

static DWORD WINAPI worker(void *arg)
{
    Sleep(50);
    EnterCriticalSection(&lock);
    ready = 1;
    if (arg) {
        WakeAllConditionVariable(&cond);
        Sleep(5);
        ready = 2;
    }
    LeaveCriticalSection(&lock);
    if (!arg) WakeConditionVariable(&cond);
    return 0;
}

void entry(void)
{
    InitializeCriticalSection(&lock);
    InitializeConditionVariable(&cond);
    EnterCriticalSection(&lock);
    for (int i = 0; i < 2; ++i) {
        HANDLE thread;
        ready = 0;
        thread = CreateThread(NULL, 0, worker, i ? &lock : NULL, 0, NULL);
        if (!thread) ExitProcess(1);
        while (!ready) {
            if (!SleepConditionVariableCS(&cond, &lock, 2000)) ExitProcess(2);
        }
        if (ready != i + 1 || lock.RecursionCount != 1) ExitProcess(3);
        if (WaitForSingleObject(thread, 2000) != WAIT_OBJECT_0) ExitProcess(4);
        CloseHandle(thread);
    }
    if (SleepConditionVariableCS(&cond, &lock, 10) || GetLastError() != ERROR_TIMEOUT) ExitProcess(5);
    if (lock.RecursionCount != 1 || !TryEnterCriticalSection(&lock) || lock.RecursionCount != 2) ExitProcess(6);
    LeaveCriticalSection(&lock);
    LeaveCriticalSection(&lock);
    DeleteCriticalSection(&lock);
    ExitProcess(0);
}
