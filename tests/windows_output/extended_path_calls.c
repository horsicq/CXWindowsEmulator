/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <stdio.h>
static WCHAR cur[300], p[400];
static const WCHAR *mk(const WCHAR *pre, const WCHAR *s) {
    wcscpy(p, pre);
    wcscat(p, cur);
    wcscat(p, s);
    return p;
}
#define T(n, x)                                                                                                                  \
    do {                                                                                                                         \
        SetLastError(0);                                                                                                         \
        int r = (int)(x);                                                                                                        \
        DWORD e = GetLastError();                                                                                                \
        printf("%s %d %lu\n", n, r, r ? 0 : e);                                                                                  \
    } while (0)
int main(void) {
    SetErrorMode(0x8007);
    setvbuf(stdout, 0, _IONBF, 0);
    GetCurrentDirectoryW(300, cur);
    size_t n = wcslen(cur);
    if (cur[n - 1] == '\\')
        cur[n - 1] = 0;
    WCHAR d[500];
    const WCHAR *X = L"\\\\?\\";
    T("mkdir", CreateDirectoryW(mk(X, L"\\xpd"), 0));
    T("mkdir again", CreateDirectoryW(mk(X, L"\\xpd"), 0));
    T("mkdir missing", CreateDirectoryW(mk(X, L"\\xpq\\a"), 0));
    T("attr", GetFileAttributesW(mk(X, L"\\xpd")) & 0x10);
    T("plain attr", GetFileAttributesW(mk(L"", L"\\xpd")) & 0x10);
    T("dots", CreateDirectoryW(mk(X, L"\\xpd\\..\\xpz"), 0));
    HANDLE h = CreateFileW(mk(X, L"\\xpd\\f.txt"), 0xC0000000, 0, 0, 2, 0, 0);
    DWORD w;
    T("create", h != INVALID_HANDLE_VALUE);
    T("write", WriteFile(h, "abc", 3, &w, 0));
    CloseHandle(h);
    WIN32_FIND_DATAW f;
    h = FindFirstFileW(mk(X, L"\\xpd\\*"), &f);
    T("find", h != INVALID_HANDLE_VALUE);
    int c = 0;
    if (h != INVALID_HANDLE_VALUE) {
        do {
            c++;
            if (f.cFileName[0] != '.')
                printf("  %ls\n", f.cFileName);
        } while (FindNextFileW(h, &f));
        FindClose(h);
    }
    printf("  %d\n", c);
    T("full", GetFullPathNameW(mk(X, L"\\xpd\\f.txt"), 500, d, 0) > 0);
    printf("  %d %d\n", wcscmp(d, p), !wcsncmp(d, X, 4));
    T("full dots", GetFullPathNameW(mk(X, L"\\xpd\\..\\b\\."), 500, d, 0) > 0);
    printf("  %ls\n", d + 4 + wcslen(cur));
    WCHAR q[400];
    wcscpy(q, mk(X, L"\\xpd\\g.txt"));
    T("move", MoveFileExW(mk(X, L"\\xpd\\f.txt"), q, 3));
    T("copy", CopyFileW(q, mk(X, L"\\xpd\\h.txt"), 0));
    T("setattr", SetFileAttributesW(q, 1));
    T("setattr", SetFileAttributesW(q, 0x80));
    T("del", DeleteFileW(q));
    T("del again", DeleteFileW(q));
    T("del", DeleteFileW(mk(X, L"\\xpd\\h.txt")));
    T("free", GetDiskFreeSpaceExW(mk(X, L"\\"), 0, 0, 0));
    T("rmdir", RemoveDirectoryW(mk(X, L"\\xpd")));
    RemoveDirectoryW(mk(L"", L"\\xps"));
    RemoveDirectoryW(mk(L"", L"\\xpz"));
    WCHAR rt[20] = L"\\\\?\\C:\\";
    rt[4] = cur[0];
    T("root", GetFileAttributesW(rt) & 0x10);
    T("type", GetDriveTypeW(rt));
    WCHAR v[300];
    T("attr slash", GetFileAttributesW(mk(X, L"/xpd")) != -1);
    T("attr dots", GetFileAttributesW(mk(X, L"\\..\\xpw")) != -1);
    T("find slash", FindFirstFileW(mk(X, L"/*"), &f) != INVALID_HANDLE_VALUE);
    T("del slash", DeleteFileW(mk(X, L"/nofile")));
    T("open slash", CreateFileW(mk(X, L"/a"), 0x80000000, 0, 0, 3, 0, 0) != INVALID_HANDLE_VALUE);
    T("unknown", GetFileAttributesW(L"\\\\?\\Q:\\x") != -1);
    return 0;
}
