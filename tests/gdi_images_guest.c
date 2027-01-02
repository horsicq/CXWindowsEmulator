/* SPDX-License-Identifier: MIT */
/* Brushes, ellipses, stretching, DIB forms and icons; every value was measured on Windows 11. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#define SIDE 40
#define CHECK(code, condition) do { if (!(condition)) ExitProcess(code); } while (0)
static DWORD *pixels;
static HDC dc;
static struct { BITMAPINFOHEADER header; DWORD colors[256]; BYTE bits[64]; } dib;

static DWORD at(int x, int y) { return pixels[y * SIDE + x] & 0xffffff; }
static void clear(DWORD color) { for (volatile int i = 0; i < SIDE * SIDE; ++i) pixels[i] = color; }
static BITMAPINFO *info(int width, int height, int bits, DWORD compression)
{
    for (int i = 0; i < 256; ++i) dib.colors[i] = (DWORD)i * 0x010203;
    dib.header.biSize = sizeof(dib.header);
    dib.header.biWidth = width;
    dib.header.biHeight = height;
    dib.header.biPlanes = 1;
    dib.header.biBitCount = (WORD)bits;
    dib.header.biCompression = compression;
    dib.header.biSizeImage = compression == BI_RLE8 ? 22 : 0;
    return (BITMAPINFO *)&dib;
}

static void brushes(void)
{
    static const BYTE row0[6][8] = {{9, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 1, 0, 0, 0}, {1, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 1},
                                   {0, 0, 0, 0, 1, 0, 0, 0}, {1, 0, 0, 0, 0, 0, 0, 1}};
    RECT box = {0, 0, 16, 16};
    LOGBRUSH logical;
    SetBkColor(dc, 0x00ff00);
    for (int style = 0; style < 6; ++style) {
        HBRUSH brush = CreateHatchBrush(style, 0x563412);
        CHECK(1, brush && GetObjectW(brush, sizeof(logical), &logical) == sizeof(logical));
        CHECK(2, logical.lbStyle == BS_HATCHED && logical.lbColor == 0x563412 && logical.lbHatch == (ULONG_PTR)style);
        clear(0);
        FillRect(dc, &box, brush);
        GdiFlush();
        for (int x = 0; x < 8; ++x) CHECK(3, at(x, 0) == (row0[style][x] == 1 ? 0x123456u : 0x00ff00u) && at(x, 8) == at(x, 0));
        DeleteObject(brush);
    }
    CHECK(4, !CreateHatchBrush(-1, 0));
    HGDIOBJ old = SelectObject(dc, CreateHatchBrush(HS_VERTICAL, 0xff));
    HGDIOBJ pen = SelectObject(dc, GetStockObject(NULL_PEN));
    SetBkMode(dc, TRANSPARENT);
    clear(7);
    Rectangle(dc, 0, 0, 10, 10);
    GdiFlush();
    CHECK(5, at(4, 0) == 0xff0000 && at(3, 0) == 7 && at(4, 8) == 0xff0000 && at(4, 9) == 7);
    SetBkMode(dc, OPAQUE);
    DeleteObject(SelectObject(dc, old));
    SelectObject(dc, pen);
}

static void ellipses(void)
{
    static const BYTE outline[20] = {8, 5, 4, 3, 2, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 2, 3, 4, 5, 8};
    static const BYTE area[19] = {8, 5, 4, 3, 2, 1, 1, 1, 0, 0, 0, 1, 1, 1, 2, 3, 4, 5, 8};
    for (int kind = 0; kind < 2; ++kind) {
        HGDIOBJ pen = SelectObject(dc, GetStockObject(kind ? NULL_PEN : BLACK_PEN));
        clear(7);
        Ellipse(dc, 0, 0, 20, 20);
        GdiFlush();
        for (int y = 0; y < 20 - kind; ++y) {
            int x = 0;
            while (x < 20 && at(x, y) == 7) ++x;
            CHECK(10 + kind, x == (kind ? area[y] : outline[y]));
        }
        CHECK(12, !kind || at(18, 19) == 7);
        SelectObject(dc, pen);
    }
}

static void stretching(void)
{
    DWORD source[20];
    for (int i = 0; i < 20; ++i) source[i] = (DWORD)i;
    BITMAPINFO *form = info(4, 5, 32, 0);
    clear(255);
    CHECK(20, GetStretchBltMode(dc) == BLACKONWHITE && StretchDIBits(dc, 1, 1, 2, 2, 1, 1, 2, 2, source, form, 0, SRCCOPY) == 5);
    GdiFlush();
    CHECK(21, at(1, 1) == 9 && at(2, 1) == 10 && at(1, 2) == 5 && at(3, 1) == 255);
    StretchDIBits(dc, 0, 0, 2, 2, 0, 0, 4, 5, source, form, 0, SRCCOPY); /* joined by AND */
    GdiFlush();
    CHECK(22, at(0, 0) == 0 && at(1, 0) == 2);
    CHECK(23, SetStretchBltMode(dc, COLORONCOLOR) == BLACKONWHITE);
    StretchDIBits(dc, 4, 0, -4, 5, 0, 0, 4, 5, source, form, 0, SRCCOPY);
    GdiFlush();
    CHECK(24, at(1, 0) == 19 && at(4, 0) == 16 && at(1, 4) == 3);
    form = info(4, -5, 32, 0);
    clear(255);
    CHECK(25, SetDIBitsToDevice(dc, 0, 0, 4, 5, 0, 0, 1, 3, source, form, 0) == 3);
    GdiFlush();
    CHECK(26, at(0, 0) == 255 && at(0, 1) == 0 && at(0, 3) == 8 && at(0, 4) == 255);
    HDC other = CreateCompatibleDC(dc);
    HBITMAP bitmap = CreateBitmap(5, 1, 1, 32, source);
    HGDIOBJ old = SelectObject(other, bitmap);
    StretchBlt(dc, 6, 0, -7, 1, other, 0, 0, 5, 1, SRCCOPY);
    GdiFlush();
    CHECK(27, at(0, 0) == 4 && at(1, 0) == 3 && at(2, 0) == 3 && at(3, 0) == 2 && at(4, 0) == 1 && at(6, 0) == 0);
    clear(0x0f);
    SetStretchBltMode(dc, BLACKONWHITE);
    CHECK(28, BitBlt(dc, 1, 0, 5, 1, other, -2, 0, SRCERASE));
    GdiFlush();
    CHECK(29, at(2, 0) == 0x0f && at(3, 0) == (0 & ~0x0f) && at(4, 0) == (1 & ~0x0f));
    SelectObject(other, old);
    DeleteObject(bitmap);
    DeleteDC(other);
}

static void forms(void)
{
    static const BYTE rle[22] = {2, 1, 1, 2, 0, 3, 3, 4, 5, 0, 0, 0, 1, 7, 0, 2, 2, 1, 3, 6, 0, 1};
    static const WORD words[8] = {0x7c00, 0x03e0, 0x001f, 0x1234, 0xffff, 0x8421, 1, 2};
    clear(9);
    BITMAPINFO *form = info(6, 4, 8, BI_RLE8);
    CHECK(30, StretchDIBits(dc, 0, 0, 6, 4, 0, 0, 6, 4, rle, form, 0, SRCCOPY) == 4);
    GdiFlush();
    CHECK(31, at(0, 3) == 0x010203 && at(5, 3) == 0x05 * 0x010203 && at(0, 2) == 0x070e15 && at(3, 1) == 0x060c12 && at(0, 1) == 9);
    form = info(4, 2, 16, BI_BITFIELDS);
    dib.colors[0] = 0xf800;
    dib.colors[1] = 0x07e0;
    dib.colors[2] = 0x001f;
    CHECK(32, StretchDIBits(dc, 0, 0, 4, 2, 0, 0, 4, 2, words, form, 0, SRCCOPY) == 2);
    GdiFlush();
    CHECK(33, at(0, 0) == 0xffffff && at(2, 1) == 0x0000ff);
    form = info(2, 2, 8, 0);
    for (int i = 0; i < 256; ++i) ((WORD *)dib.colors)[i] = (WORD)i;
    BYTE *bits = (BYTE *)dib.colors + 512;
    bits[0] = 1;
    bits[1] = 2;
    bits[4] = 9;
    bits[5] = 3;
    HBRUSH brush = CreateDIBPatternBrushPt(form, DIB_PAL_COLORS);
    RECT box = {0, 0, 4, 4};
    CHECK(34, brush && FillRect(dc, &box, brush));
    GdiFlush();
    CHECK(35, at(0, 0) == 0xa6caf0 && at(1, 0) == 0x808000 && at(0, 1) == 0x800000 && at(1, 1) == 0x008000);
    DeleteObject(brush);
    CHECK(36, !CreateDIBPatternBrushPt(info(6, 4, 8, BI_RLE8), DIB_RGB_COLORS) && GetLastError() == ERROR_INVALID_PARAMETER);
}

static void icons(void)
{
    BYTE mask[32];
    static DWORD color[256];
    ICONINFO data, copy;
    BITMAP shape;
    for (int i = 0; i < 32; ++i) mask[i] = i & 1 ? 0xff : 0;
    for (int i = 0; i < 256; ++i) color[i] = (i & 15) < 8 ? 0x112233 : 0x0f;
    HICON icon = CreateIcon(NULL, 16, 16, 1, 32, mask, (BYTE *)color);
    CHECK(40, icon && GetIconInfo(icon, &data) && data.fIcon && data.xHotspot == 8 && data.yHotspot == 8);
    CHECK(41, GetObjectW(data.hbmMask, sizeof(shape), &shape) && shape.bmWidth == 16 && shape.bmHeight == 16 && shape.bmBitsPixel == 1);
    CHECK(42, GetObjectW(data.hbmColor, sizeof(shape), &shape) && shape.bmBitsPixel == 32);
    clear(0xff);
    CHECK(43, DrawIconEx(dc, 1, 1, icon, 0, 0, 0, NULL, DI_NORMAL));
    GdiFlush();
    CHECK(44, at(1, 1) == 0x112233 && at(16, 1) == (0xff ^ 0x0f) && at(0, 1) == 0xff);
    CHECK(45, DrawIcon(dc, 0, 0, icon)); /* always 32 by 32 */
    GdiFlush();
    CHECK(46, at(31, 31) == (0xff ^ 0x0f) && at(32, 0) == 0xff);
    data.fIcon = FALSE;
    data.xHotspot = 3;
    data.yHotspot = 4;
    HICON cursor = CreateIconIndirect(&data);
    CHECK(47, cursor && GetIconInfo(cursor, &copy) && !copy.fIcon && copy.xHotspot == 3 && copy.yHotspot == 4);
    HICON small = (HICON)CopyImage(icon, IMAGE_ICON, 8, 8, 0), mono = (HICON)CopyImage(icon, IMAGE_ICON, 0, 0, LR_MONOCHROME);
    CHECK(48, small && mono && GetIconInfo(small, &copy) && GetObjectW(copy.hbmColor, sizeof(shape), &shape) && shape.bmWidth == 8);
    clear(0);
    DrawIconEx(dc, 0, 0, small, 0, 0, 0, NULL, DI_IMAGE);
    DrawIconEx(dc, 20, 0, mono, 0, 0, 0, NULL, DI_IMAGE);
    GdiFlush();
    CHECK(49, at(0, 0) == 0x112233 && at(7, 0) == 0x0f && at(20, 0) == 0);
    CHECK(50, DestroyIcon(small) && DestroyIcon(mono) && DestroyIcon(icon) && DestroyCursor((HCURSOR)cursor));
    SetLastError(0);
    CHECK(51, !GetIconInfo((HICON)(ULONG_PTR)0x12345, &copy) && GetLastError() == ERROR_INVALID_CURSOR_HANDLE);
}

void entry(void)
{
    BITMAPINFO canvas = {{sizeof(BITMAPINFOHEADER), SIDE, -SIDE, 1, 32}};
    dc = CreateCompatibleDC(NULL);
    HBITMAP bitmap = CreateDIBSection(dc, &canvas, 0, (void **)&pixels, NULL, 0);
    CHECK(100, dc && bitmap && SelectObject(dc, bitmap));
    brushes();
    ellipses();
    stretching();
    forms();
    icons();
    ExitProcess(0);
}
