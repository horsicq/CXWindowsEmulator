/* A TLS callback ends the only thread before the entry point runs. Real Windows
 * ends the process when its loader threads have ended, too. */
#include <windows.h>

static void NTAPI callback(void *module, DWORD reason, void *reserved)
{
    (void)module; (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) ExitThread(0);
}

#ifdef _WIN64
#pragma comment(linker, "/INCLUDE:_tls_used")
#pragma comment(linker, "/INCLUDE:tls_callback")
#pragma const_seg(".CRT$XLB")
EXTERN_C const PIMAGE_TLS_CALLBACK tls_callback;
const PIMAGE_TLS_CALLBACK tls_callback = callback;
#pragma const_seg()
#else
#pragma comment(linker, "/INCLUDE:__tls_used")
#pragma comment(linker, "/INCLUDE:_tls_callback")
#pragma data_seg(".CRT$XLB")
EXTERN_C PIMAGE_TLS_CALLBACK tls_callback = callback;
#pragma data_seg()
#endif

int main(void) { return 3; }
