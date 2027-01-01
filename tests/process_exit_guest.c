/* Every step of a thread, DLL and process exit, with the answer of
 * RtlDllShutdownInProgress. process_exit.cmake holds the output of Windows 11. */
#include <stdlib.h>
#include <windows.h>

typedef BOOLEAN (NTAPI *down)(void);
static down query;
static void say(const char *who, int reason)
{
    char line[96]; DWORD n; int used;
    if (!query) query = (down)GetProcAddress(GetModuleHandleA("ntdll.dll"), "RtlDllShutdownInProgress");
    used = wsprintfA(line, "%s %d down %d\r\n", who, reason, query() != 0);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), line, used, &n, 0);
}

#ifdef BUILD_DLL
static DWORD slot; static void NTAPI fls(void *p) { say("dll-fls", (int)(INT_PTR)p); }
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, void *r)
{
    if (reason == DLL_PROCESS_ATTACH) { slot = FlsAlloc(fls); FlsSetValue(slot, (void *)2); }
    say(r ? "dll-static-or-exit" : "dll", reason);
    if (reason == DLL_PROCESS_DETACH) { say("dll-getfls", (int)(INT_PTR)FlsGetValue(slot)); if (!r) FlsFree(slot); }
    return TRUE;
}
#else
static void NTAPI fls(void *p) { say("exe-fls", (int)(INT_PTR)p); }
static void NTAPI tls(void *h, DWORD reason, void *r) { say("exe-tls", reason); }
#ifdef _WIN64
#pragma comment(linker, "/INCLUDE:_tls_used")
#pragma comment(linker, "/INCLUDE:cb")
#pragma const_seg(".CRT$XLB")
EXTERN_C const PIMAGE_TLS_CALLBACK cb; const PIMAGE_TLS_CALLBACK cb = tls;
#pragma const_seg()
#else
#pragma comment(linker, "/INCLUDE:__tls_used")
#pragma comment(linker, "/INCLUDE:_cb")
#pragma data_seg(".CRT$XLB")
EXTERN_C PIMAGE_TLS_CALLBACK cb; PIMAGE_TLS_CALLBACK cb = tls;
#pragma data_seg()
#endif
#ifdef BUILD_ENTRY
static DWORD WINAPI late(void *p) { say("late", 0); Sleep(300); say("late", 1); return 6; }
/* The entry point of a program without a C library returns. */
int __stdcall go(void *peb)
{
    DWORD s = FlsAlloc(fls);
    CloseHandle(CreateThread(0, 0, late, 0, 0, 0));
    Sleep(100);
    FlsSetValue(s, (void *)1);
    say("loaded", LoadLibraryA("process_exit.dll") != 0);
    return 5;
}
#else
static void bye(void) { say("atexit", 0); }
static DWORD WINAPI work(void *p) { FlsSetValue((DWORD)(INT_PTR)p, (void *)5); say("thread", 0); return 0; }
static int viaexit; static HANDLE running;
static DWORD WINAPI last(void *p) { SetEvent(running); Sleep(200); say("last", 0); if (viaexit) ExitThread(13); return 12; }
int main(int n, char **v)
{
    static const char dll[] = "process_exit.dll";
    const char *mode = n > 1 ? v[1] : "r";
    DWORD s, s2; HMODULE h; HANDLE t;
    s = FlsAlloc(fls);
    FlsSetValue(s, (void *)1); atexit(bye); say("main", 0);
    t = CreateThread(0, 0, work, (void *)(INT_PTR)s, 0, 0); WaitForSingleObject(t, INFINITE);
    h = LoadLibraryA(dll); FreeLibrary(h); say("freed", 0);
    s2 = FlsAlloc(fls); FlsSetValue(s2, (void *)3); FlsFree(s2);
    h = LoadLibraryA(dll); say("loaded", h != 0);
    if (*mode == 'x') ExitProcess(7);
    if (*mode == 't') TerminateProcess(GetCurrentProcess(), 8);
    if (*mode == 'e') ExitThread(9);
    if (*mode == 'f') FreeLibraryAndExitThread(h, 10);
    if (*mode == 'w' || *mode == 'W') {
        viaexit = *mode == 'W';
        running = CreateEventA(0, 1, 0, 0);
        CloseHandle(CreateThread(0, 0, last, 0, 0, 0));
        WaitForSingleObject(running, INFINITE);
        ExitThread(11);
    }
    return 6;
}
#endif
#endif
