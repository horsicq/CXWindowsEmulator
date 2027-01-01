/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <stdio.h>
int main(void) {
    SetErrorMode(0x8007);
    POINT a = {1, 1}, b = {-30000, 5};
    HMONITOR p = MonitorFromPoint(a, 1);
    DWORD e, s = 9;
    int r;
    printf("%d %d %d %d\n", !!p, p == MonitorFromPoint(b, 1), p == MonitorFromPoint(b, 2) || MonitorFromPoint(b, 2) != 0,
           !!MonitorFromPoint(b, 0));
    printf("%d\n", p == MonitorFromPoint(a, 0));
    printf("extra %lx\n", (long)GetMessageExtraInfo());
    SetLastError(7);
    r = ProcessIdToSessionId(GetCurrentProcessId(), &s);
    e = GetLastError();
    printf("%d %lu %lu\n", r, s > 0, e);
    s = 9;
    SetLastError(7);
    r = ProcessIdToSessionId(0x7ffffff3, &s);
    e = GetLastError();
    printf("%d %lu %lu\n", r, s, e);
    void *o = (void *)5;
    SetLastError(7);
    r = Wow64DisableWow64FsRedirection(&o);
    e = GetLastError();
    printf("redir %d %lu %d\n", r, e, o == (void *)5);
    SetLastError(7);
    r = Wow64RevertWow64FsRedirection(o);
    e = GetLastError();
    printf("revert %d %lu\n", r, e);
    return 0;
}
