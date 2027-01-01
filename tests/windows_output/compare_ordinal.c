/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <stdio.h>
static int t(const WCHAR *a, int n, const WCHAR *b, int m, BOOL i) {
    SetLastError(7);
    int r = CompareStringOrdinal(a, n, b, m, i);
    printf("%d/%lu ", r, GetLastError());
    return r;
}
int main(void) {
    SetErrorMode(0x8007);
    const WCHAR z[] = {'a', 0, 'b', 0}, y[] = {'a', 0, 'c', 0};
    t(L"abc", -1, L"ABC", -1, 0);
    t(L"abc", -1, L"ABC", -1, 1);
    t(L"abc", 2, L"abd", 2, 0);
    t(L"abc", -1, L"ab", -1, 1);
    t(L"", -1, L"a", -1, 0);
    t(L"", 0, L"", 0, 0);
    t(0, 0, L"", 0, 0);
    t(0, -1, L"a", -1, 0);
    t(L"a", -1, 0, -1, 0);
    t(0, 0, 0, 0, 0);
    t(L"a", -2, L"a", -1, 0);
    t(L"a", 1, L"a", -5, 0);
    t(z, 3, y, 3, 0);
    t(z, -1, y, -1, 0);
    t(z, 3, y, 1, 1);
    t(L"a", -1, L"b", 1, 2);
    t(L"a", 1, L"A", 1, 2);
    t(L"_", 1, L"a", 1, 1);
    t(L"_", 1, L"A", 1, 0);
    t(L"[", 1, L"b", 1, 1);
    t(L"\xd800\xdc00", 2, L"\xffff", 1, 0);
    t(L"\xdf", 1, L"ss", 2, 1);
    puts("");
    unsigned h = 0, n = 0;
    for (unsigned a = 1; a < 65536; a += a < 0x600 ? 1 : 37) {
        WCHAR c = (WCHAR)a;
        WCHAR u = (WCHAR)(size_t)CharUpperW((LPWSTR)(size_t)a);
        int r = CompareStringOrdinal(&c, 1, &u, 1, TRUE);
        if (r != 2) {
            ++n;
            if (n < 40)
                printf("%x>%x ", a, u);
        }
        h = h * 31 + r;
        WCHAR k = 0x100;
        int q = CompareStringOrdinal(&c, 1, &k, 1, TRUE);
        h = h * 31 + q;
    }
    printf("\n%u %08x\n", n, h);
    /* the folded value of each character, by binary search against fixed points */
    unsigned f = 0, cnt = 0;
    for (unsigned a = 1; a < 65536; a += a < 0x200 ? 1 : 997) {
        WCHAR c = (WCHAR)a;
        unsigned lo = 0, hi = 65535;
        while (lo < hi) {
            unsigned m = (lo + hi) / 2;
            WCHAR k = (WCHAR)m; /* k itself folds: only use folded k */
            int r = CompareStringOrdinal(&c, 1, &k, 1, FALSE);
            if (r == 1 || r == 2)
                hi = m;
            else
                lo = m + 1;
        }
        f = f * 31 + lo;
        for (unsigned d = a > 0x300 ? a - 0x60 : 0; d < a + 0x60 && d < 65536; ++d) {
            WCHAR k = (WCHAR)d;
            if (d != a && CompareStringOrdinal(&c, 1, &k, 1, TRUE) == 2) {
                ++cnt;
                f = f * 33 + a * 7 + d;
            }
        }
    }
    printf("%u %08x\n", cnt, f);
    return 0;
}
