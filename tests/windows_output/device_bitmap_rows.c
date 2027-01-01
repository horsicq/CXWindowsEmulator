/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <stdio.h>
#include <string.h>
static void dump(HBITMAP b, int w, int h, const char *t) {
    HDC m = CreateCompatibleDC(0);
    HGDIOBJ o = SelectObject(m, b);
    int x, y;
    printf("%s:", t);
    for (y = 0; y < h; y++) {
        printf(" ");
        for (x = 0; x < w; x++)
            printf("%c", GetPixel(m, x, y) ? '1' : '0');
    }
    puts("");
    SelectObject(m, o);
    DeleteDC(m);
}
int main(void) {
    WORD w[4] = {0x0080, 0x00c0, 0x00e0, 0x00f0};
    DWORD c[4 * 3] = {1, 0, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1};
    BYTE r[64];
    int i, n;
    HBITMAP b, d;
    SetErrorMode(0x8007);
    struct {
        BITMAPINFOHEADER h;
        RGBQUAD q[2];
        DWORD d[4];
    } bi;
    b = CreateBitmap(8, 4, 1, 1, w);
    dump(b, 8, 4, "mono");
    memset(r, 0xcc, 64);
    n = GetBitmapBits(b, 64, r);
    printf("%d", n);
    for (i = 0; i < 8; i++)
        printf(" %02x", r[i]);
    puts("");
    w[0] = 0x0f;
    printf("%ld ", SetBitmapBits(b, 8, w));
    dump(b, 8, 4, "set");
    d = CreateBitmap(4, 3, 1, 32, c);
    dump(d, 4, 3, "c32");
    {
        HDC s = GetDC(0);
        d = CreateCompatibleBitmap(s, 4, 3);
        SetBitmapBits(d, 48, c);
        dump(d, 4, 3, "compat");
        GetBitmapBits(d, 48, r);
        for (i = 0; i < 12; i++)
            printf(" %lx", ((DWORD *)r)[i] & 0xffffff);
        puts("");
    }
    memset(&bi, 0, sizeof bi);
    bi.h.biSize = 40;
    bi.h.biWidth = 8;
    bi.h.biHeight = 4;
    bi.h.biPlanes = 1;
    bi.h.biBitCount = 1;
    bi.q[1].rgbRed = bi.q[1].rgbGreen = bi.q[1].rgbBlue = 255;
    bi.d[0] = 0x80;
    bi.d[1] = 0xc0;
    bi.d[2] = 0xe0;
    bi.d[3] = 0xf0;
    {
        HDC s = GetDC(0);
        d = CreateDIBitmap(s, &bi.h, CBM_INIT, bi.d, (BITMAPINFO *)&bi, 0);
        dump(d, 8, 4, "dibitmap");
        memset(bi.d, 0, 16);
        n = GetDIBits(s, b, 0, 4, bi.d, (BITMAPINFO *)&bi, 0);
        printf("%d", n);
        for (i = 0; i < 4; i++)
            printf(" %lx", bi.d[i] & 0xff);
        puts("");
    }
    {
        HDC s = GetDC(0), m = CreateCompatibleDC(s);
        d = CreateCompatibleBitmap(s, 3, 3);
        SelectObject(m, d);
        PatBlt(m, 0, 0, 3, 3, BLACKNESS);
        SetPixel(m, 1, 0, 0xffffff);
        SetPixel(m, 2, 1, 255);
        GetBitmapBits(d, 36, r);
        for (i = 0; i < 9; i++)
            printf(" %lx", ((DWORD *)r)[i] & 0xffffff);
        puts("");
    }
    return 0;
}
