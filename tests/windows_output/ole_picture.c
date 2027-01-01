/* SPDX-License-Identifier: MIT */
#define COBJMACROS
#include <windows.h>
#include <ole2.h>
#include <olectl.h>
#include <stdio.h>
static HGLOBAL file(int w, int h, int bpp, int extra, DWORD *n) {
    int st = (w * bpp + 31) / 32 * 4, pal = bpp <= 8 ? 4 << bpp : 0;
    DWORD size = 54 + pal + st * h;
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, size + extra);
    BYTE *b = GlobalLock(g);
    memset(b, 0, size + extra);
    b[0] = 'B';
    b[1] = 'M';
    *(DWORD *)(b + 2) = size;
    *(DWORD *)(b + 10) = 54 + pal;
    BITMAPINFOHEADER *i = (void *)(b + 14);
    i->biSize = 40;
    i->biWidth = w;
    i->biHeight = h;
    i->biPlanes = 1;
    i->biBitCount = (WORD)bpp;
    i->biXPelsPerMeter = extra * 100;
    for (int k = 0; k < (bpp <= 8 ? 1 << bpp : 0); k++) {
        b[54 + k * 4] = (BYTE)(k * 3);
        b[55 + k * 4] = (BYTE)(k * 5);
        b[56 + k * 4] = (BYTE)(k * 7);
    }
    for (int k = 0; k < st * h; k++)
        b[54 + pal + k] = (BYTE)(k * 13 + 1);
    GlobalUnlock(g);
    *n = size + extra;
    return g;
}
static void one(int w, int h, int bpp, int extra, LONG given) {
    DWORD n;
    HGLOBAL g = file(w, h, bpp, extra, &n);
    IStream *s = 0;
    HRESULT r = CreateStreamOnHGlobal(g, TRUE, &s);
    IPicture *p = (void *)5;
    r = OleLoadPicture(s, given < 0 ? (LONG)n : given, FALSE, &IID_IPicture, (void **)&p);
    printf("%dx%dx%d +%d %ld: %lx %d\n", w, h, bpp, extra, given, r, p != 0);
    LARGE_INTEGER z = {0};
    ULARGE_INTEGER at;
    IStream_Seek(s, z, 1, &at);
    printf(" pos %lu\n", at.LowPart);
    IStream_Release(s);
    if (FAILED(r) || !p)
        return;
    OLE_HANDLE hb = 0;
    SHORT t = 0;
    OLE_XSIZE_HIMETRIC cx = 0, cy = 0;
    BOOL k = 7;
    DWORD a = 0;
    HDC dc = 0;
    r = IPicture_get_Handle(p, &hb);
    printf(" handle %lx %d", r, hb != 0);
    BITMAP bm = {0};
    printf(" obj %d %ld %ld %d", GetObject((HGDIOBJ)(ULONG_PTR)hb, sizeof bm, &bm) > 0, bm.bmWidth, bm.bmHeight,
           bm.bmBitsPixel > 0);
    r = IPicture_get_Type(p, &t);
    printf(" type %lx %d", r, t);
    r = IPicture_get_Width(p, &cx);
    printf(" w %lx %ld", r, cx);
    r = IPicture_get_Height(p, &cy);
    printf(" h %lx %ld", r, cy);
    r = IPicture_get_KeepOriginalFormat(p, &k);
    printf(" keep %lx %d", r, k);
    r = IPicture_get_Attributes(p, &a);
    printf(" attr %lx %lx", r, a);
    dc = (HDC)5;
    r = IPicture_get_CurDC(p, &dc);
    printf(" dc %lx %d\n", r, dc != 0);
    OLE_HANDLE pal = 0;
    r = IPicture_get_hPal(p, &pal);
    printf(" hpal %lx %d\n", r, pal != 0);
    printf(" null %lx %lx\n", IPicture_get_Width(p, 0), IPicture_get_Handle(p, 0));
    HDC m = CreateCompatibleDC(0);
    BITMAPINFO bi = {{40, 16, -16, 1, 32}};
    void *bits;
    HBITMAP d = CreateDIBSection(m, &bi, 0, &bits, 0, 0);
    HGDIOBJ o = SelectObject(m, d);
    r = IPicture_Render(p, m, 0, 0, w, h, 0, cy, cx, -cy, 0);
    GdiFlush();
    printf(" render %lx", r);
    for (int y = 0; y < h && y < 3; y++)
        for (int x = 0; x < w && x < 3; x++)
            printf(" %06lx", ((DWORD *)bits)[y * 16 + x] & 0xffffff);
    puts("");
    memset(bits, 0, 1024);
    r = IPicture_Render(p, m, 1, 2, w * 2, h * 2, 0, cy, cx, -cy, 0);
    GdiFlush();
    printf(" render2 %lx", r);
    for (int y = 0; y < 5; y++)
        printf(" %06lx", ((DWORD *)bits)[y * 16 + 2] & 0xffffff);
    puts("");
    r = IPicture_Render(p, m, 0, 0, w, h, 0, cy, 0, -cy, 0);
    printf(" zero %lx", r);
    r = IPicture_Render(p, 0, 0, 0, w, h, 0, cy, cx, -cy, 0);
    printf(" nodc %lx\n", r);
    IUnknown *u = 0;
    IDispatch *di = 0;
    IPersistStream *ps = 0;
    IConnectionPointContainer *cc = 0;
    r = IPicture_QueryInterface(p, &IID_IUnknown, (void **)&u);
    printf(" unk %lx %d", r, (void *)u == (void *)p);
    void *q = (void *)5;
    r = IPicture_QueryInterface(p, &IID_IStorage, &q);
    printf(" no %lx %d\n", r, q != 0);
    if (u)
        IUnknown_Release(u);
    if (di)
        IDispatch_Release(di);
    if (ps)
        IPersistStream_Release(ps);
    printf(" ref %lu", IPicture_AddRef(p));
    printf(" %lu", IPicture_Release(p));
    SelectObject(m, o);
    DeleteDC(m);
    DeleteObject(d);
    printf(" last %lu", IPicture_Release(p));
    printf(" gone %d\n", GetObject((HGDIOBJ)(ULONG_PTR)hb, sizeof bm, &bm));
}
int main(void) {
    SetErrorMode(0x8007);
    setvbuf(stdout, 0, _IONBF, 0);
    CoInitialize(0);
    int B[] = {1, 4, 8, 16, 24, 32};
    for (int i = 0; i < 6; i++)
        one(7, 5, B[i], 0, -1);
    one(3, 4, 24, 30, -1);
    one(16, 9, 24, 0, 0);
    one(80, 245, 8, 0, -1);
    one(7, 5, 24, 0, 30);
    IStream *s = 0;
    IPicture *p = (void *)5;
    HGLOBAL g = GlobalAlloc(2, 64);
    BYTE *b = GlobalLock(g);
    memset(b, 'x', 64);
    GlobalUnlock(g);
    CreateStreamOnHGlobal(g, TRUE, &s);
    HRESULT r = OleLoadPicture(s, 64, 0, &IID_IPicture, (void **)&p);
    printf("bad %lx %d\n", r, p != 0);
    p = (void *)5;
    r = OleLoadPicture(0, 64, 0, &IID_IPicture, (void **)&p);
    printf("nostream %lx %d\n", r, p != 0);
    DWORD n;
    g = file(7, 5, 24, 0, &n);
    CreateStreamOnHGlobal(g, TRUE, &s);
    p = (void *)5;
    r = OleLoadPicture(s, n, 0, &IID_IStorage, (void **)&p);
    printf("badiid %lx %d\n", r, p != 0);
    return 0;
}
