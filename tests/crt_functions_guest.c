/* Argument checks and character functions of the UCRT. Every expected value was
 * measured on Windows 11; the program also passes there. */
#include <crtdbg.h>
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <locale.h>
#include <malloc.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

unsigned __cdecl ___lc_codepage_func(void);
int __cdecl ___mb_cur_max_func(void);

#define HUGE_SIZE ((size_t)-1)
#define CHECK(condition) do { if (!(condition)) { printf("line %d: %s (errno %d, calls %d)\n", __LINE__, #condition, errno, calls); return 1; } } while (0)
/* The call fails with this errno, and calls the invalid parameter handler or not. */
#define FAILS(condition, error, handler) do { errno = calls = 0; CHECK(condition); CHECK(errno == (error) && calls == (handler)); } while (0)

static int calls;

static void __cdecl invalid(const wchar_t *expression, const wchar_t *function, const wchar_t *file, unsigned line, uintptr_t reserved)
{
    (void)expression; (void)function; (void)file; (void)line; (void)reserved;
    ++calls;
}

static int aligned(void)
{
    static const size_t bad[] = {0, 3, 24};
    unsigned char *block;
    size_t i;
    for (i = 0; i < 3; ++i) {
        FAILS(!_aligned_malloc(100, bad[i]), EINVAL, 1);
        FAILS(!_aligned_offset_malloc(100, bad[i], 5), EINVAL, 1);
        FAILS(!_aligned_realloc(NULL, 100, bad[i]), EINVAL, 1);
        FAILS(!_aligned_recalloc(NULL, 2, 100, bad[i]), EINVAL, 1);
        FAILS(!_aligned_offset_realloc(NULL, 100, bad[i], 5), EINVAL, 1);
        FAILS(!_aligned_offset_recalloc(NULL, 2, 100, bad[i], 5), EINVAL, 1);
    }
    for (i = 0; i < 70; i += 5) {
        FAILS(!_aligned_malloc(HUGE_SIZE - i, 16), ENOMEM, 0);
        FAILS(!_aligned_offset_malloc(HUGE_SIZE - i, 64, 8), ENOMEM, 0);
        FAILS(!_aligned_realloc(NULL, HUGE_SIZE - i, 4096), ENOMEM, 0);
    }
    FAILS(!_aligned_recalloc(NULL, 3, HUGE_SIZE / 2, 16), ENOMEM, 0);
    FAILS(!_aligned_offset_malloc(100, 16, 100), EINVAL, 1);
    FAILS(!_aligned_malloc(100, (HUGE_SIZE >> 1) + 1), ENOMEM, 0);

    errno = calls = 0;
    block = _aligned_offset_malloc(40, 64, 8);
    CHECK(block && ((uintptr_t)block + 8) % 64 == 0);
    memset(block, 7, 40);
    block = _aligned_offset_recalloc(block, 30, 3, 64, 8);
    CHECK(block && ((uintptr_t)block + 8) % 64 == 0 && block[39] == 7 && !block[40] && !block[89]);
    CHECK(_aligned_msize(block, 64, 8) >= 90);
    FAILS(!_aligned_offset_realloc(block, HUGE_SIZE, 64, 8), ENOMEM, 0);
    CHECK(block[39] == 7);
    FAILS(!_aligned_offset_realloc(block, 0, 64, 8), 0, 0);
    return 0;
}

#define INTEGERS(function, text, type, character) do { \
    character *end = (character *)&calls; \
    FAILS(function(NULL, &end, 10) == 0 && !end, EINVAL, 1); \
    FAILS(function(NULL, NULL, 10) == 0, EINVAL, 1); \
    FAILS(function(text, &end, 1) == 0 && end == text, EINVAL, 1); \
    FAILS(function(text, &end, 37) == 0 && end == text, EINVAL, 1); \
    FAILS(function(text, &end, 0) == (type)31 && end == text + 4, 0, 0); } while (0)

static int numbers(void)
{
    static const char narrow[] = "0x1Fz";
    static const wchar_t wide[] = L"0x1Fz";
    char *end = (char *)&calls;
    wchar_t *wide_end = (wchar_t *)&calls;
    INTEGERS(strtol, narrow, long, char);
    INTEGERS(strtoul, narrow, unsigned long, char);
    INTEGERS(strtoll, narrow, long long, char);
    INTEGERS(strtoull, narrow, unsigned long long, char);
    INTEGERS(_strtoi64, narrow, long long, char);
    INTEGERS(_strtoui64, narrow, unsigned long long, char);
    INTEGERS(strtoimax, narrow, intmax_t, char);
    INTEGERS(strtoumax, narrow, uintmax_t, char);
    INTEGERS(wcstol, wide, long, wchar_t);
    INTEGERS(wcstoul, wide, unsigned long, wchar_t);
    INTEGERS(wcstoll, wide, long long, wchar_t);
    INTEGERS(wcstoull, wide, unsigned long long, wchar_t);
    INTEGERS(_wcstoi64, wide, long long, wchar_t);
    INTEGERS(_wcstoui64, wide, unsigned long long, wchar_t);
    INTEGERS(wcstoimax, wide, intmax_t, wchar_t);
    INTEGERS(wcstoumax, wide, uintmax_t, wchar_t);
    FAILS(_strtol_l("12x", &end, 10, NULL) == 12 && *end == 'x', 0, 0);
    FAILS(_wcstoui64_l(NULL, &wide_end, 10, NULL) == 0 && !wide_end, EINVAL, 1);
    FAILS(strtod(NULL, &end) == 0 && !end, EINVAL, 1);
    wide_end = (wchar_t *)&calls;
    FAILS(wcstof(NULL, &wide_end) == 0 && !wide_end, EINVAL, 1);
    FAILS(atof(NULL) == 0, EINVAL, 1);
    FAILS(_atoi64(NULL) == 0, EINVAL, 1);
    return 0;
}

static int count_output(void)
{
    char text[16];
    int count = -5;
    CHECK(_get_printf_count_output() == 0 && _set_printf_count_output(5) == 0 && _get_printf_count_output() == 1);
    FAILS(sprintf(text, "abc%n!", &count) == 4 && count == 3, 0, 0);
    CHECK(_set_printf_count_output(0) == 1 && _get_printf_count_output() == 0);
    FAILS(sprintf(text, "abc%n!", &count) == -1, EINVAL, 1);
    return 0;
}

static int classes(void)
{
    /* isalpha, isdigit, isspace, isalnum, iscntrl, ispunct, isupper, islower, isxdigit, isprint, isgraph, isblank */
    static int (__cdecl *const function[])(int) = {
        isalpha, isdigit, isspace, isalnum, iscntrl, ispunct, isupper, islower, isxdigit, isprint, isgraph, isblank
    };
    static const struct { int windows, character, result[12]; } rows[] = {
        {0, 'a', {2, 0, 0, 2, 0, 0, 0, 2, 128, 2, 2, 0}}, {0, 'G', {1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 1, 0}},
        {0, '5', {0, 4, 0, 4, 0, 0, 0, 0, 128, 4, 4, 0}}, {0, ' ', {0, 0, 8, 0, 0, 0, 0, 0, 0, 64, 0, 64}},
        {0, '\t', {0, 0, 8, 0, 32, 0, 0, 0, 0, 0, 0, 64}}, {0, '!', {0, 0, 0, 0, 0, 16, 0, 0, 0, 16, 16, 0}},
        {0, 0xe4, {0}}, {0, -1, {0}},
        {1, 'a', {258, 0, 0, 258, 0, 0, 0, 2, 128, 258, 258, 0}}, {1, '\t', {0, 0, 8, 0, 32, 0, 0, 0, 0, 64, 0, 64}},
        {1, 0xe4, {258, 0, 0, 258, 0, 0, 0, 2, 0, 258, 258, 0}}, {1, 0xb5, {258, 0, 0, 258, 0, 16, 0, 2, 0, 274, 274, 0}},
        {1, 0xb2, {0, 4, 0, 4, 0, 16, 0, 0, 0, 20, 20, 0}}, {1, 0x80, {0}}, {1, 0xa0, {0, 0, 8, 0, 0, 0, 0, 0, 0, 64, 0, 64}}
    };
    for (size_t i = 0; i < sizeof(rows) / sizeof(*rows); ++i) {
        CHECK(setlocale(LC_ALL, rows[i].windows ? "en-US" : "C"));
        for (size_t k = 0; k < 12; ++k) {
            if (function[k](rows[i].character) == rows[i].result[k]) continue;
            printf("class %d of character %d, locale %d: %d\n", (int)k, rows[i].character, rows[i].windows, function[k](rows[i].character));
            return 1;
        }
    }
    CHECK(toupper(0xe4) == 0xc4 && tolower(0xc4) == 0xe4 && toupper(0xff) == 0x9f && toupper(0xdf) == 0xdf && tolower(0x8a) == 0x9a);
    CHECK(___lc_codepage_func() == 1252 && ___mb_cur_max_func() == 1);
    CHECK(setlocale(LC_ALL, "C"));
    CHECK(toupper(0xe4) == 0xe4 && toupper('q') == 'Q' && toupper(-1) == -1 && tolower(-1) == -1);
    CHECK(___lc_codepage_func() == 0 && ___mb_cur_max_func() == 1);
    return 0;
}

static int characters(void)
{
    mbstate_t state = {0};
    wchar_t wide = 9;
    char text[8] = "zzzzzz";
    _locale_t ansi = _create_locale(LC_CTYPE, "en-US");
    _locale_t utf8 = _wcreate_locale(LC_ALL, L".UTF8");
    _locale_t numeric = _create_locale(LC_NUMERIC, "en-US");
    CHECK(ansi && utf8 && numeric);
    CHECK(_mbtowc_l(&wide, "\x80", 1, ansi) == 1 && wide == 0x20ac);
    CHECK(_mbtowc_l(&wide, "\xe2\x82\xac", 3, utf8) == 3 && wide == 0x20ac);
    CHECK(_mbtowc_l(&wide, "\x80", 1, NULL) == 1 && wide == 0x80);
    CHECK(setlocale(LC_ALL, "en-US"));
    CHECK(_mbtowc_l(&wide, "\x80", 1, numeric) == 1 && wide == 0x80);
    CHECK(_mbtowc_l(&wide, "\x80", 1, NULL) == 1 && wide == 0x20ac);
    CHECK(setlocale(LC_ALL, "C"));
    _free_locale(numeric);
    _free_locale(utf8);
    _free_locale(ansi);
    CHECK(mbtowc(&wide, "", 1) == 0 && wide == 0 && mbtowc(&wide, "\xe4", 1) == 1 && wide == 0xe4);
    CHECK(mbtowc(&wide, "q", 0) == 0 && wide == 0xe4 && mbrtowc(&wide, "q", 0, &state) == 0 && wide == 0);
    CHECK(mbrlen("a", 0, &state) == 0 && mbrlen("a", 1, &state) == 1 && mbrlen("", 1, &state) == 0);
    FAILS(wctomb(text, 0x20ac) == -1 && !text[0], EILSEQ, 0);
    FAILS(wcrtomb(text, 0x20ac, &state) == (size_t)-1, EILSEQ, 0);
    CHECK(setlocale(LC_ALL, "en-US"));
    CHECK(mbtowc(&wide, "\x80", 1) == 1 && wide == 0x20ac && wctomb(text, 0x20ac) == 1 && text[0] == '\x80');
    FAILS(wctomb(text, 0x4e2d) == -1 && text[0] == '?', EILSEQ, 0);
    CHECK(setlocale(LC_ALL, ".UTF8"));
    CHECK(mbtowc(&wide, "\xe2\x82\xac", 4) == 3 && wide == 0x20ac && wctomb(text, 0xe4) == 2 && !memcmp(text, "\xc3\xa4", 2));
    FAILS(mbtowc(&wide, "\xe2x", 2) == -1 && wide == 0x20ac, EILSEQ, 0);
    CHECK(___lc_codepage_func() == 65001 && ___mb_cur_max_func() == 4);
    CHECK(setlocale(LC_ALL, "C"));
    return 0;
}

static int streams(void)
{
    char buffer[64];
    FILE *file = tmpfile();
    CHECK(file);
    FAILS(setvbuf(file, NULL, _IONBF, 0) == 0, 0, 0);
    FAILS(setvbuf(file, buffer, _IOFBF, 1) == -1, EINVAL, 1);
    FAILS(setvbuf(file, NULL, _IOLBF, (size_t)INT_MAX + 1) == -1, EINVAL, 1);
    FAILS(setvbuf(file, NULL, 9, 64) == -1, EINVAL, 1);
    FAILS(setvbuf(NULL, NULL, _IONBF, 0) == -1, EINVAL, 1);
    FAILS(setvbuf(file, buffer, _IOFBF, sizeof(buffer)) == 0, 0, 0);
    CHECK(fclose(file) == 0);
    CHECK(_configthreadlocale(0) == _DISABLE_PER_THREAD_LOCALE && _configthreadlocale(_ENABLE_PER_THREAD_LOCALE) == 2);
    CHECK(_configthreadlocale(_DISABLE_PER_THREAD_LOCALE) == 1 && _configthreadlocale(0) == 2);
    FAILS(_configthreadlocale(7) == -1, EINVAL, 1);
    return 0;
}

int main(void)
{
    _set_invalid_parameter_handler(invalid);
#ifdef _DEBUG
    _CrtSetReportMode(_CRT_WARN, 0);
    _CrtSetReportMode(_CRT_ERROR, 0);
    _CrtSetReportMode(_CRT_ASSERT, 0);
#endif
    if (aligned() || numbers() || count_output() || classes() || characters() || streams()) return 1;
    puts("CRT functions passed");
    return 0;
}
