#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    static BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), 32, -32, 1, 32}};
    static volatile DWORD *px;
    static RECT r = {0, 0, 32, 32};
    HDC d = CreateCompatibleDC(NULL);
    HBITMAP bitmap = CreateDIBSection(d, &bi, DIB_RGB_COLORS, (void **)&px, NULL, 0);
    HGDIOBJ old_bitmap = SelectObject(d, bitmap);
    int i, k, n;
    if (!d || !bitmap || !px) ExitProcess(1);
    SetTextColor(d, RGB(255, 255, 255));
    SetBkMode(d, TRANSPARENT);
    for (k = 0; k < 4; ++k) {
        for (i = 0; i < 32 * 32; ++i) px[i] = 0;
        if (k == 0 && !TextOutA(d, 0, 0, "H", 1)) ExitProcess(2);
        if (k == 1 && !TextOutW(d, 0, 0, L"H", 1)) ExitProcess(3);
        if (k == 2 && !DrawTextA(d, "H", 1, &r, DT_SINGLELINE)) ExitProcess(4);
        if (k == 3 && !DrawTextW(d, L"H", 1, &r, DT_SINGLELINE)) ExitProcess(5);
        GdiFlush();
        for (n = i = 0; i < 32 * 32; ++i) n += (px[i] & 0xffffff) != 0;
        if (!n || n == 32 * 32) ExitProcess(6 + k);
    }
    for (i = 0; i < 32 * 32; ++i) px[i] = 0;
    if (!DrawTextW(d, L"Hi", -1, &r, DT_SINGLELINE | DT_CALCRECT) || r.right <= 0 || r.bottom <= 0) ExitProcess(10);
    for (i = 0; i < 32 * 32; ++i) if (px[i]) ExitProcess(11);
    SetTextColor(d, RGB(255, 0, 0));
    if (!TextOutW(d, 4, 4, L"H", 1)) ExitProcess(12);
    GdiFlush();
    for (i = 0; i < 32 * 32; ++i) if (px[i] && ((px[i] & 0xffffff) != 0xff0000 || i % 32 < 4 || i / 32 < 4))
        ExitProcess(13);
    SelectObject(d, old_bitmap);
    DeleteObject(bitmap);
    DeleteDC(d);
    {
        static PAINTSTRUCT ps;
        HWND w = CreateWindowExA(0, "STATIC", "", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 0, 160, 100, NULL, NULL, NULL, NULL);
        InvalidateRect(w, NULL, TRUE);
        d = BeginPaint(w, &ps);
        if (!d || !TextOutW(d, 1, 1, L"Hi", 2) || !DrawTextA(d, "H", 1, &r, DT_SINGLELINE)) ExitProcess(14);
        EndPaint(w, &ps);
        DestroyWindow(w);
    }
    ExitProcess(0);
}
