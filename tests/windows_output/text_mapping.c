/* SPDX-License-Identifier: MIT */
/* LCMapString, FoldString and NormalizeString with strings and wrong arguments. */
#include <stdio.h>
#include <windows.h>
static void P(const char *t, int r, const wchar_t *o) {
    int i;
    printf("%s r%d e%lu", t, r, r ? 0 : GetLastError());
    for (i = 0; i < r && i < 40; i++)
        printf(" %04x", o[i]);
    puts("");
}
int main(void) {
    static const wchar_t *s[] = {L"hello wORLD foo-bar o'neil a1b x_y \x1c6x \x1c4Y \xdf"
                                 L"a",
                                 L"\x30ac\x30d1\x30fc\x3042\x304c\x3001",
                                 L"\xff76\xff9e\xff8a\xff9f\xff71 A1",
                                 L"\xfb01x\xfb03\xe6",
                                 L"a\xd83d\xde00"
                                 L"b",
                                 L"\x3b1\x3c3\x3c2 \x3a3",
                                 L"ABC\tdef\ngHI.jKL(mno"};
    static const DWORD f[] = {0x300,    0x1000300, 0x100000,  0x200000,  0x400000, 0x800000, 0x500000, 0xa00000, 0x900000,
                              0x600000, 0x400100,  0x800200,  0x1000000, 0,        0x300000, 0xc00000, 0x100100, 0x500,
                              0x800,    0x1000100, 0x1000200, 0x402,     0x100300, 0x10000,  1,        0x20};
    wchar_t o[99];
    int i, j;
    char t[40];
    for (i = 0; i < 7; i++)
        for (j = 0; j < 26; j++) {
            if (j > 12 && i)
                continue;
            memset(o, 0, sizeof o);
            SetLastError(77);
            sprintf(t, "m%d %x", i, (int)f[j]);
            if (f[j] & 0x400)
                continue;
            P(t, LCMapStringW(0x409, f[j], s[i], -1, o, 99), o);
        }
    SetLastError(77);
    P("small", LCMapStringW(0x409, 0x400000, s[1], -1, o, 7), o);
    P("size", LCMapStringW(0x409, 0x400000, s[1], -1, 0, 0), L"                    ");
    P("same", (wcscpy(o, L"abC"), LCMapStringW(0x409, 0x200, o, 3, o, 3)), o);
    wcscpy(o, L"abC");
    P("samew", LCMapStringW(0x409, 0x800000, o, 3, o, 3), o);
    P("samesize", LCMapStringW(0x409, 0x200, o, 0, o, 3), o);
    P("nul", LCMapStringW(0x409, 0x200, 0, 3, o, 3), o);
    P("neg", LCMapStringW(0x409, 0x200, L"ab", 2, o, -1), o);
    P("neg2", LCMapStringW(0x409, 0x200, L"ab", -7, o, 9), o);
    {
        static const DWORD g[] = {0x10, 0x20, 0x40, 0x80, 0x2000, 0x30, 0x60, 0x50, 0x90, 0xc0, 0x2080, 0x2010, 0, 0x1, 0x100, 0x2020};
        for (i = 0; i < 16; i++) {
            memset(o, 0, sizeof o);
            SetLastError(77);
            sprintf(t, "f %x", (int)g[i]);
            P(t, FoldStringW(g[i], L"\xe9\x304b\x3099\xff21\xb2\xfb01\xe6\x661", -1, o, 99), o);
        }
    }
    SetLastError(77);
    P("foldsur", FoldStringW(0x20, L"a\xd800z", 3, o, 99), o);
    SetLastError(77);
    P("foldsur10", FoldStringW(0x10, L"a\xdc00z", 3, o, 99), o);
    SetLastError(77);
    P("foldpair", FoldStringW(0x20, L"a\xd834\xdd5ez", 4, o, 99), o);
    SetLastError(77);
    P("foldff", FoldStringW(0x20, L"a\xfdd0z", 3, o, 99), o);
    SetLastError(77);
    P("foldffff", FoldStringW(0x10, L"\xffff", 1, o, 99), o);
    SetLastError(77);
    P("norm", NormalizeString(1, L"a\xfdd0z", 3, o, 99), o);
    SetLastError(77);
    P("normpl", NormalizeString(1, L"a\xd83f\xdffez", 4, o, 99), o);
    SetLastError(77);
    printf("isn %d ", IsNormalizedString(1, L"a\xfdd0z", 3));
    printf("%lu\n", GetLastError());
    SetLastError(77);
    P("normsur", NormalizeString(1, L"a\xd800z", 3, o, 99), o);
    return 0;
}
