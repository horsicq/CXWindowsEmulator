/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <stdio.h>
#include <string.h>
static HDC m;
static DWORD *px;
static HBITMAP bm;
static void clr(void) {
    int i;
    for (i = 0; i < 24 * 20; i++)
        px[i] = 0x112233;
}
static void dump(const char *t) {
    unsigned h = 2166136261u;
    int i;
    GdiFlush();
    for (i = 0; i < 24 * 20; i++)
        h = (h ^ (px[i] & 0xffffff)) * 16777619u;
    printf("%s %08x", t, h);
    for (i = 0; i < 10; i++)
        printf(" %06lx", px[24 * 3 + i] & 0xffffff);
    puts("");
}
static void use(HBRUSH b, const char *t) {
    RECT r = {2, 1, 21, 17};
    LOGBRUSH l;
    int n;
    HGDIOBJ o;
    memset(&l, 0, sizeof l);
    SetLastError(77);
    n = GetObjectA(b, sizeof l, &l);
    printf("== %s %d obj %d type %lu style %u color %lx\n", t, b != 0, n, GetObjectType(b), l.lbStyle, l.lbColor);
    clr();
    printf("%d ", FillRect(m, &r, b));
    dump("fill");
    o = SelectObject(m, b);
    clr();
    PatBlt(m, 1, 2, 20, 15, PATCOPY);
    dump("patcopy");
    clr();
    PatBlt(m, 1, 2, 20, 15, PATINVERT);
    dump("patinv");
    clr();
    PatBlt(m, -3, -2, 20, 15, 0xA000C9);
    dump("patand");
    clr();
    Rectangle(m, 1, 1, 20, 18);
    dump("rect");
    SetTextColor(m, 0x0000ff);
    SetBkColor(m, 0x00ff00);
    clr();
    PatBlt(m, 0, 0, 24, 20, PATCOPY);
    dump("colors");
    SetTextColor(m, 0);
    SetBkColor(m, 0xffffff);
    clr();
    {
        HDC s = CreateCompatibleDC(m);
        HBITMAP c = CreateCompatibleBitmap(m, 8, 8);
        HGDIOBJ q = SelectObject(s, c);
        PatBlt(s, 0, 0, 8, 8, WHITENESS);
        PatBlt(s, 2, 2, 3, 3, BLACKNESS);
        BitBlt(m, 3, 3, 8, 8, s, 0, 0, 0xE20746);
        dump("ternary");
        SelectObject(s, q);
        DeleteObject(c);
        DeleteDC(s);
    }
    SelectObject(m, o);
    printf("del %d\n", DeleteObject(b));
}
int main(void) {
    BITMAPINFO bi;
    struct {
        BITMAPINFOHEADER h;
        RGBQUAD c[2];
        DWORD d[8];
    } mono;
    struct {
        BITMAPINFOHEADER h;
        BYTE d[5 * 18];
    } rgb;
    int i;
    HGLOBAL g;
    void *q;
    SetErrorMode(0x8007);
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = 40;
    bi.bmiHeader.biWidth = 24;
    bi.bmiHeader.biHeight = -20;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    m = CreateCompatibleDC(0);
    bm = CreateDIBSection(m, &bi, 0, (void **)&px, 0, 0);
    SelectObject(m, bm);
    memset(&mono, 0, sizeof mono);
    mono.h.biSize = 40;
    mono.h.biWidth = 8;
    mono.h.biHeight = 8;
    mono.h.biPlanes = 1;
    mono.h.biBitCount = 1;
    mono.c[0].rgbRed = 200;
    mono.c[1].rgbBlue = 150;
    for (i = 0; i < 8; i++)
        mono.d[i] = 0x35 + i * 17;
    memset(&rgb, 0, sizeof rgb);
    rgb.h.biSize = 40;
    rgb.h.biWidth = 5;
    rgb.h.biHeight = 5;
    rgb.h.biPlanes = 1;
    rgb.h.biBitCount = 24;
    for (i = 0; i < 5 * 16; i++)
        rgb.d[i] = (BYTE)(i * 37 + 5);
    use(CreateDIBPatternBrushPt(&mono, DIB_RGB_COLORS), "ptmono");
    use(CreateDIBPatternBrushPt(&rgb, DIB_RGB_COLORS), "ptrgb");
    rgb.h.biHeight = -5;
    use(CreateDIBPatternBrushPt(&rgb, DIB_RGB_COLORS), "pttop");
    rgb.h.biHeight = 5;
    g = GlobalAlloc(GMEM_MOVEABLE, sizeof mono);
    q = GlobalLock(g);
    memcpy(q, &mono, sizeof mono);
    GlobalUnlock(g);
    {
        HBRUSH b = CreateDIBPatternBrush(g, DIB_RGB_COLORS);
        GlobalFree(g);
        use(b, "hmono");
    }
    g = GlobalAlloc(GMEM_FIXED, sizeof rgb);
    memcpy(g, &rgb, sizeof rgb);
    {
        HBRUSH b = CreateDIBPatternBrush(g, DIB_RGB_COLORS);
        GlobalFree(g);
        use(b, "hrgb");
    }
    {
        WORD w[8] = {0x55, 0xaa, 0x0f, 0xf0, 0x33, 0xcc, 0x01, 0x80};
        HBITMAP b = CreateBitmap(8, 8, 1, 1, w);
        HBRUSH r = CreatePatternBrush(b);
        DeleteObject(b);
        use(r, "pmono");
    }
    {
        HDC s = CreateCompatibleDC(m);
        HBITMAP c = CreateCompatibleBitmap(m, 6, 7);
        HGDIOBJ z = SelectObject(s, c);
        HBRUSH r;
        PatBlt(s, 0, 0, 6, 7, WHITENESS);
        SetPixel(s, 1, 1, 0x0000ff);
        SetPixel(s, 4, 3, 0x00ff00);
        SelectObject(s, z);
        r = CreatePatternBrush(c);
        DeleteObject(c);
        DeleteDC(s);
        use(r, "pcolor");
    }
    {
        POINT o = {9, 9};
        HBRUSH b = CreateDIBPatternBrushPt(&mono, 0);
        int k = SetBrushOrgEx(m, 3, 2, &o);
        printf("org %d %ld %ld\n", k, o.x, o.y);
        use(b, "org");
        GetBrushOrgEx(m, &o);
        printf("get %ld %ld\n", o.x, o.y);
        SetBrushOrgEx(m, -3, -1, 0);
        use(CreateDIBPatternBrushPt(&rgb, 0), "orgneg");
    }
    SetLastError(77);
    {
        HBRUSH b = CreatePatternBrush((HBITMAP)0x1234);
        printf("bad %d %lu\n", b != 0, GetLastError());
    }
    SetLastError(77);
    {
        HBRUSH b = CreateDIBPatternBrushPt(0, 0);
        printf("null %d %lu\n", b != 0, GetLastError());
    }
    SetLastError(77);
    {
        HBRUSH b = CreateDIBPatternBrush(0, 0);
        printf("hnull %d %lu\n", b != 0, GetLastError());
    }
    SetLastError(77);
    {
        HBRUSH b = CreateDIBPatternBrushPt(&mono, 7);
        printf("usage %d %lu\n", b != 0, GetLastError());
    }
    return 0;
}
