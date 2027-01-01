/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <stdio.h>
typedef HRESULT(WINAPI *G)(USHORT, DWORD *);
typedef HRESULT(WINAPI *S)(USHORT, BOOL *);
int main(void) {
    SetErrorMode(0x8007);
    HMODULE k = GetModuleHandleA("kernel32");
    G g = (G)GetProcAddress(k, "GetMachineTypeAttributes");
    S s = (S)GetProcAddress(k, "IsWow64GuestMachineSupported");
    printf("%d %d\n", !!g, !!s);
    USHORT m[] = {0, 0x14c, 0x8664, 0xaa64, 0x1c4, 0x1c0, 0x200, 0xffff, 0x1234};
    for (int i = 0; i < 9; ++i) {
        if (g) {
            DWORD v = 0x77;
            SetLastError(7);
            HRESULT h = g(m[i], &v);
            DWORD e = GetLastError();
            printf("%x %08lx %lx %lu\n", m[i], h, v, e);
        }
        if (s) {
            BOOL b = 7;
            HRESULT h = s(m[i], &b);
            printf("  guest %08lx %d\n", h, b);
        }
    }
    typedef BOOL(WINAPI * P)(HANDLE, USHORT *, USHORT *);
    P p = (P)GetProcAddress(k, "IsWow64Process2");
    printf("%d\n", !!p);
    USHORT a = 7, b = 7;
    int r;
    SetLastError(7);
    r = p(GetCurrentProcess(), &a, &b);
    printf("%d %x %x %lu\n", r, a, b, GetLastError());
    a = 7;
    r = p(GetCurrentProcess(), &a, 0);
    printf("%d %x %lu\n", r, a, GetLastError());
    b = 7;
    r = p((HANDLE)(size_t)0x4321, &a, &b);
    printf("%d %x %x %lu\n", r, a, b, GetLastError());
    return 0;
}
