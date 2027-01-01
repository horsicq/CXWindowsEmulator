/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <stdio.h>
static DWORD *mk(HDC *m, int w, int h, int fill) {
    BITMAPINFO b = {{40, w, -h, 1, 32}};
    DWORD *p;
    *m = CreateCompatibleDC(0);
    SelectObject(*m, CreateDIBSection(*m, &b, 0, (void **)&p, 0, 0));
    for (int i = 0; i < w * h; i++)
        p[i] = fill ? i + 1 : 0;
    return p;
}
int main(void) {
    SetErrorMode(0x8007);
    HDC s, d;
    mk(&s, 10, 10, 1);
    DWORD *q = mk(&d, 24, 24, 0);
    SetStretchBltMode(d, 3);
    int T[][4] = {{6, 5, 7, 10}, {6, 5, 7, 6}, {6, 5, 7, 4}, {6, 5, 12, 6}, {6, 5, 6, 6},
                  {6, 5, 7, 5},  {6, 5, 5, 4}, {6, 5, 5, 9}, {9, 9, 4, 10}, {9, 9, 9, 4}};
    for (int i = 0; i < 10; i++) {
        int *t = T[i];
        memset(q, 0, 24 * 24 * 4);
        BOOL r = StretchBlt(d, 0, 0, t[2], t[3], s, 0, 0, t[0], t[1], SRCCOPY);
        GdiFlush();
        printf("%dx%d>%dx%d %d cols", t[0], t[1], t[2], t[3], r);
        for (int x = 0; x < t[2]; x++)
            printf(" %lu", (q[x] - 1) % 10);
        printf(" rows");
        for (int y = 0; y < t[3]; y++)
            printf(" %lu", (q[y * 24] - 1) / 10);
        puts("");
    }
    return 0;
}
