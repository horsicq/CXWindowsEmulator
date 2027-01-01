/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include <string.h>
static int zero(const unsigned char *p, size_t n) {
    size_t i;
    for (i = 0; i < n; i += 4096)
        if (p[i])
            return 0;
    return p[n - 1] == 0;
}
int main(void) {
    enum { M = 1 << 20 };
    unsigned char *p, *q;
    int i;
    HANDLE h = GetProcessHeap(), h2;
    SetErrorMode(0x8007);
    p = malloc(40 * M);
    printf("malloc %d size %d\n", p != 0, (int)_msize(p));
    p[0] = 1;
    p[40 * M - 1] = 2;
    q = realloc(p, 60 * M);
    printf("realloc %d %d %d size %d\n", q != 0, q[0], q[40 * M - 1], (int)_msize(q));
    q[60 * M - 1] = 7;
    p = realloc(q, 1000);
    printf("shrink %d %d\n", p[0], (int)_msize(p));
    p = realloc(p, 45 * M);
    printf("grow %d\n", p[0]);
    free(p);
    p = calloc(50, M);
    printf("calloc %d zero %d\n", p != 0, zero(p, 50 * M));
    memset(p, 0xcc, 50 * M);
    free(p);
    p = calloc(50, M);
    printf("calloc again zero %d\n", zero(p, 50 * M));
    free(p);
    for (i = 0; i < 100; i++) {
        p = malloc(64 * M);
        if (!p)
            break;
        p[i] = 1;
        p[64 * M - 1] = 1;
        free(p);
    }
    printf("cycle %d\n", i);
    p = HeapAlloc(h, 8, 48 * M);
    printf("HeapAlloc %d zero %d size %d valid %d\n", p != 0, zero(p, 48 * M), (int)HeapSize(h, 0, p),
           HeapValidate(h, 0, p) != 0);
    p[5] = 9;
    p[48 * M - 1] = 3;
    q = HeapReAlloc(h, 8, p, 70 * M);
    printf("HeapReAlloc %d %d %d tail %d size %d\n", q != 0, q[5], q[48 * M - 1], zero(q + 48 * M, 22 * M),
           (int)HeapSize(h, 0, q));
    printf("validate %d\n", HeapValidate(h, 0, 0) != 0);
    printf("free %d\n", HeapFree(h, 0, q));
    h2 = HeapCreate(0, 0, 0);
    p = HeapAlloc(h2, 0, 40 * M);
    p[40 * M - 1] = 1;
    printf("private %d size %d\n", p != 0, (int)HeapSize(h2, 0, p));
    printf("destroy %d\n", HeapDestroy(h2));
    {
        unsigned char *a[6];
        for (i = 0; i < 6; i++) {
            a[i] = malloc(30 * M);
            a[i][0] = (unsigned char)i;
            a[i][30 * M - 1] = (unsigned char)(i + 50);
        }
        for (i = 0; i < 6; i++)
            printf("%d %d ", a[i][0], a[i][30 * M - 1]);
        puts("");
        for (i = 0; i < 6; i += 2)
            free(a[i]);
        for (i = 1; i < 6; i += 2) {
            printf("%d %d ", a[i][0], a[i][30 * M - 1]);
            free(a[i]);
        }
        puts("");
    }
    {
        static unsigned char *a[700];
        int bad = 0;
        for (i = 0; i < 700; i++) {
            a[i] = malloc(100000 + i);
            if (!a[i]) {
                bad++;
                continue;
            }
            memset(a[i], i & 255, 100000 + i);
        }
        for (i = 0; i < 700; i++)
            if (!a[i] || a[i][0] != (i & 255) || a[i][99999 + i] != (i & 255))
                bad++;
        printf("many bad %d\n", bad);
        for (i = 0; i < 700; i++) {
            a[i] = realloc(a[i], 150000);
            if (a[i][99999 + i] != (i & 255))
                bad++;
        }
        printf("regrown bad %d\n", bad);
        for (i = 0; i < 700; i++)
            free(a[i]);
    }
    p = malloc(0x7f000);
    p[0x7efff] = 1;
    printf("edge %d\n", (int)_msize(p));
    free(p);
    return 0;
}
