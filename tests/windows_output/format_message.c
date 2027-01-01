/* SPDX-License-Identifier: MIT */
/* System, module and caller texts of FormatMessage, its inserts and its line width. */
#include <stdio.h>
#include <windows.h>
static void P(const char *t, DWORD f, void *m, DWORD c, DWORD lang, DWORD_PTR *a, DWORD cap) {
    WCHAR b[400];
    char n[400];
    DWORD r, i;
    memset(b, 0, sizeof b);
    SetLastError(77);
    r = FormatMessageW(f, m, c, lang, b, cap, (va_list *)a);
    printf("%s W %lu %lu [", t, r, r ? 0 : GetLastError());
    for (i = 0; i < r; i++)
        printf(b[i] < 32 || b[i] > 126 ? "\\x%x" : "%c", b[i]);
    puts("]");
    if (a)
        return;
    memset(n, 0, 400);
    SetLastError(77);
    r = FormatMessageA(f, m, c, lang, n, cap, 0);
    printf("%s A %lu %lu [", t, r, r ? 0 : GetLastError());
    for (i = 0; i < r; i++)
        printf(n[i] < 32 || n[i] > 126 ? "\\x%x" : "%c", n[i] & 255);
    puts("]");
}
int main(void) {
    HMODULE k = GetModuleHandleA(0), h = GetModuleHandleA("user32.dll");
    DWORD_PTR a[2] = {(DWORD_PTR)L"one", (DWORD_PTR)L"two"};
    DWORD_PTR d[2] = {7, 42};
    P("sys", 0x1200, 0, 2, 0, 0, 400);
    P("sys wff", 0x12ff, 0, 2, 0, 0, 400);
    P("sys w20", 0x1214, 0, 2, 0, 0, 400);
    P("sys w5", 0x1205, 0, 2, 0, 0, 400);
    P("sys 193 ign", 0x1200, 0, 193, 0, 0, 400);
    P("sys 193 noarg", 0x1000, 0, 193, 0, 0, 400);
    P("sys 193", 0x3000, 0, 193, 0, a, 400);
    P("sys 317", 0x3000, 0, 317, 0, a, 400);
    P("sys none", 0x1200, 0, 0x2350, 0, 0, 400);
    P("sys small", 0x1200, 0, 2, 0, 0, 10);
    P("sys 9009", 0x1200, 0, 9009, 0, 0, 400);
    P("mod", 0x2800, k, 0x2350, 0, a, 400);
    P("mod null", 0x2800, 0, 0x2350, 0, a, 400);
    P("mod ign", 0x0a00, k, 0x2350, 0, 0, 400);
    P("mod ansi", 0x0a00, k, 0x2351, 0, 0, 400);
    P("mod lines", 0x2800, k, 0x2352, 0, d, 400);
    P("mod w", 0x28ff, k, 0x2352, 0, d, 400);
    P("mod w12", 0x280c, k, 0x2352, 0, d, 400);
    P("mod tab", 0x0a00, k, 0x40002712, 0, 0, 400);
    P("mod none", 0x0a00, k, 0x9999, 0, 0, 400);
    P("mod+sys own", 0x1a00, k, 5, 0, 0, 400);
    P("mod+sys sys", 0x1a00, k, 2, 0, 0, 400);
    P("mod+sys none", 0x1a00, k, 0x9999, 0, 0, 400);
    P("mod lang", 0x0a00, k, 5, 0x409, 0, 400);
    P("mod lang2", 0x0a00, k, 5, 0x407, 0, 400);
    P("user32", 0x0a00, h, 5, 0, 0, 400);
    P("mod bad", 0x0a00, (HMODULE)0x1234, 5, 0, 0, 400);
    P("none", 0x0200, 0, 5, 0, 0, 400);
    P("str+mod", 0x0c00, L"x", 5, 0, 0, 400);
    P("lang sys", 0x1200, 0, 2, 0x407, 0, 400);
    P("lang sys0", 0x1200, 0, 2, 0x809, 0, 400);
    {
        int w; /*widths*/
        for (w = 1; w < 48; w++) {
            P("fw", 0x400 | w, (void *)L"one two  three%n four   fivesixseven eight 9 ten eleven twelve", 0, 0, 0, 400);
            P("fx", 0x1000 | w, 0, 33, 0, 0, 400);
        }
    }
    return 0;
}
