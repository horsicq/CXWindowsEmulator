/* SPDX-License-Identifier: MIT */
/* IsTextUnicode, all tests at once and one by one. */
#include <stdio.h>
#include <windows.h>
#pragma comment(lib, "advapi32.lib")
static void T(const char *n, const void *p, int l) {
    INT f = 0xffff;
    BOOL r = IsTextUnicode(p, l, &f), r0 = IsTextUnicode(p, l, 0);
    int i;
    printf("%-12s %d %d %04x |", n, r0, r, f);
    for (i = 0; i < 13; i++) {
        INT g = 1 << i;
        BOOL q = IsTextUnicode(p, l, &g);
        printf(" %d%x", q, g);
    }
    puts("");
}
#define A(n, s) T(n, s, sizeof(s) - 1)
#define W(n, s) T(n, s, sizeof(s) - 2)
int main(void) {
    static char big[2000];
    int i;
    unsigned x = 1;
    A("empty", "");
    A("one", "a");
    A("two", "ab");
    A("four", "abcd");
    A("crlf", "b\r\na\r\n");
    A("line", "hello world\r\n");
    A("bush", "Bush hid the facts");
    A("odd", "hello world");
    A("nul", "ab\0d");
    A("high", "\xe9\xe8\xe0\xfc");
    A("bom8", "\xef\xbb\xbfhello");
    W("wone", L"a");
    W("wtwo", L"ab");
    W("wcrlf", L"b\r\na\r\n");
    W("wline", L"hello world\r\n");
    W("wtab", L"a\tb");
    W("wbom", L"\xfeff"
              L"ab");
    W("wbomonly", L"\xfeff");
    W("wrev", L"\xfffe\x6100\x6200");
    W("wrevtxt", L"\x6100\x6200\x0d00\x0a00");
    W("wcyr", L"\x43f\x440\x438\x432\x435\x442 \x43c\x438\x440");
    W("wcjk", L"\x4e2d\x6587\x5b57\x7b26");
    W("wcjk3", L"\x4e2d\x6587\x3002\x3000");
    W("will", L"ab\xffff");
    W("wspace", L" ");
    W("wnul", L"a\0b");
    W("wff", L"\xff\xfe\xfd");
    W("wmix", L"a\x4e2d\x6587\x5b57");
    W("w0a0a", L"\x0a0a\x0d0d");
    W("longw", L"The quick brown fox jumps over the lazy dog, and then some more of it");
    A("longa", "The quick brown fox jumps over the lazy dog, and then some more of it ");
    for (i = 0; i < 2000; i++)
        big[i] = (char)(i % 61 == 60 ? '\n' : 'a' + i % 23);
    T("biga", big, 2000);
    for (i = 0; i < 2000; i++)
        big[i] = i & 1 ? 0 : (char)('a' + i % 23);
    T("bigw", big, 2000);
    for (i = 0; i < 40; i++) {
        int l = 2 + (x >> 20) % 60, k;
        char t[16];
        for (k = 0; k < l; k++) {
            x = x * 1103515245 + 12345;
            big[k] = (char)(i % 4 == 0   ? x >> 16
                            : i % 4 == 1 ? (x >> 16) & 127
                            : i % 4 == 2 ? (k & 1 ? (x >> 16) & 3 : x >> 16)
                                         : (k & 1 ? 0 : x >> 18));
        }
        sprintf(t, "rnd%d_%d", i, l);
        T(t, big, l);
    }
    return 0;
}
