#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    static BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), 32, -32, 1, 32}};
    static POINT curve[] = {{0, 0}, {1, 1}, {2, 2}, {3, 3}};
    static POINT line[] = {{10, 15}, {20, 15}, {20, 25}};
    static DWORD *px;
    HDC d = CreateCompatibleDC(NULL);
    HBITMAP bitmap = CreateDIBSection(d, &bi, DIB_RGB_COLORS, (void **)&px, NULL, 0);
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
    HGDIOBJ old_pen, old_bitmap;
    POINT pos;
    if (!d || !bitmap || !pen) ExitProcess(1);
    old_bitmap = SelectObject(d, bitmap);
    old_pen = SelectObject(d, pen);
    if (!old_pen || !MoveToEx(d, 0, 0, NULL) || !LineTo(d, 10, 0)) ExitProcess(2);
    GdiFlush();
    if ((px[5] & 0xffffff) != 0xff0000 || px[10]) ExitProcess(3);
    SelectObject(d, GetStockObject(WHITE_BRUSH));
    if (!Rectangle(d, 2, 2, 12, 12)) ExitProcess(4);
    GdiFlush();
    if ((px[2 * 32 + 2] & 0xffffff) != 0xff0000 || (px[5 * 32 + 5] & 0xffffff) != 0xffffff) ExitProcess(5);
    if (SetPixel(d, 31, 31, RGB(1, 2, 3)) != RGB(1, 2, 3)) ExitProcess(6);
    GdiFlush();
    if ((px[31 * 32 + 31] & 0xffffff) != 0x010203) ExitProcess(7);
    if (!Polyline(d, line, 3) || !GetCurrentPositionEx(d, &pos) || pos.x != 10 || pos.y != 0 ||
        GetPixel(d, 15, 15) != RGB(255, 0, 0) || GetPixel(d, 20, 20) != RGB(255, 0, 0)) ExitProcess(8);
    if (SetROP2(d, R2_NOT) != R2_COPYPEN || !Polyline(d, line, 3) || GetPixel(d, 15, 15) != RGB(0, 255, 255))
        ExitProcess(9);
    if (!RoundRect(d, 0, 0, 9, 9, 2, 2) || !Arc(d, 0, 0, 9, 9, 0, 0, 5, 5) || !PolyBezier(d, curve, 4))
        ExitProcess(10);
    if (SetROP2(d, R2_COPYPEN) != R2_NOT || !RoundRect(d, 22, 0, 32, 10, 8, 8) ||
        GetPixel(d, 22, 0) != 0 || GetPixel(d, 26, 0) != RGB(255, 0, 0) || GetPixel(d, 26, 5) != RGB(255, 255, 255))
        ExitProcess(11);
    if (!Arc(d, 22, 12, 30, 20, 30, 16, 26, 12) ||
        (GetPixel(d, 30, 16) != RGB(255, 0, 0) && GetPixel(d, 29, 16) != RGB(255, 0, 0))) ExitProcess(12);
    if (!PolyBezier(d, curve, 4) || GetPixel(d, 1, 1) != RGB(255, 0, 0)) ExitProcess(13);
    SelectObject(d, old_pen);
    SelectObject(d, old_bitmap);
    DeleteObject(pen);
    DeleteObject(bitmap);
    DeleteDC(d);
    ExitProcess(0);
}
