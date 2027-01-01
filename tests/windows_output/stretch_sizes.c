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
    mk(&s, 40, 1, 1);
    DWORD *q = mk(&d, 40, 1, 0);
    for (int mode = 3; mode >= 1; mode -= 2) {
        SetStretchBltMode(d, mode);
        for (int sw = 1; sw < 40; sw += (sw < 12 ? 1 : 5))
            for (int cw = 1; cw < 40; cw += (cw < 14 ? 1 : 5)) {
                if (mode == 1 && cw < sw)
                    continue;
                memset(q, 0, 160);
                BOOL r = StretchBlt(d, 0, 0, cw, 1, s, 0, 0, sw, 1, SRCCOPY);
                GdiFlush();
                printf("%d %d>%d %d", mode, sw, cw, r);
                for (int j = 0; j < cw; j++)
                    printf(" %lu", q[j] - 1);
                puts("");
            }
    }
    return 0;
}
