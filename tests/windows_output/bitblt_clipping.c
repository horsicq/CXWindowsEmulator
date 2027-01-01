/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <stdio.h>
static DWORD *mk(HDC *m, int w, int h, int fill) {
    BITMAPINFO b = {{40, w, -h, 1, 32}};
    DWORD *p;
    *m = CreateCompatibleDC(0);
    SelectObject(*m, CreateDIBSection(*m, &b, 0, (void **)&p, 0, 0));
    for (int i = 0; i < w * h; i++)
        p[i] = fill ? (i * 0x010307 + 0x10) : 0;
    return p;
}
int main(void) {
    SetErrorMode(0x8007);
    HDC s, d;
    mk(&s, 6, 5, 1);
    DWORD *q = mk(&d, 8, 7, 0);
    int T[][8] = {{-2, -1, 6, 5, 0, 0, 6, 5}, {5, 4, 6, 5, 0, 0, 6, 5}, {-3, -3, 20, 18, 0, 0, 6, 5},
                  {0, 0, 16, 14, 1, 1, 3, 2}, {9, 0, 6, 5, 0, 0, 6, 5}, {0, -9, 6, 5, 0, 0, 6, 5},
                  {-20, 0, 6, 5, 0, 0, 6, 5}, {7, 6, 1, 1, 2, 2, 1, 1}, {-1, 2, 12, 10, 0, 0, 6, 5}};
    for (int i = 0; i < 9; i++)
        for (int k = 0; k < 2; k++) {
            int *t = T[i];
            memset(q, 0, 8 * 7 * 4);
            SetLastError(0);
            BOOL r;
            if (k)
                r = StretchBlt(d, t[0], t[1], t[2], t[3], s, t[4], t[5], t[6], t[7], SRCCOPY);
            else if (t[2] == t[6] && t[3] == t[7])
                r = BitBlt(d, t[0], t[1], t[2], t[3], s, t[4], t[5], SRCCOPY);
            else
                continue;
            GdiFlush();
            DWORD e = GetLastError();
            printf("%d/%d %d %lu", i, k, r, r ? 0 : e);
            for (int j = 0; j < 56; j++)
                printf("%s%lx", j % 8 ? "," : " ", q[j] & 0xffffff);
            puts("");
        }
    return 0;
}
