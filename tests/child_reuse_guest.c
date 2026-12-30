#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static char image[MAX_PATH];

static void start(PROCESS_INFORMATION *pi, DWORD flags)
{
    static STARTUPINFOA startup;
    static char command[] = "!child";
    startup.cb = sizeof(startup);
    if (!CreateProcessA(image, command, NULL, NULL, FALSE, flags, NULL, NULL, &startup, pi)) ExitProcess(1);
}

static DWORD finish(PROCESS_INFORMATION *pi)
{
    DWORD code;
    HANDLE copy;
    if (WaitForSingleObject(pi->hProcess, INFINITE) != WAIT_OBJECT_0 ||
        !GetExitCodeProcess(pi->hProcess, &code) || code != 7) ExitProcess(2);
    if (!DuplicateHandle(GetCurrentProcess(), pi->hProcess, GetCurrentProcess(), &copy, 0, FALSE, DUPLICATE_SAME_ACCESS)) ExitProcess(3);
    if (!CloseHandle(pi->hProcess) || !CloseHandle(pi->hThread)) ExitProcess(4);
    if (!GetExitCodeProcess(copy, &code) || code != 7 || !CloseHandle(copy)) ExitProcess(5);
    if (OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, pi->dwProcessId)) ExitProcess(6);
    return code;
}

void entry(void)
{
    PROCESS_INFORMATION workers[3];
    DWORD i, sum = 0;
    if (*GetCommandLineA() == '!') ExitProcess(7);
    if (!GetModuleFileNameA(NULL, image, sizeof(image))) ExitProcess(8);
    for (i = 0; i < 200; ++i) {
        start(&workers[0], 0);
        sum += finish(&workers[0]);
        if (i == 19 && sum != 140) ExitProcess(9);
    }
    if (sum != 1400) ExitProcess(10);
    for (i = 0; i < 3; ++i) start(&workers[i], CREATE_SUSPENDED);
    for (i = 0; i < 3; ++i) if (ResumeThread(workers[i].hThread) != 1) ExitProcess(11);
    for (i = 0; i < 3; ++i) sum += finish(&workers[i]);
    ExitProcess(sum == 1421 ? 0 : 12);
}
