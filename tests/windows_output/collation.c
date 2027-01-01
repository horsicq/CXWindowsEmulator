/* SPDX-License-Identifier: MIT */
/* The language order of the C runtime. */
#include <errno.h>
#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>
static const wchar_t *w[] = {L"",   L"a",   L"A", L"b",  L"B",         L"ab", L"Ab", L"a b",    L"a1", L"a10",
                             L"a2", L"ete", L"Z", L"zz", L"\xe9t\xe9", L"_x", L"[",  L"zz\xc9", L"a-b"};
#define LOAD(result, name, ...) result(__cdecl *p_##name)(__VA_ARGS__) = (result(__cdecl *)(__VA_ARGS__))GetProcAddress(crt, #name)
int main(void) {
    HMODULE crt = LoadLibraryA("ucrtbase.dll");
    LOAD(char *, setlocale, int, const char *);
    LOAD(int, wcscoll, const wchar_t *, const wchar_t *);
    LOAD(int, _wcsicoll, const wchar_t *, const wchar_t *);
    LOAD(int, _wcsncoll, const wchar_t *, const wchar_t *, size_t);
    LOAD(int, _wcsnicoll, const wchar_t *, const wchar_t *, size_t);
    LOAD(int, strcoll, const char *, const char *);
    LOAD(int, _stricoll, const char *, const char *);
    LOAD(int, _strnicoll, const char *, const char *, size_t);
    int i, j, k, n = sizeof w / sizeof *w;
    const char *loc[] = {"C", "", "English_United States.1252"};
    char a[20][8];
    for (i = 0; i < n; i++)
        WideCharToMultiByte(1252, 0, w[i], -1, a[i], 8, 0, 0);
    for (k = 0; k < 3; k++) {
        const char *r = p_setlocale(LC_ALL, loc[k]);
        printf("%d\n", r != 0);
        for (i = 0; i < n; i++) {
            for (j = 0; j < n; j++)
                printf("%5d%5d%5d%5d%5d%5d ", p_wcscoll(w[i], w[j]), p__wcsicoll(w[i], w[j]), p__wcsnicoll(w[i], w[j], 2),
                       p_strcoll(a[i], a[j]), p__stricoll(a[i], a[j]), p__strnicoll(a[i], a[j], 2));
            puts("");
        }
    }
    errno = 0;
    printf("n0 %d %d\n", p__wcsncoll(L"a", L"b", 0), errno);
    return 0;
}
