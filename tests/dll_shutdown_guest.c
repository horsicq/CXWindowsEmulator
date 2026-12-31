#define API __declspec(dllimport)
API unsigned char __stdcall RtlDllShutdownInProgress(void);

#ifdef BUILD_DLL
API void *__stdcall CreateFileA(const char *, unsigned, unsigned, void *, unsigned, unsigned, void *);
API int __stdcall WriteFile(void *, const void *, unsigned, unsigned *, void *);
API int __stdcall CloseHandle(void *);

int __stdcall DllMain(void *module, unsigned reason, void *reserved)
{
    (void)module;
    if (reason == 1) return !RtlDllShutdownInProgress();
    if (reason == 0) {
        /* Process termination supplies a non-null reserved pointer. Record
         * both detach results since the loader ignores the return value. */
        char value = '0' + RtlDllShutdownInProgress();
        void *file = CreateFileA(reserved ? "exit.txt" : "free.txt", 0x40000000u, 0, 0, 2, 0, 0);
        unsigned written;
        WriteFile(file, &value, 1, &written, 0);
        CloseHandle(file);
    }
    return 1;
}
#else
API void __stdcall ExitProcess(unsigned);
API void *__stdcall LoadLibraryA(const char *);
API int __stdcall FreeLibrary(void *);
API void *__stdcall GetModuleHandleA(const char *);
API void *__stdcall GetProcAddress(void *, const char *);

void entry(void)
{
    if (RtlDllShutdownInProgress()) ExitProcess(1);
    const char *name = "RtlDllShutdownInProgress";
    if (GetProcAddress(GetModuleHandleA("ntdll.dll"), name) != (void *)RtlDllShutdownInProgress ||
        GetProcAddress(GetModuleHandleA("kernel32.dll"), name)) ExitProcess(2);
    void *dll = LoadLibraryA("probe.dll");
    if (!dll || !FreeLibrary(dll) || RtlDllShutdownInProgress()) ExitProcess(3);
    if (!LoadLibraryA("probe.dll") || RtlDllShutdownInProgress()) ExitProcess(4);
    ExitProcess(0);
}
#endif
