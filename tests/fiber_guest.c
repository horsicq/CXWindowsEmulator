#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>

static void *main_fiber;
static int ticks, cleanup, caught;
static DWORD slot;

static void WINAPI dispose(void *value)
{
    if (value == &ticks) ++cleanup;
}

static void WINAPI worker(void *context)
{
    if (GetFiberData() != context || GetCurrentFiber() == main_fiber) ExitProcess(30);
    if (context != &ticks || FlsGetValue(slot) || !FlsSetValue(slot, context) || !IsThreadAFiber()) ExitProcess(3);
#if defined(_MSC_VER)
    __try { RaiseException(0xe0001234, 0, 0, NULL); }
    __except (EXCEPTION_EXECUTE_HANDLER) { ++caught; }
#endif
    for (;;) {
        if (FlsGetValue(slot) != context) ExitProcess(4);
        ++ticks;
        SwitchToFiber(main_fiber);
    }
}

void entry(void)
{
    for (int extended = 0; extended < 2; ++extended) {
        if (IsThreadAFiber()) ExitProcess(1);
        slot = FlsAlloc(dispose);
        if (slot == FLS_OUT_OF_INDEXES || !FlsSetValue(slot, &cleanup)) ExitProcess(2);
        main_fiber = extended ? ConvertThreadToFiberEx(&cleanup, 1) : ConvertThreadToFiber(NULL);
        if (!main_fiber || !IsThreadAFiber() || FlsGetValue(slot) != &cleanup) ExitProcess(5);
        void *child = extended ? CreateFiberEx(8192, 262144, 1, worker, &ticks) : CreateFiber(0, worker, &ticks);
        if (!child) ExitProcess(6);
        for (int i = 0; i < 20; ++i) SwitchToFiber(child);
        if (ticks != 20 * (extended + 1) || FlsGetValue(slot) != &cleanup) ExitProcess(7);
        /* Exercise both cleanup routes with a dormant fiber. */
        if (extended && !FlsFree(slot)) ExitProcess(8);
        DeleteFiber(child);
        if (cleanup != extended + 1) ExitProcess(9);
        if (!ConvertFiberToThread() || IsThreadAFiber()) ExitProcess(10);
        if (!extended && (FlsGetValue(slot) != &cleanup || !FlsFree(slot))) ExitProcess(11);
    }
#if defined(_MSC_VER)
    if (caught != 2) ExitProcess(12);
#else
    (void)caught;
#endif
    ExitProcess(0);
}
