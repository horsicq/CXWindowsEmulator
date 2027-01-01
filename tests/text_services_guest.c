/* Similar characters of code page 1252, digits as numbers, kana and width of
 * ANSI texts, and a locale of one thread. The numbers are those of Windows 11. */
#include <windows.h>
#include <errno.h>
#include <locale.h>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static int failures;

static void check(int ok, const char *what)
{
    if (ok) return;
    ++failures;
    printf("FAILED %s\n", what);
}

static unsigned hash(unsigned h, const void *data, size_t size)
{
    const unsigned char *p = (const unsigned char *)data;
    while (size--) h = (h ^ *p++) * 16777619u;
    return h;
}

static void similar_characters(void)
{
    unsigned h = 2166136261u;
    char out[8];
    wchar_t unit;
    for (unsigned i = 0x80; i < 0x10000; ++i) {
        unit = (wchar_t)i;
        out[0] = 0;
        WideCharToMultiByte(1252, 0, &unit, 1, out, 8, NULL, NULL);
        h = hash(h, out, 1);
    }
    printf("similar %08x\n", h);
    check(h == 0xeeef98ddu, "WideCharToMultiByte");
    setlocale(LC_ALL, "English_United States.1252");
    check(wctomb(out, 0x100) == 1 && out[0] == 'A', "wctomb similar");
    check(wctomb(out, 0x192) == 1 && out[0] == '\x83', "wctomb exact");
    errno = 0;
    check(wctomb(out, 0x4e00) == -1 && errno == EILSEQ, "wctomb none");
    check(toupper(0x83) == 0x83, "toupper");
    setlocale(LC_ALL, "C");
}

static int order(const wchar_t *a, const wchar_t *b)
{
    return CompareStringW(0x409, 8, a, -1, b, -1) - 2;
}

static void digits_as_numbers(void)
{
    static const wchar_t *const texts[] = {L"1", L"01", L"10", L"a10b", L"123456789", L"12345678901234567890", L"00", L"1.5", L"1-2", L"1\xad" L"2",
                                           L"1\x301" L"2", L"\xff11\xff12", L"1\xff12", L"00000000000000000000007", L"x1y22"};
    unsigned h = 2166136261u;
    for (size_t i = 0; i < sizeof(texts) / sizeof(*texts); ++i) {
        unsigned char key[256];
        const int size = LCMapStringW(0x409, LCMAP_SORTKEY | 8, texts[i], -1, (wchar_t *)key, sizeof(key));
        h = hash(h, key, (size_t)size);
    }
    printf("numbers %08x\n", h);
    check(h == 0x4a1f97e1u, "sort keys");
    check(order(L"file9", L"file10") < 0 && order(L"file010", L"file9") > 0 && order(L"a\x0661", L"a2") < 0, "order");
    check(CompareStringW(0x409, 0, L"file9", -1, L"file10", -1) == 3, "order without the flag");
}

static void ansi_texts(void)
{
    static const DWORD maps[] = {LCMAP_HIRAGANA, LCMAP_KATAKANA, LCMAP_HALFWIDTH, LCMAP_FULLWIDTH, LCMAP_LOWERCASE, LCMAP_UPPERCASE};
    unsigned h = 2166136261u;
    char in[128], out[300];
    for (int i = 0; i < 128; ++i) in[i] = (char)(i + 128);
    for (size_t i = 0; i < sizeof(maps) / sizeof(*maps); ++i) {
        const int size = LCMapStringA(0x409, maps[i], in, 128, out, sizeof(out));
        check(size == 128, "LCMapStringA size");
        h = hash(h, out, (size_t)size);
    }
    printf("ansi %08x\n", h);
    check(h == 0xc7d51952u, "LCMapStringA");
    check(CompareStringA(0x409, 0, "\x8a", 1, "n", 1) == 3 && CompareStringA(0x409, 0, "\x8a", 1, "t", 1) == 1, "CompareStringA");
}

static HANDLE ready, go;

static unsigned __stdcall own_locale(void *unused)
{
    (void)unused;
    check(_configthreadlocale(0) == _DISABLE_PER_THREAD_LOCALE, "a new thread shares the locale");
    check(!strcmp(setlocale(LC_ALL, NULL), "C"), "locale of a new thread");
    _configthreadlocale(_ENABLE_PER_THREAD_LOCALE);
    setlocale(LC_ALL, "German_Germany.1252");
    SetEvent(ready);
    WaitForSingleObject(go, INFINITE);
    check(!strcmp(setlocale(LC_ALL, NULL), "German_Germany.1252") && *localeconv()->decimal_point == ',', "own locale kept");
    check(isalpha(0xe4), "own character classes");
    _configthreadlocale(_DISABLE_PER_THREAD_LOCALE);
    check(!strcmp(setlocale(LC_ALL, NULL), "English_United States.1252") && *localeconv()->decimal_point == '.', "back to the shared locale");
    setlocale(LC_ALL, "German_Germany.1252");
    return 0;
}

static void thread_locales(void)
{
    HANDLE thread;
    ready = CreateEventA(NULL, FALSE, FALSE, NULL);
    go = CreateEventA(NULL, FALSE, FALSE, NULL);
    thread = (HANDLE)_beginthreadex(NULL, 0, own_locale, NULL, 0, NULL);
    WaitForSingleObject(ready, INFINITE);
    check(!strcmp(setlocale(LC_ALL, NULL), "C") && *localeconv()->decimal_point == '.' && !isalpha(0xe4), "shared locale kept");
    setlocale(LC_ALL, "English_United States.1252");
    SetEvent(go);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    check(!strcmp(setlocale(LC_ALL, NULL), "German_Germany.1252"), "shared locale set by another thread");
}

static void policies(void)
{
    static const struct { const char *name; int value; } queries[] = {{"AppPolicyGetClrCompat", 1}, {"AppPolicyGetThreadInitializationType", 0},
        {"AppPolicyGetShowDeveloperDiagnostic", 1}, {"AppPolicyGetWindowingModel", 2}};
    const HMODULE module = LoadLibraryExA("api-ms-win-appmodel-runtime-l1-1-2.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    for (size_t i = 0; i < sizeof(queries) / sizeof(*queries); ++i) {
        LONG(WINAPI *query)(HANDLE, int *) = (LONG(WINAPI *)(HANDLE, int *))(void *)GetProcAddress(module, queries[i].name);
        int value = -1;
        check(query && !query((HANDLE)(LONG_PTR)-6, &value) && value == queries[i].value, queries[i].name);
    }
}

int main(void)
{
    similar_characters();
    digits_as_numbers();
    ansi_texts();
    thread_locales();
    policies();
    puts(failures ? "FAILED" : "text services ok");
    return failures;
}
