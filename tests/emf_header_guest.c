#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    static ENHMETAHEADER h;
    static BYTE records[512];
    static RECT frame = {0, 0, 250, 300};
    HDC d = CreateEnhMetaFileA(NULL, NULL, NULL, NULL);
    HENHMETAFILE e;
    if (!d) ExitProcess(1);
    if (!MoveToEx(d, 0, 0, NULL) || !LineTo(d, 9, 9)) ExitProcess(2);
    e = CloseEnhMetaFile(d);
    if (!e || !GetEnhMetaFileHeader(e, sizeof(h), &h)) ExitProcess(3);
    if (h.iType != EMR_HEADER || h.dSignature != ENHMETA_SIGNATURE || h.nRecords < 4 ||
        h.nBytes < h.nSize + 52 || h.rclBounds.right < 8 || h.rclBounds.bottom < 8) ExitProcess(4);
    if (GetEnhMetaFileBits(e, 0, NULL) != h.nBytes || GetEnhMetaFileBits(e, sizeof(records), records) != h.nBytes ||
        ((const EMR *)(records + h.nBytes - 20))->iType != EMR_EOF) ExitProcess(5);
    if (!DeleteEnhMetaFile(e)) ExitProcess(6);
    d = CreateEnhMetaFileW(NULL, NULL, &frame, L"guest\0drawing\0");
    if (!d || !(e = CloseEnhMetaFile(d)) || !GetEnhMetaFileHeader(e, sizeof(h), &h) ||
        h.rclFrame.bottom != 300 || h.rclFrame.right != 250 || !h.nDescription) ExitProcess(7);
    DeleteEnhMetaFile(e);
    {
        static char tmp[MAX_PATH], file[MAX_PATH];
        int i;
        HANDLE input;
        DWORD bytes;
        if (!GetTempPathA(MAX_PATH, tmp) || !GetTempFileNameA(tmp, "emf", 0, file)) ExitProcess(8);
        d = CreateEnhMetaFileA(NULL, file, NULL, NULL);
        if (!d) ExitProcess(9);
        for (i = 0; i < 80; ++i) if (!Rectangle(d, i, 0, i + 8, 8)) ExitProcess(10);
        if (!(e = CloseEnhMetaFile(d)) || !GetEnhMetaFileHeader(e, sizeof(h), &h) || h.nRecords < 82) ExitProcess(11);
        input = CreateFileA(file, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
        if (input == INVALID_HANDLE_VALUE || GetFileSize(input, NULL) != h.nBytes ||
            !ReadFile(input, records, 44, &bytes, NULL) || bytes != 44 ||
            ((ENHMETAHEADER *)records)->dSignature != ENHMETA_SIGNATURE) ExitProcess(12);
        CloseHandle(input);
        DeleteEnhMetaFile(e);
        DeleteFileA(file);
    }
    ExitProcess(0);
}
