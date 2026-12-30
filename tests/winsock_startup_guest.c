#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winsock2.h>

typedef int (WINAPI *startup_fn)(WORD, WSADATA *);
static int test(const char *dll)
{
    WSADATA data;
    HMODULE module = LoadLibraryA(dll);
    if (!module) return 1;
    startup_fn startup = (startup_fn)GetProcAddress(module, "WSAStartup");
    if (!startup || startup(0x202, &data) != WSASYSNOTREADY) return 2;
    startup_fn by_number = (startup_fn)GetProcAddress(module, MAKEINTRESOURCEA(115));
    if (by_number != startup) return 3;
    if (by_number(0x202, &data) != WSASYSNOTREADY) return 4;
    return 0;
}
void entry(void)
{
    int error = test("ws2_32.dll");
    if (error) ExitProcess(error);
    error = test("wsock32.dll");
    ExitProcess(error ? error + 10 : 0);
}
