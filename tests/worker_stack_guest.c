#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0602
#include <windows.h>

/* Define RESERVE to time just one stack size (in MiB). */
#ifdef RESERVE
#define REPEATS 256000
#else
#define REPEATS 8000
#endif

static DWORD WINAPI worker(LPVOID context)
{
    volatile DWORD items[64];
    ULONG_PTR low, high;
    DWORD i;
    GetCurrentThreadStackLimits(&low, &high);
    if (high - low != (SIZE_T)context || (ULONG_PTR)items < low || (ULONG_PTR)(items + 64) > high) return 1;
    for (i = 0; i < 64; ++i) items[i] = 0;
    for (i = 0; i < 64 * REPEATS; ++i) ++items[i & 63];
    for (i = 0; i < 64; ++i) if (items[i] != REPEATS) return 2;
    return 0;
}

void entry(void)
{
#ifdef RESERVE
    static const DWORD sizes[] = {RESERVE};
#else
    static const DWORD sizes[] = {1, 2, 16, 64};
#endif
    for (unsigned i = 0; i < sizeof(sizes) / sizeof(*sizes); ++i) {
        SIZE_T bytes = sizes[i] * 1024 * 1024;
        HANDLE thread = CreateThread(NULL, bytes, worker, (LPVOID)bytes, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
        DWORD code;
        if (!thread || WaitForSingleObject(thread, INFINITE) != WAIT_OBJECT_0 ||
            !GetExitCodeThread(thread, &code) || code || !CloseHandle(thread)) ExitProcess(i + 1);
    }
    ExitProcess(0);
}
