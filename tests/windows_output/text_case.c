/* Copyright (c) 2027 hors<horsicq@gmail.com>
 * SPDX-License-Identifier: MIT */

/* Upper and lower case of all characters, searches in text and locale names. */
#include <windows.h>
#include <stdio.h>

static unsigned wide_case(unsigned unit, int lower)
{
    WCHAR text[2] = {(WCHAR)unit, 0}, buffer[1] = {(WCHAR)unit};
    const unsigned one = (unsigned)(ULONG_PTR)(lower ? CharLowerW((LPWSTR)(ULONG_PTR)unit) : CharUpperW((LPWSTR)(ULONG_PTR)unit));
    if (lower) CharLowerW(text), CharLowerBuffW(buffer, 1);
    else CharUpperW(text), CharUpperBuffW(buffer, 1);
    return one == text[0] && one == buffer[0] ? one : 0x10000u;
}

static unsigned ansi_case(unsigned unit, int lower)
{
    char text[2] = {(char)unit, 0}, buffer[1] = {(char)unit};
    const unsigned one = (unsigned)(ULONG_PTR)(lower ? CharLowerA((LPSTR)(ULONG_PTR)unit) : CharUpperA((LPSTR)(ULONG_PTR)unit));
    if (lower) CharLowerA(text), CharLowerBuffA(buffer, 1);
    else CharUpperA(text), CharUpperBuffA(buffer, 1);
    return one == (BYTE)text[0] && one == (BYTE)buffer[0] ? one : 0x10000u;
}

static void find(const WCHAR *text, const WCHAR *value, DWORD flags)
{
    static const DWORD modes[] = {FIND_FROMSTART, FIND_FROMEND, FIND_STARTSWITH, FIND_ENDSWITH};
    for (int i = 0; i < 4; ++i) {
        int length = -1;
        const int at = FindNLSStringEx(L"en-US", modes[i] | flags, text, -1, value, -1, &length, NULL, NULL, 0);
        printf(" %d:%d", at, at < 0 ? -1 : length);
    }
    printf("\n");
}

int main(void)
{
    static const WCHAR *names[] = {L"", L"en-US", L"xx-YY", L"qqq", L"bad name", L"!x-sys-default-locale", NULL, L"en_US", L"a", L"abcdefghijk"};
    for (unsigned i = 1; i < 0x10000; ++i) {
        const unsigned upper = wide_case(i, 0), lower = wide_case(i, 1);
        if (upper != i || lower != i) printf("%x %x %x\n", i, upper, lower);
    }
    for (unsigned i = 1; i < 0x100; ++i) {
        const unsigned upper = ansi_case(i, 0), lower = ansi_case(i, 1);
        if (upper != i || lower != i) printf("ansi %x %x %x\n", i, upper, lower);
    }
    find(L"abcabcABC", L"bc", 0);
    find(L"abcabcABC", L"BC", 0);
    find(L"abcabcABC", L"BC", NORM_IGNORECASE);
    find(L"caf\x00e9 cafe\x0301", L"\x00e9", 0);
    find(L"caf\x00e9 cafe\x0301", L"e", 0);
    find(L"caf\x00e9 cafe\x0301", L"e", NORM_IGNORENONSPACE);
    find(L"co-op coop", L"coop", 0);
    find(L"abc", L"", 0);
    for (int i = 0; i < 10; ++i) {
        WCHAR mapped[4];
        int results[3];
        DWORD errors[3];
        SetLastError(0);
        results[0] = CompareStringEx(names[i], NORM_IGNORECASE, L"a", 1, L"B", 1, NULL, NULL, 0);
        errors[0] = GetLastError();
        SetLastError(0);
        results[1] = FindNLSStringEx(names[i], FIND_FROMSTART, L"abc", 3, L"b", 1, NULL, NULL, NULL, 0);
        errors[1] = GetLastError();
        SetLastError(0);
        results[2] = LCMapStringEx(names[i], LCMAP_UPPERCASE, L"a", 1, mapped, 4, NULL, NULL, 0);
        errors[2] = GetLastError();
        printf("name %d: %d %lu, %d %lu, %d %lu\n", i, results[0], errors[0], results[1], errors[1], results[2], errors[2]);
    }
    return 0;
}
