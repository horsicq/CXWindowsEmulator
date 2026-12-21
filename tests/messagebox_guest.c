#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    const UINT type = MB_YESNOCANCEL | MB_DEFBUTTON2;
#ifdef CX_MESSAGEBOX_ANSI
    int choice = MessageBoxA(NULL, "Choose Yes, No, or Cancel to test guest input.", "CX MessageBox test", type);
#else
    int choice = MessageBoxW(NULL, L"Choose Yes, No, or Cancel to test guest input.", L"CX MessageBox test", type);
#endif
    ExitProcess((UINT)choice);
}
