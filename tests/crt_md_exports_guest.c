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
    fclose(f);
    remove("crt_md_wide.tmp");

    return 0;
}
