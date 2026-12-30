/* A program that imports more DLLs than the emulator once had room for. */
#include <winsock2.h>
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <imm.h>
#include <iphlpapi.h>
#include <lmcons.h>
#include <lmapibuf.h>
#include <mmsystem.h>
#include <ole2.h>
#include <powrprof.h>
#include <psapi.h>
#include <rpc.h>
#include <setupapi.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <stdio.h>
#include <string.h>
#include <urlmon.h>
#include <userenv.h>
#include <uxtheme.h>
#include <wincrypt.h>
#include <wininet.h>
#include <winspool.h>
#include <wtsapi32.h>

#define USE(module, name) {module, (const void *)&name}
static const struct { const char *module; const void *function; } imports[] = {
    USE("user32.dll", GetDC), USE("gdi32.dll", CreatePen), USE("advapi32.dll", RegCloseKey), USE("shell32.dll", ShellExecuteA),
    USE("ole32.dll", OleInitialize), USE("oleaut32.dll", SysFreeString), USE("comctl32.dll", InitCommonControlsEx),
    USE("comdlg32.dll", GetOpenFileNameA), USE("version.dll", VerQueryValueA), USE("winmm.dll", timeGetTime), USE("ws2_32.dll", WSACleanup),
    USE("shlwapi.dll", PathFindFileNameA), USE("setupapi.dll", SetupDiDestroyDeviceInfoList), USE("iphlpapi.dll", GetAdaptersInfo),
    USE("crypt32.dll", CertCloseStore), USE("bcrypt.dll", BCryptGenRandom), USE("userenv.dll", UnloadUserProfile),
    USE("winspool.drv", ClosePrinter), USE("mpr.dll", WNetGetConnectionA), USE("imm32.dll", ImmGetContext), USE("wininet.dll", InternetCloseHandle),
    USE("urlmon.dll", URLDownloadToFileA), USE("rpcrt4.dll", UuidCreate), USE("uxtheme.dll", CloseThemeData), USE("dwmapi.dll", DwmFlush),
    USE("msimg32.dll", AlphaBlend), USE("netapi32.dll", NetApiBufferFree), USE("wtsapi32.dll", WTSFreeMemory),
    USE("powrprof.dll", SetSuspendState),
};

int main(void)
{
    const size_t count = sizeof(imports) / sizeof(imports[0]);
    HMODULE modules[128];
    DWORD bytes = 0;
    char path[MAX_PATH];
    size_t i, k;
    if (!EnumProcessModules(GetCurrentProcess(), modules, sizeof(modules), &bytes) || bytes / sizeof(HMODULE) < count) {
        printf("module list has %lu entries\n", (unsigned long)(bytes / sizeof(HMODULE)));
        return 1;
    }
    for (i = 0; i < count; ++i) {
        HMODULE module = GetModuleHandleA(imports[i].module);
        if (!module || !imports[i].function || !GetModuleFileNameA(module, path, sizeof(path)) || !StrStrIA(path, imports[i].module)) {
            printf("%s is not loaded\n", imports[i].module);
            return 2;
        }
        for (k = 0; k < i; ++k)
            if (GetModuleHandleA(imports[k].module) == module || imports[k].function == imports[i].function) {
                printf("%s and %s share an address\n", imports[k].module, imports[i].module);
                return 3;
            }
    }
    if (lstrcmpA(PathFindFileNameA("C:\\a\\b.txt"), "b.txt") || !timeGetTime()) return 4;
    puts("ok");
    return 0;
}
