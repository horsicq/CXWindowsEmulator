#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static HDC canvas(DWORD **pixels)
{
    static BITMAPINFO dib;
    HDC dc = CreateCompatibleDC(NULL);
    dib.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    dib.bmiHeader.biWidth = 16;
    dib.bmiHeader.biHeight = -16;
    dib.bmiHeader.biPlanes = 1;
    dib.bmiHeader.biBitCount = 32;
    HBITMAP image = CreateDIBSection(dc, &dib, DIB_RGB_COLORS, (void **)pixels, NULL, 0);
    if (!dc || !image || !*pixels || !SelectObject(dc, image)) ExitProcess(1);
    return dc;
}

void entry(void)
{
    DWORD *p, *q;
    HDC d = canvas(&p), src = canvas(&q);
    static const POINT triangle[] = {{1, 1}, {14, 1}, {1, 14}};
    static const POINT clipped[] = {{-10, -5}, {6, -5}, {6, 6}, {-10, 6}};
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 128, 0};
    SelectObject(d, CreateSolidBrush(RGB(1, 2, 3)));
    if (!Ellipse(d, 0, 0, 16, 16) || (p[8 * 16 + 8] & 0xffffff) != 0x010203) ExitProcess(2);
    if (GetPixel(d, 3, 3) != RGB(1, 2, 3) || GetPixel(d, -1, 0) != CLR_INVALID) ExitProcess(3);
    SelectObject(d, CreateSolidBrush(RGB(17, 34, 51)));
    if (!Polygon(d, triangle, 3) || GetPixel(d, 4, 4) != RGB(17, 34, 51) ||
        GetPixel(d, 8, 8) != RGB(1, 2, 3)) ExitProcess(4);
    SelectObject(d, GetStockObject(NULL_PEN));
    if (!Polygon(d, clipped, 4) || GetPixel(d, 0, 0) != RGB(17, 34, 51)) ExitProcess(5);
    SelectObject(d, GetStockObject(NULL_BRUSH));
    if (!Ellipse(d, -5, -5, 6, 6) || GetPixel(d, 0, 0) != RGB(17, 34, 51)) ExitProcess(6);
    p[0] = 0x0000ff;
    q[0] = 0xff0000;
    if (!AlphaBlend(d, 0, 0, 1, 1, src, 0, 0, 1, 1, blend) || (p[0] & 0xffffff) != 0x80007f) ExitProcess(7);
    blend.SourceConstantAlpha = 255;
    blend.AlphaFormat = AC_SRC_ALPHA;
    q[0] = 0x80008000;
    p[0] = p[17] = 0x0000ff;
    if (!AlphaBlend(d, 0, 0, 2, 2, src, 0, 0, 1, 1, blend) ||
        (p[0] & 0xffffff) != 0x00807f || GetPixel(d, 1, 1) != RGB(0, 128, 127)) ExitProcess(8);
    blend.SourceConstantAlpha = 0;
    if (!AlphaBlend(d, 0, 0, 1, 1, src, 0, 0, 1, 1, blend) || (p[0] & 0xffffff) != 0x00807f) ExitProcess(9);
    blend.BlendFlags = 1;
    if (AlphaBlend(d, 0, 0, 1, 1, src, 0, 0, 1, 1, blend)) ExitProcess(10);
    ExitProcess(0);
}
