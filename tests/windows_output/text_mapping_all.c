/* SPDX-License-Identifier: MIT */
/* One checksum of the results for all 65536 UTF-16 units. */
#include <stdio.h>
#include <string.h>
#include <windows.h>
static unsigned h;
static void H(const void *p, int n) {
    const unsigned char *b = p;
    while (n-- > 0)
        h = (h ^ *b++) * 16777619u;
}
static WCHAR in[8], o[256];
#define ALL(tag, ...)                                                                                                                      \
    {                                                                                                                                      \
        h = 2166136261u;                                                                                                                   \
        for (c = 0; c < 65536; c++) {                                                                                                      \
            int r = 0;                                                                                                                     \
            in[0] = (WCHAR)c;                                                                                                              \
            in[1] = 0;                                                                                                                     \
            memset(o, 0, 64);                                                                                                              \
            __VA_ARGS__;                                                                                                                   \
            H(&r, 4);                                                                                                                      \
        }                                                                                                                                  \
        printf("%s %08x\n", tag, h);                                                                                                       \
    }
int main(void) {
    unsigned c;
    int i;
    char t[64];
    static const DWORD lf[] = {LCMAP_LOWERCASE,
                               LCMAP_UPPERCASE,
                               LCMAP_TITLECASE,
                               LCMAP_HIRAGANA,
                               LCMAP_KATAKANA,
                               LCMAP_HALFWIDTH,
                               LCMAP_FULLWIDTH,
                               LCMAP_LOWERCASE | LCMAP_LINGUISTIC_CASING,
                               LCMAP_UPPERCASE | LCMAP_LINGUISTIC_CASING};
    static const DWORD ff[] = {MAP_FOLDCZONE, MAP_FOLDDIGITS, MAP_PRECOMPOSED, MAP_COMPOSITE, MAP_EXPAND_LIGATURES};
    setvbuf(stdout, 0, _IOFBF, 1 << 16);
    for (i = 0; i < 9; i++) {
        sprintf(t, "map %x", lf[i]);
        ALL(t, (r = LCMapStringW(0x409, lf[i], in, 1, o, 16), r ? 0 : (r = -(int)GetLastError()), H(o, 32)))
    }
    ALL("maptr up", (r = LCMapStringW(0x41f, LCMAP_UPPERCASE | LCMAP_LINGUISTIC_CASING, in, 1, o, 16), H(o, 32)))
    for (i = 0; i < 5; i++) {
        sprintf(t, "fold %x", ff[i]);
        ALL(t, (r = FoldStringW(ff[i], in, 1, o, 64), H(o, r > 0 ? r * 2 : 0)))
    }
    {
        static const int nf[] = {1, 2, 5, 6};
        for (i = 0; i < 4; i++) {
            sprintf(t, "norm %x", nf[i]);
            ALL(t, (r = NormalizeString(nf[i], in, 1, o, 64), r > 0 ? H(o, r * 2) : (r = -(int)GetLastError()),
                    r = r * 2 + IsNormalizedString(nf[i], in, 1)))
        }
    }
    return 0;
}
