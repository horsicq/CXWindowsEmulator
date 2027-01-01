/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <stdio.h>
typedef LONG(WINAPI *G)(void *, PUCHAR, ULONG, ULONG);
int main(void) {
    SetErrorMode(0x8007);
    char p[300];
    GetSystemDirectoryA(p, 260);
    strcat(p, "\\bcrypt.dll");
    HMODULE a = LoadLibraryA("bcrypt.dll");
    printf("name %d %lu\n", !!a, a ? 0 : GetLastError());
    HMODULE b = LoadLibraryExA("bcrypt.dll", 0, 0x800);
    printf("system32 flag %d %lu\n", !!b, b ? 0 : GetLastError());
    HMODULE c = LoadLibraryA(p);
    printf("path %d %lu\n", !!c, c ? 0 : GetLastError());
    HMODULE d = LoadLibraryExA(p, 0, 8);
    printf("altered %d %lu\n", !!d, d ? 0 : GetLastError());
    if (!c)
        return 1;
    G g = (G)GetProcAddress(c, "BCryptGenRandom");
    printf("proc %d\n", !!g);
    if (!g)
        return 2;
    UCHAR x[64] = {0};
    int n = 0;
    printf("%08lx ", g(0, x, 64, 2));
    for (int i = 0; i < 64; ++i)
        n += !!x[i];
    printf("%d\n", n > 40);
    printf("%08lx %08lx %08lx %08lx %08lx %08lx %08lx\n", g(0, x, 64, 0), g(0, 0, 4, 2), g(0, x, 0, 2), g(0, 0, 0, 2),
           g((void *)(size_t)0x1234, x, 4, 2), g(0, x, 4, 1), g(0, x, 4, 3));
    printf("%08lx %08lx %08lx\n", g(0, x, 4, 0x10), g(0, x, 4, 6), g((void *)(size_t)0x81, x, 4, 0));
    for (int i = 0; i < 32; ++i)
        printf("%d:%08lx/%08lx ", i, g(0, x, 4, 1u << i), g(0, x, 4, 2 | 1u << i));
    puts("");
    printf("%08lx %08lx\n", g((void *)(size_t)0x81, 0, 4, 0), g((void *)(size_t)0x81, x, 4, 4));
    typedef LONG(WINAPI * O)(void **, LPCWSTR, LPCWSTR, ULONG);
    typedef LONG(WINAPI * C)(void *, ULONG);
    O o = (O)GetProcAddress(c, "BCryptOpenAlgorithmProvider");
    C k = (C)GetProcAddress(c, "BCryptCloseAlgorithmProvider");
    void *h = 0;
    printf("open %08lx %d\n", o(&h, L"RNG", 0, 0), !!h);
    printf("%08lx %08lx %08lx %08lx %08lx %08lx\n", g(h, x, 4, 0), g(h, x, 4, 1), g(h, x, 4, 2), g(h, 0, 0, 0), g(h, x, 0, 0),
           g(h, x, 4, 4));
    printf("%08lx\n", k(h, 0));
    printf("open %08lx\n", o(&h, L"SHA256", 0, 0));
    printf("%08lx\n", g(h, x, 4, 0));
    k(h, 0);
    return 0;
}
