#include <errno.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "call_missing") == 0) {
        return _set_printf_count_output(1);
    }

#if defined(_DLL) && defined(_DEBUG)
    if (_set_printf_count_output(1) != 0 || _set_printf_count_output(0) != 1) return 37;
    if (_get_printf_count_output() || _set_printf_count_output(-1) != 0 ||
        _get_printf_count_output() != 1 || _set_printf_count_output(1) != 1) return 38;
    int count = -1;
    char counted[8];
    if (snprintf(counted, sizeof(counted), "ab%ncd", &count) != 4 ||
        count != 2 || strcmp(counted, "abcd") != 0) return 39;
    if (_set_printf_count_output(0) != 1 || _get_printf_count_output()) return 40;
#endif

    char buf[] = "abc";
    if (strcmp(_strrev(buf), "cba") != 0) return 1;

    wchar_t wbuf[] = L"xyz";
    if (wcscmp(_wcsrev(wbuf), L"zyx") != 0) return 2;

    void *p = _aligned_malloc(100, 64);
    if (!p || ((size_t)p & 63) != 0) return 3;
    if (_aligned_msize(p, 64, 0) != 100) return 4;
    p = _aligned_realloc(p, 200, 64);
    if (!p || ((size_t)p & 63) != 0 || _aligned_msize(p, 64, 0) != 200) return 5;
    _aligned_free(p);

    unsigned char *r = (unsigned char *)_recalloc(NULL, 4, 4);
    if (!r) return 14;
    for (int i = 0; i < 16; ++i) {
        if (r[i] != 0) return 15;
    }
    r[0] = 7;
    r = (unsigned char *)_recalloc(r, 8, 4);
    if (!r || r[0] != 7) return 16;
    for (int i = 16; i < 32; ++i) {
        if (r[i] != 0) return 17;
    }
    free(r);

    if (!iswctype(L'A', _ALPHA) || iswctype(L'1', _ALPHA)) return 18;

    if (_strtoi64("-1234567890123", NULL, 10) != -1234567890123LL) return 6;
    if (_setmaxstdio(64) != 64) return 7;
#ifdef _DLL
    if (system(NULL) != 0) return 8;
    errno = 0;
    if (system("echo hi") != -1 || errno != ENOENT) return 9;
    errno = 0;
    if (_popen("echo hi", "r") != NULL || errno != ENOENT) return 19;
#endif

    FILE *f = fopen("crt_md_wide.tmp", "w+b");
    if (!f) return 10;
    if (fputwc(L'A', f) != L'A') return 11;
    if (fputws(L"BC", f) != 0) return 12;
    rewind(f);
    if (fgetwc(f) != L'A' || fgetwc(f) != L'B' || fgetwc(f) != L'C' || fgetwc(f) != WEOF) return 13;

    rewind(f);
    if (fputwc(0x00e9, f) != 0x00e9 || fputws(L"\u03a9\r\n\x1a\xd83d\xde00", f) != 0) return 20;
    rewind(f);
    if (fgetwc(f) != 0x00e9 || fgetwc(f) != 0x03a9 || fgetwc(f) != L'\r' || fgetwc(f) != L'\n' ||
        fgetwc(f) != 0x1a || fgetwc(f) != 0xd83d || fgetwc(f) != 0xde00 || fgetwc(f) != WEOF || !feof(f)) return 21;
    rewind(f);
    wchar_t line[8];
    if (fgetws(line, 8, f) != line || wcscmp(line, L"\u00e9\u03a9\r\n") != 0 ||
        fgetws(line, 8, f) != line || wcscmp(line, L"\x1a\xd83d\xde00") != 0) return 22;
    fclose(f);

    /* Check the file layout independently of the wide reader. */
    static const unsigned char expected[] = {0xe9, 0, 0xa9, 3, 13, 0, 10, 0, 26, 0, 0x3d, 0xd8, 0, 0xde};
    f = fopen("crt_md_wide.tmp", "rb");
    if (!f) return 23;
    for (size_t i = 0; i < sizeof(expected); ++i) {
        if (fgetc(f) != expected[i]) return 24;
    }
    if (fgetc(f) != EOF) return 25;
    fclose(f);

    f = fopen("crt_md_wide.tmp", "w+t");
    if (!f || fputwc(L'A', f) != L'A' || fputws(L"\nB", f) != 0) return 26;
    rewind(f);
    if (fgetwc(f) != L'A' || fgetwc(f) != L'\n' || fgetwc(f) != L'B' || fgetwc(f) != WEOF) return 27;
    fclose(f);

    /* C locale conversion preserves single bytes and stops at the first
     * unrepresentable unit, without setting the stream error indicator. */
    f = fopen("crt_md_wide.tmp", "wt");
    if (!f || fputwc(0xe9, f) != 0xe9) return 28;
    errno = 0;
    if (fputwc(0x100, f) != WEOF || errno != EILSEQ || ferror(f)) return 29;
    errno = 0;
    if (fputws(L"\x80\xff\r\n\u03a9!", f) != EOF || errno != EILSEQ || ferror(f)) return 30;
    if (fputws(L"c\rX\r", f) != 0 || fclose(f)) return 31;
    static const unsigned char text[] = {0xe9, 0x80, 0xff, 13, 13, 10, 'c', 13, 'X', 13};
    f = fopen("crt_md_wide.tmp", "rb");
    if (!f) return 32;
    for (size_t i = 0; i < sizeof(text); ++i) {
        if (fgetc(f) != text[i]) return 33;
    }
    if (fgetc(f) != EOF || fclose(f)) return 34;
    f = fopen("crt_md_wide.tmp", "rt");
    if (!f || fgetwc(f) != 0xe9 || fgetwc(f) != 0x80 || fgetwc(f) != 0xff ||
        fgetwc(f) != L'\r' || fgetwc(f) != L'\n') return 35;
    if (fgetws(line, 8, f) != line || wcscmp(line, L"c\rX\r") != 0 ||
        fgetwc(f) != WEOF || !feof(f) || fclose(f)) return 36;
    remove("crt_md_wide.tmp");

    return 0;
}
