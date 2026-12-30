#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>

void entry(void)
{
    static IMAGEINFO info;
    int x, y;
    HDC d = GetDC(NULL);
    HBITMAP strip = CreateCompatibleBitmap(d, 48, 16);
    HIMAGELIST list;
    InitCommonControls();
    list = ImageList_Create(16, 16, ILC_COLOR32 | ILC_MASK, 4, 4);
    if (!d || !strip || !list || ImageList_AddMasked(list, strip, 0) != 0 || ImageList_GetImageCount(list) != 3)
        ExitProcess(1);
    if (!ImageList_GetImageInfo(list, 1, &info) || !info.hbmImage || !info.hbmMask ||
        info.rcImage.right - info.rcImage.left != 16 || info.rcImage.bottom - info.rcImage.top != 16) ExitProcess(2);
    if (!ImageList_Remove(list, 0) || ImageList_GetImageCount(list) != 2 || ImageList_Remove(list, 2)) ExitProcess(3);
    if (ImageList_AddMasked(list, strip, 0) != 2 || !ImageList_GetImageInfo(list, 4, &info) ||
        !ImageList_Remove(list, 1) || ImageList_GetImageCount(list) != 4) ExitProcess(4);
    if (!ImageList_SetIconSize(list, 32, 32) || !ImageList_GetIconSize(list, &x, &y) ||
        x != 32 || y != 32 || ImageList_GetImageCount(list) || ImageList_GetImageInfo(list, 0, &info)) ExitProcess(5);
    {
        static BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), 6, -1, 1, 32}};
        DWORD *src, *dst;
        HDC dc = CreateCompatibleDC(d);
        HBITMAP image = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&src, NULL, 0);
        HBITMAP output = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&dst, NULL, 0);
        HGDIOBJ old = SelectObject(dc, output);
        if (!image || !output || !src || !dst || !ImageList_SetIconSize(list, 2, 1)) ExitProcess(6);
        src[2] = 0xff;
        src[3] = 0xff0000;
        dst[0] = dst[1] = 0x333333;
        if (ImageList_AddMasked(list, image, RGB(0, 0, 255)) || !ImageList_Remove(list, 0) ||
            !ImageList_Draw(list, 0, dc, 0, 0, ILD_TRANSPARENT)) ExitProcess(7);
        GdiFlush();
        if ((dst[0] & 0xffffff) != 0x333333 || (dst[1] & 0xffffff) != 0xff0000) ExitProcess(8);
        if (!ImageList_RemoveAll(list) || ImageList_GetImageCount(list)) ExitProcess(9);
        SelectObject(dc, old);
        DeleteObject(image);
        DeleteObject(output);
        DeleteDC(dc);
    }
    ImageList_Destroy(list);
    DeleteObject(strip);
    ReleaseDC(NULL, d);
    ExitProcess(0);
}
