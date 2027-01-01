/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <stdio.h>
#define T(e) (SetLastError(77), r = GetObjectType((HGDIOBJ)(e)), printf("%s: %lu %lu\n", #e, r, r ? 0 : GetLastError()))
int main(void) {
    DWORD r;
    HDC m = CreateCompatibleDC(0), s = GetDC(0);
    LOGPALETTE p = {0x300, 1};
    SetErrorMode(0x8007);
    T(CreatePen(0, 1, 0));
    T(CreateSolidBrush(3));
    T(m);
    T(s);
    T(CreatePalette(&p));
    T(GetStockObject(SYSTEM_FONT));
    T(CreateCompatibleBitmap(s, 3, 3));
    T(CreateRectRgn(0, 0, 2, 2));
    T(GetStockObject(NULL_BRUSH));
    T(GetStockObject(BLACK_PEN));
    T(0);
    T(0x1234);
    return 0;
}
