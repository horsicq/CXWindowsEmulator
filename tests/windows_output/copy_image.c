/* SPDX-License-Identifier: MIT */
/* CopyImage: depth, size and ownership of the copies. */
#include <windows.h>
#include <stdio.h>

static void show(const char *name, HANDLE handle, HANDLE from)
{
    const DWORD error = GetLastError();
    BITMAP b = {0};
    const int known = handle && GetObjectA(handle, sizeof(b), &b);
    printf("%s %d same %d error %lu: %ldx%ld row %ld depth %d bits %d\n", name, handle != NULL, handle && handle == from, error,
           b.bmWidth, b.bmHeight, b.bmWidthBytes, b.bmBitsPixel, b.bmBits != NULL);
    if (!known) return;
    HDC dc = CreateCompatibleDC(NULL);
    HGDIOBJ old = SelectObject(dc, handle);
    for (int y = 0; y < b.bmHeight; ++y) {
        for (int x = 0; x < b.bmWidth; ++x) printf("%06lx ", GetPixel(dc, x, y));
        puts("");
    }
    SelectObject(dc, old);
    DeleteDC(dc);
}

static void copy(const char *name, HANDLE image, UINT type, int width, int height, UINT flags)
{
    SetLastError(77);
    show(name, CopyImage(image, type, width, height, flags), image);
}

int main(void)
{
    static const UINT flags[] = {0, LR_COPYRETURNORG, LR_CREATEDIBSECTION, LR_CREATEDIBSECTION | LR_COPYRETURNORG, LR_COPYFROMRESOURCE};
    static const BYTE pattern[] = {0xaa, 0, 0x55, 0};
    BITMAPINFO info = {{sizeof(BITMAPINFOHEADER), 4, 2, 1, 24}};
    BYTE *bits;
    HBITMAP color = CreateDIBSection(NULL, &info, DIB_RGB_COLORS, (void **)&bits, NULL, 0);
    HBITMAP mono = CreateBitmap(8, 2, 1, 1, pattern);
    for (int i = 0; i < 24; ++i) bits[i] = (BYTE)(i * 9);
    copy("null", NULL, IMAGE_BITMAP, 0, 0, 0);
    copy("bad", (HANDLE)(ULONG_PTR)0x1234, IMAGE_BITMAP, 0, 0, 0);
    copy("null icon", NULL, IMAGE_ICON, 0, 0, 0);
    copy("bad type", color, 9, 0, 0, 0);
    for (int i = 0; i < 5; ++i) {
        printf("flags %x\n", flags[i]);
        copy("color", color, IMAGE_BITMAP, 0, 0, flags[i]);
        copy("mono", mono, IMAGE_BITMAP, 0, 0, flags[i]);
    }
    copy("larger", color, IMAGE_BITMAP, 8, 4, 0);
    copy("wider", color, IMAGE_BITMAP, 8, 0, 0);
    copy("smaller", color, IMAGE_BITMAP, 2, 1, LR_CREATEDIBSECTION);
    copy("delete", color, IMAGE_BITMAP, 0, 0, LR_COPYDELETEORG);
    printf("original type %lu\n", GetObjectType(color));
    HANDLE icon = LoadIconA(NULL, IDI_APPLICATION), cursor = LoadCursorA(NULL, IDC_ARROW);
    HANDLE icon_copy = CopyImage(icon, IMAGE_ICON, 0, 0, 0), cursor_copy = CopyImage(cursor, IMAGE_CURSOR, 0, 0, 0);
    printf("icon %d %d destroy %d\n", icon_copy != NULL, icon_copy == icon, DestroyIcon((HICON)icon_copy));
    printf("cursor %d %d\n", cursor_copy != NULL, cursor_copy == cursor);
    return 0;
}
