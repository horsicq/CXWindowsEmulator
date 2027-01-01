/* FindStringOrdinal, the string functions of shlwapi and wcstok */
#include <windows.h>
#include <shlwapi.h>
#include <stdio.h>
#include <string.h>
#pragma comment(lib, "shlwapi.lib")
int main(void)
{
    static const DWORD flags[] = {0, 0x100000, 0x200000, 0x400000, 0x800000, 0x300000, 1};
    static const wchar_t *text[] = {L"One two ONE", L"", L"aaa"}, *value[] = {L"one", L"ONE", L"", L"aa", L"longer than the text", L"\x00e9", L"One two ONE"};
    HMODULE crt = LoadLibraryA("msvcrt.dll"); wchar_t *(*tok)(wchar_t *, const wchar_t *) = (void *)GetProcAddress(crt, "wcstok");
    int f, i, j, c; wchar_t b[64], *t;
    for (f = 0; f < 7; ++f) for (i = 0; i < 3; ++i) for (j = 0; j < 7; ++j) for (c = 0; c < 2; ++c) {
        int r; SetLastError(77); r = FindStringOrdinal(flags[f], text[i], -1, value[j], -1, c); printf("%d %d %d %d: %d %lu\n", f, i, j, c, r, GetLastError());
    }
    SetLastError(77); f = FindStringOrdinal(0, L"abcabc", 4, L"bcx", 2, 0); printf("%d %lu\n", f, GetLastError());
    SetLastError(77); f = FindStringOrdinal(0x800000, L"abcabc", 5, L"bcx", 2, 0); printf("%d %lu\n", f, GetLastError());
    SetLastError(77); f = FindStringOrdinal(0, NULL, 4, L"bcx", 2, 0); printf("%d %lu\n", f, GetLastError());
    SetLastError(77); f = FindStringOrdinal(0, L"a", -2, L"bcx", 2, 0); printf("%d %lu\n", f, GetLastError());
    SetLastError(77); f = FindStringOrdinal(0, L"abc", 0, L"b", 1, 0); printf("%d %lu\n", f, GetLastError());
    SetLastError(77); f = FindStringOrdinal(0, L"abc", 3, L"b", 1, 7); printf("%d %lu\n", f, GetLastError());
    { static const wchar_t *s[] = {L"  ab c ", L"xxabxx", L"", L"   ", L"ab"}; static const wchar_t *w[] = {L" ", L"xb", L""};
      for (i = 0; i < 5; ++i) for (j = 0; j < 3; ++j) { char a[64]; wcscpy(b, s[i]); c = StrTrimW(b, w[j]); printf("trim %d %d: %d [%ls]", i, j, c, b); sprintf(a, "%ls", s[i]); { char k[8]; sprintf(k, "%ls", w[j]); c = StrTrimA(a, k); printf(" %d [%s]\n", c, a); } } }
    wcscpy(b, L",,a;b,c,,"); for (t = tok(b, L","); t; t = tok(NULL, L",;")) printf("tok %ls\n", t); printf("%p\n", (void *)tok(NULL, L","));
    printf("%ls %ls %ls %d\n", StrStrW(L"one two One", L"On"), StrChrW(L"path:x:y", ':'), StrRChrW(L"path:x:y", NULL, ':'), StrStrW(L"one", L"ONE") == NULL);
    printf("%s %s %s %s\n", StrStrA("one two One", "On"), StrChrA("path:x:y", ':'), StrRChrA("path:x:y", NULL, ':'), StrPBrkA("a;b,c", ",;"));
    printf("%ls %d %d\n", StrPBrkW(L"a;b,c", L",;"), StrPBrkW(L"abc", L",") == NULL, StrChrW(L"abc", 'x') == NULL);
    return 0;
}
