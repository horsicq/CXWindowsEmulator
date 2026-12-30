#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    static const char *const names[] = {"gdiplus", "uxtheme", "msimg32", "wtsapi32", "opengl32",
                                        "ddraw", "dsound", "d3d9", "msi", "riched20"};
    static const WCHAR *const wide[] = {L"GdiPlus.DLL", L"UxTheme.dll", L"MSIMG32.DLL", L"WTSAPI32.dll",
                                        L"OpenGL32.dll", L"DDraw.dll", L"DSound.dll", L"D3D9.dll", L"MSI.dll", L"Riched20.dll"};

    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        HMODULE handle = LoadLibraryA(names[i]);
        if (!handle) ExitProcess(10 + i);
        if (LoadLibraryW(wide[i]) != handle || GetModuleHandleA(names[i]) != handle) ExitProcess(20 + i);
        if (i == 0 && !GetProcAddress(handle, "GdiplusStartup")) ExitProcess(30);
        if (!FreeLibrary(handle) || !FreeLibrary(handle)) ExitProcess(40 + i);
    }
    if (LoadLibraryA("cx-absent-module")) ExitProcess(50);
    ExitProcess(0);
}
