#define _CRT_SECURE_NO_WARNINGS
#define _CRT_RAND_S
#include <fcntl.h>
#include <io.h>
#include <locale.h>
#include <malloc.h>
#include <search.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <uchar.h>
#include <wctype.h>

static int __cdecl compare_ints(const void *left, const void *right)
{
    int a = *(const int *)left;
    int b = *(const int *)right;
    return (a > b) - (a < b);
}

int main(int argc, char **argv)
{
    char buf[64] = "";
    wchar_t wbuf[64] = L"";
    char lower[] = "ABC";
    char nset[] = "abcdef";
    wchar_t w = 0;
    int items[4] = {30, 10, 40, 20};
    unsigned count = 4;
    int key = 40;
    int missing = 99;
    void *aligned;
    _locale_t loc;
    unsigned int rv = 0;
    int fd;

    if (argc > 1 && strcmp(argv[1], "unimplemented") == 0) {
        mbstate_t st = {0};
        char out[8];
        return (int)c16rtomb(out, u'A', &st);
    }

    if (_ultoa(42, buf, 2) != buf || strcmp(buf, "101010") != 0) return 1;
    buf[0] = 0;
    if (_i64toa(-5, buf, 10) != buf || strcmp(buf, "-5") != 0) return 2;
    if (_itow(-123, wbuf, 10) != wbuf || wcscmp(wbuf, L"-123") != 0) return 3;
    if (wctype("alpha") != 259 || wctype("nosuch") != 0) return 4;
    if (_memicmp("abc", "ABD", 3) >= 0 || _memicmp("abc", "ABC", 3) != 0) return 5;
    if (_strlwr(lower) != lower || strcmp(lower, "abc") != 0) return 6;
    if (mbtowc(&w, "x", 1) != 1 || w != L'x') return 7;
    if (_strnset(nset, 'Z', 3) != nset || strcmp(nset, "ZZZdef") != 0) return 8;

    aligned = _aligned_offset_malloc(24, 16, 4);
    if (!aligned || (((uintptr_t)aligned + 4) % 16) != 0) return 9;
    memset(aligned, 0x5a, 24);
    aligned = _aligned_offset_realloc(aligned, 48, 32, 8);
    if (!aligned || (((uintptr_t)aligned + 8) % 32) != 0) return 10;
    for (int i = 0; i < 24; ++i) {
        if (((unsigned char *)aligned)[i] != 0x5a) return 11;
    }
    _aligned_free(aligned);

    if (_heapchk() != _HEAPOK) return 12;

    loc = _create_locale(LC_ALL, "C");
    if (!loc) return 13;
    _free_locale(loc);

    if (_lfind(&key, items, &count, sizeof(int), compare_ints) != &items[2]) return 14;
    if (_lfind(&missing, items, &count, sizeof(int), compare_ints) != NULL) return 15;

    if (_putenv("XXEMUL_TEST_2302=ok") != 0) return 16;
    if (!getenv("XXEMUL_TEST_2302") || strcmp(getenv("XXEMUL_TEST_2302"), "ok") != 0) return 17;
    if (_putenv("XXEMUL_TEST_2302=") != 0 || getenv("XXEMUL_TEST_2302") != NULL) return 18;

    if (rand_s(&rv) != 0) return 19;

    fd = _open("commit_2302.txt", _O_WRONLY | _O_CREAT | _O_TRUNC, _S_IREAD | _S_IWRITE);
    if (fd < 0 || _write(fd, "ok", 2) != 2 || _commit(fd) != 0 || _close(fd) != 0) return 20;
    _unlink("commit_2302.txt");

    return 0;
}
