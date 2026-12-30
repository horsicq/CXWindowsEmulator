#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0602
#include <windows.h>

static INIT_ONCE once = INIT_ONCE_STATIC_INIT, retry = INIT_ONCE_STATIC_INIT;
static SYNCHRONIZATION_BARRIER barrier;
static DWORD runs, attempts, winners[8];

static BOOL CALLBACK initialize(PINIT_ONCE object, PVOID parameter, PVOID *ctx)
{
    if (object != &once || parameter != &runs) ExitProcess(1);
    Sleep(1);
    ++runs;
    if (ctx) *ctx = &runs;
    return TRUE;
}

static BOOL CALLBACK try_again(PINIT_ONCE object, PVOID parameter, PVOID *ctx)
{
    if (object != &retry || parameter) ExitProcess(2);
    (void)ctx;
    return ++attempts > 1;
}

static DWORD WINAPI worker(LPVOID context)
{
    PVOID result = NULL;
    (void)context;
    if (!InitOnceExecuteOnce(&once, initialize, &runs, &result) || result != &runs || runs != 1) return 3;
    for (int i = 0; i < 8; ++i) {
        if (EnterSynchronizationBarrier(&barrier, i & 1 ? SYNCHRONIZATION_BARRIER_FLAGS_BLOCK_ONLY : 0)) ++winners[i];
    }
    return 0;
}

void entry(void)
{
    HANDLE workers[4];
    DWORD code;
    BOOL pending;
    PVOID result = NULL;
    if (InitOnceExecuteOnce(&retry, try_again, NULL, NULL) || !InitOnceExecuteOnce(&retry, try_again, NULL, NULL) ||
        !InitOnceExecuteOnce(&retry, try_again, NULL, NULL) || attempts != 2) ExitProcess(4);
    if (!InitializeSynchronizationBarrier(&barrier, 4, -1)) ExitProcess(5);
    for (int i = 0; i < 4; ++i) workers[i] = CreateThread(NULL, 0, worker, NULL, 0, NULL);
    if (WaitForMultipleObjects(4, workers, TRUE, INFINITE) != WAIT_OBJECT_0) ExitProcess(6);
    for (int i = 0; i < 4; ++i) {
        if (!GetExitCodeThread(workers[i], &code) || code != 0) ExitProcess(7);
        CloseHandle(workers[i]);
    }
    if (!DeleteSynchronizationBarrier(&barrier)) ExitProcess(8);
    for (int i = 0; i < 8; ++i) if (winners[i] != 1) ExitProcess(9);
    if (!InitOnceExecuteOnce(&once, initialize, &runs, NULL) || runs != 1) ExitProcess(10);
    if (!InitOnceBeginInitialize(&once, INIT_ONCE_CHECK_ONLY, &pending, &result) || pending || result != &runs)
        ExitProcess(11);
    ExitProcess(0);
}
