#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <shlwapi.h>

void entry(void)
{
#if defined(CX_UNKNOWN_STUB)
    PathIsNetworkPathA("x");
    ExitProcess(1); /* An unknown stdcall signature must stop at the call. */
#elif defined(_M_IX86) || defined(__i386__)
    static DWORD before, after;
#ifdef _MSC_VER
    __asm mov before, esp
#else
    __asm__ volatile ("movl %%esp,%0" : "=m"(before));
#endif
    PathMatchSpecA("abc.txt", "*.TXT");
    PathMatchSpecExA("abc.txt", "*.TXT", 0);
#ifdef _MSC_VER
    __asm mov after, esp
#else
    __asm__ volatile ("movl %%esp,%0" : "=m"(after));
#endif
    ExitProcess(before == after ? 0 : 1);
#else
    PathMatchSpecA("abc.txt", "*.TXT");
    PathMatchSpecExA("abc.txt", "*.TXT", 0);
    ExitProcess(0);
#endif
}
