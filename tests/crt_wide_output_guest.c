#define _CRT_SECURE_NO_WARNINGS
#include <errno.h>
#include <stdio.h>
#include <wchar.h>

int main(void)
{
    FILE *f = fopen("wide.txt", "w");
    if (!f) return 1;
    errno = 0;
    if (fwprintf(f, L"a\x3a9z\n") != -1 || errno != EILSEQ || ferror(f)) return 2;
    if (fwprintf(f, L"\x80\xff\n") != 3 || fclose(f)) return 3;
    f = fopen("narrow.txt", "w");
    if (!f) return 4;
    errno = 0;
    /* UCRT skips an unconvertible %lc, but stops on an invalid %ls. */
    if (fprintf(f, "%lc", 0x3a9) != 0 || errno != EILSEQ || ferror(f)) return 5;
    errno = 0;
    if (fprintf(f, "[%5lc]", 0x3a9) != 2 || errno != EILSEQ) return 6;
    if (fprintf(f, "%lc%.2ls", 0x80, L"\xff\xe9\x3a9") != 3) return 7;
    errno = 0;
    if (fprintf(f, "b%lsz", L"m\x3a9") != -1 || errno != EILSEQ || ferror(f)) return 8;
    if (fprintf(f, "[%6ls]", L"m\x3a9") != -1 || fprintf(f, "[%-6ls]", L"\x3a9") != -1 || fclose(f)) return 13;
    if (fputwc(0xe9, stdout) != 0xe9) return 9;
    errno = 0;
    if (fputwc(0x3a9, stdout) != WEOF || errno != EILSEQ) return 10;
    errno = 0;
    if (fputws(L"\x80\xff\n\x3a9!", stdout) != EOF || errno != EILSEQ || ferror(stdout)) return 11;
    errno = 0;
    if (fputws(L"err:\xe9\x3a9!", stderr) != EOF || errno != EILSEQ || ferror(stderr)) return 12;
    return 0;
}
