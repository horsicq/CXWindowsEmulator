/* SPDX-License-Identifier: MIT */
/* Order and sort keys of the Latin characters, and of some strings. */
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
static DWORD fl;
static int cmp(const void *a, const void *b) { return CompareStringW(0x409, fl, (const wchar_t *)a, 1, (const wchar_t *)b, 1) - 2; }
static void key(const wchar_t *s) {
    unsigned char k[200];
    int i, n = LCMapStringW(0x409, LCMAP_SORTKEY | fl, s, -1, (wchar_t *)k, 200);
    for (i = 0; i < (int)wcslen(s); i++)
        printf("%04x ", s[i]);
    printf(":");
    for (i = 0; i < n; i++)
        printf(" %02x", k[i]);
    puts("");
}
int main(void) {
    wchar_t c[400];
    int i, n, m;
    const wchar_t *t[] = {L"e\x301", L"\xe9", L"e",    L"E",      L"\xc9",     L"\xe9t\xe9", L"ete",         L"\xe9te", L"et\xe9",
                          L"\xdf",   L"ss",   L"\xe6", L"ae",     L"\xc6",     L"\x1ed7",    L"o\x302\x303", L"co-op",  L"coop",
                          L"a'b",    L"a b",  L"\xad", L"a\xadz", L"a\x200dz", L"\x301",     L"a\x0001z",    L"\xff21", L"\xfdd0"};
    for (m = 0; m < 2; m++) {
        fl = m ? SORT_STRINGSORT : 0;
        n = 0;
        for (i = 1; i < 0x180; i++)
            c[n++] = (wchar_t)i;
        qsort(c, n, 2, cmp);
        printf("order %d\n", m);
        for (i = 0; i < n; i++) {
            printf("%s%04x", i ? (cmp(c + i - 1, c + i) ? " < " : " = ") : "", c[i]);
        }
        puts("");
    }
    for (m = 0; m < 2; m++) {
        fl = m ? SORT_STRINGSORT : 0;
        printf("keys %d\n", m);
        for (i = 9; i < 0x180; i++) {
            wchar_t s[2] = {(wchar_t)i, 0};
            key(s);
        }
    }
    fl = 0;
    puts("strings");
    for (i = 0; i < (int)(sizeof t / sizeof *t); i++)
        key(t[i]);
    return 0;
}
