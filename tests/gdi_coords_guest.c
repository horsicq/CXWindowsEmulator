#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    static BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), 32, -32, 1, 32}};
    static DWORD *px;
    static RECT r = {0, 0, 32, 32}, box;
    HDC d = CreateCompatibleDC(NULL);
    HBITMAP bitmap = CreateDIBSection(d, &bi, DIB_RGB_COLORS, (void **)&px, NULL, 0);
    HGDIOBJ old_bitmap = SelectObject(d, bitmap);
    POINT p = {1, 1};
    int saved;
    if (!d || !bitmap || !px) ExitProcess(1);
    if (!SetViewportOrgEx(d, 3, 4, NULL) || !LPtoDP(d, &p, 1) || p.x != 4 || p.y != 5) ExitProcess(2);
    if (!DPtoLP(d, &p, 1) || p.x != 1 || p.y != 1 || !SetViewportOrgEx(d, 0, 0, &p) || p.x != 3 || p.y != 4)
        ExitProcess(3);
    if (IntersectClipRect(d, 5, 5, 8, 8) != COMPLEXREGION || GetClipBox(d, &box) != SIMPLEREGION ||
        box.left != 5 || box.top != 5 || box.right != 8 || box.bottom != 8) ExitProcess(4);
    if (!FillRect(d, &r, GetStockObject(WHITE_BRUSH))) ExitProcess(5);
    GdiFlush();
    if ((px[6 * 32 + 6] & 0xffffff) != 0xffffff || (px[20 * 32 + 20] & 0xffffff)) ExitProcess(6);
    saved = SaveDC(d);
    if (!saved || !RectVisible(d, &r) || !ExcludeClipRect(d, 4, 4, 9, 9) || RectVisible(d, &r)) ExitProcess(7);
    if (!SetWindowOrgEx(d, -2, 1, NULL) || !GetWindowOrgEx(d, &p) || p.x != -2 || p.y != 1 ||
        SetMapMode(d, MM_ANISOTROPIC) != MM_TEXT || !SetWindowExtEx(d, 1, 1, NULL) ||
        !SetViewportExtEx(d, 2, 3, NULL)) ExitProcess(8);
    p.x = p.y = 3;
    if (!LPtoDP(d, &p, 1) || p.x != 10 || p.y != 6 || !RestoreDC(d, saved)) ExitProcess(9);
    if (GetMapMode(d) != MM_TEXT || !RectVisible(d, &r) || !GetWindowOrgEx(d, &p) || p.x || p.y) ExitProcess(10);
    if (!SetViewportOrgEx(d, 5, 5, NULL) || !GetClipBox(d, &box) || box.left || box.top || box.right != 3) ExitProcess(11);
    if (SetPixel(d, 1, 1, RGB(255, 0, 0)) != RGB(255, 0, 0) || GetPixel(d, 1, 1) != RGB(255, 0, 0) ||
        GetPixel(d, 6, 6) != CLR_INVALID) ExitProcess(12);
    GdiFlush();
    if ((px[6 * 32 + 6] & 0xffffff) != 0xff0000) ExitProcess(13);
    SelectObject(d, old_bitmap);
    DeleteObject(bitmap);
    DeleteDC(d);
    ExitProcess(0);
}
