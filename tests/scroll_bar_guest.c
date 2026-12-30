#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    static SCROLLINFO s = {sizeof(SCROLLINFO), SIF_ALL, 0, 99, 10, 7};
    static SCROLLINFO r = {sizeof(SCROLLINFO), SIF_ALL};
    HWND w = CreateWindowExA(0, "STATIC", "", WS_OVERLAPPEDWINDOW, 0, 0, 300, 200, NULL, NULL, NULL, NULL);
    int low, high;
    if (!w || SetScrollInfo(w, SB_VERT, &s, FALSE) != 7 || GetScrollPos(w, SB_VERT) != 7) ExitProcess(1);
    if (SetScrollPos(w, SB_VERT, 20, FALSE) != 7 || !GetScrollInfo(w, SB_VERT, &r) ||
        r.nMax != 99 || r.nMin || r.nPage != 10 || r.nPos != 20 || r.nTrackPos != 20) ExitProcess(2);
    if (SetScrollPos(w, SB_VERT, 1000, TRUE) != 20 || GetScrollPos(w, SB_VERT) != 90) ExitProcess(3);
    if (!SetScrollRange(w, SB_HORZ, -50, 50, TRUE) || !GetScrollRange(w, SB_HORZ, &low, &high) || low != -50 || high != 50)
        ExitProcess(4);
    SetScrollPos(w, SB_HORZ, -80, FALSE);
    if (GetScrollPos(w, SB_HORZ) != -50 || GetScrollPos(w, SB_VERT) != 90) ExitProcess(5);
    s.fMask = SIF_PAGE;
    s.nPage = 300;
    if (SetScrollInfo(w, SB_VERT, &s, FALSE) || !GetScrollInfo(w, SB_VERT, &r) || r.nPage != 100 || r.nPos) ExitProcess(6);
    DestroyWindow(w);
    ExitProcess(0);
}
