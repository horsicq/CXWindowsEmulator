#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static void paint(HWND window, int x, int y)
{
    static const struct {
        BITMAPINFOHEADER header;
        RGBQUAD colors[2];
    } image = {
        { .biSize = sizeof(BITMAPINFOHEADER), .biWidth = 1, .biHeight = 1, .biPlanes = 1, .biBitCount = 8, .biClrUsed = 2 },
        { {0, 0, 0, 0}, {255, 255, 255, 0} }
    };
    static const unsigned char pixels[4] = {1};
    HDC dc = GetDC(window);
    if (!dc || StretchDIBits(dc, x, y, 16, 16, 0, 0, 1, 1, pixels,
                             (const BITMAPINFO *)&image, DIB_RGB_COLORS, SRCCOPY) != 1) ExitProcess(10);
    ReleaseDC(window, dc);
}

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_MOUSEMOVE:
        return 0;
    case WM_LBUTTONDOWN:
        if ((WORD)lparam == 24 && (WORD)(lparam >> 16) == 29 && (wparam & MK_LBUTTON))
            paint(window, 24, 29);
        else
            ExitProcess(11);
        return 0;
    case WM_LBUTTONUP:
        if (wparam & MK_LBUTTON) ExitProcess(12);
        return 0;
    case WM_KEYDOWN:
        if (wparam == 'Q') paint(window, 40, 50);
        return 0;
    case WM_KEYUP:
        if (wparam == 'Q') paint(window, 72, 50);
        return 0;
    case WM_CHAR:
        if (wparam == 'q') ExitProcess(0);
        return 0;
    default:
        return DefWindowProcA(window, message, wparam, lparam);
    }
}

void entry(void)
{
    static WNDCLASSA window_class;
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = GetModuleHandleA(NULL);
    window_class.lpszClassName = "CXDisplayTest";
    if (!RegisterClassA(&window_class)) ExitProcess(13);
    HWND window = CreateWindowExA(0, window_class.lpszClassName, "CX guest display test", WS_POPUP | WS_VISIBLE,
                                  0, 0, 128, 96, NULL, NULL, window_class.hInstance, NULL);
    if (!window) ExitProcess(14);
    paint(window, 0, 0);
    MSG message;
    while (GetMessageA(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    ExitProcess(15);
}
