#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#define PSAPI_VERSION 2
#include <windows.h>
#include <psapi.h>

static void check(HANDLE process, HANDLE job, int finished)
{
    FILETIME created, exited, kernel, user, again;
    PROCESS_MEMORY_COUNTERS_EX memory;
    static char path[300];
    static WCHAR wide[300];
    DWORD length = 300, n = 300;
    BOOL assigned;
    if (!QueryFullProcessImageNameA(process, 0, path, &length) || length < 4 || path[length]) ExitProcess(1);
    if (!QueryFullProcessImageNameW(process, 0, wide, &n) || n != length || wide[n]) ExitProcess(2);
    n = 2;
    if (QueryFullProcessImageNameW(process, 0, wide, &n) || GetLastError() != ERROR_INSUFFICIENT_BUFFER) ExitProcess(3);
    if (!GetProcessTimes(process, &created, &exited, &kernel, &user) || !created.dwHighDateTime ||
        (finished && !exited.dwHighDateTime)) ExitProcess(4);
    if (!GetProcessTimes(process, &again, &exited, &kernel, &user) ||
        again.dwLowDateTime != created.dwLowDateTime || again.dwHighDateTime != created.dwHighDateTime) ExitProcess(5);
    if (!GetProcessMemoryInfo(process, (PROCESS_MEMORY_COUNTERS *)&memory, sizeof(memory)) ||
        !memory.WorkingSetSize || memory.PeakWorkingSetSize < memory.WorkingSetSize || !memory.PrivateUsage ||
        memory.cb != sizeof(memory)) ExitProcess(6);
    if (!GetProcessMemoryInfo(process, (PROCESS_MEMORY_COUNTERS *)&memory, sizeof(PROCESS_MEMORY_COUNTERS)) ||
        memory.cb != sizeof(PROCESS_MEMORY_COUNTERS) || GetProcessMemoryInfo(process, (PROCESS_MEMORY_COUNTERS *)&memory, 0))
        ExitProcess(7);
    if (!finished && !AssignProcessToJobObject(job, process)) ExitProcess(8);
    if (!IsProcessInJob(process, job, &assigned) || !assigned) ExitProcess(9);
    if (!IsProcessInJob(process, NULL, &assigned) || !assigned) ExitProcess(10);
}

void entry(void)
{
    static char image[MAX_PATH], cmd[] = "!child";
    static PROCESS_INFORMATION pi;
    static STARTUPINFOA startup;
    BOOL assigned;
    if (*GetCommandLineA() == '!') ExitProcess(7);
    HANDLE job = CreateJobObjectA(NULL, "cx-job");
    HANDLE second = CreateJobObjectW(NULL, L"cx-job");
    if (!job || !second || GetLastError() != ERROR_ALREADY_EXISTS) ExitProcess(11);
    startup.cb = sizeof(startup);
    if (!GetModuleFileNameA(NULL, image, sizeof(image)) ||
        !CreateProcessA(image, cmd, NULL, NULL, FALSE, CREATE_SUSPENDED, NULL, NULL, &startup, &pi)) ExitProcess(12);
    if (!IsProcessInJob(pi.hProcess, job, &assigned) || assigned) ExitProcess(13);
    check(GetCurrentProcess(), job, 0);
    check(pi.hProcess, second, 0);
    if (ResumeThread(pi.hThread) != 1 || WaitForSingleObject(pi.hProcess, INFINITE) != WAIT_OBJECT_0) ExitProcess(14);
    CloseHandle(second);
    check(pi.hProcess, job, 1);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    CloseHandle(job);
    ExitProcess(0);
}
