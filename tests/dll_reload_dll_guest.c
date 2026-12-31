#include <windows.h>

#ifndef DLL_VALUE
#define DLL_VALUE 7
#endif

__declspec(dllexport) int value(void)
{
    return DLL_VALUE;
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    DWORD written = 0;
    (void)instance;
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), "A", 1, &written, NULL);
    } else if (reason == DLL_PROCESS_DETACH) {
        WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), "D", 1, &written, NULL);
    }
    return TRUE;
}
