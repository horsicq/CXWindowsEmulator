/* SPDX-License-Identifier: MIT */
/* Process attribute lists, and CreateProcess with one. */
#define _WIN32_WINNT 0x0a00
#include <malloc.h>
#include <stdio.h>
#include <windows.h>
int main(int argc, char **argv) {
    if (argc > 1)
        return 6;
    int i;
    SIZE_T n;
    LPPROC_THREAD_ATTRIBUTE_LIST l = calloc(1, 4096);
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD64 m = 0;
    BOOL r;
    HANDLE two[2];
    setvbuf(stdout, 0, _IONBF, 0);
    for (i = 0; i < 5; i++) {
        n = 7;
        SetLastError(77);
        r = InitializeProcThreadAttributeList(0, i, 0, &n);
        printf("size %d: %d %d %lu\n", i, r, (int)n, GetLastError());
    }
    n = 4096;
    SetLastError(77);
    r = InitializeProcThreadAttributeList(l, 2, 0, &n);
    printf("init %d %d %lu\n", r, (int)n, GetLastError());
    n = 4;
    r = InitializeProcThreadAttributeList(l, 2, 0, &n);
    printf("small %d %d %lu\n", r, (int)n, GetLastError());
    n = 4096;
    SetLastError(77);
    r = InitializeProcThreadAttributeList(l, 2, 5, &n);
    printf("flags %d %lu\n", r, GetLastError());
    n = 4096;
    InitializeProcThreadAttributeList(l, 2, 0, &n);
    {
        static const DWORD_PTR a[] = {0x20002, 0x20007, 0x20003, 0x20000, 0x30004, 0x2000b, 0x12345, 0x2000a};
        static const int z[] = {sizeof(HANDLE), 8, 16, sizeof(HANDLE), 2, 4, 8, sizeof(HANDLE)};
        for (i = 0; i < 8; i++) {
            n = 4096;
            InitializeProcThreadAttributeList(l, 2, 0, &n);
            SetLastError(77);
            r = UpdateProcThreadAttribute(l, 0, a[i], &m, z[i], 0, 0);
            printf("upd %x %d %lu", (int)a[i], r, GetLastError());
            SetLastError(77);
            r = UpdateProcThreadAttribute(l, 0, a[i], &m, z[i] + 1, 0, 0);
            printf(" size %d %lu", r, GetLastError());
            SetLastError(77);
            r = UpdateProcThreadAttribute(l, 0, a[i], &m, z[i], 0, 0);
            printf(" again %d %lu\n", r, GetLastError());
        }
    }
    {
        STARTUPINFOEXA s = {0};
        PROCESS_INFORMATION p;
        char c[400];
        DWORD e;
        wsprintfA(c, "\"%s\" child", argv[0]);
        s.StartupInfo.cb = sizeof s;
        n = 4096;
        InitializeProcThreadAttributeList(l, 1, 0, &n);
        SetHandleInformation(h, 1, 1);
        two[0] = h;
        r = UpdateProcThreadAttribute(l, 0, 0x20002, two, sizeof(HANDLE), 0, 0);
        s.lpAttributeList = l;
        r = CreateProcessA(0, c, 0, 0, 1, EXTENDED_STARTUPINFO_PRESENT, 0, 0, &s.StartupInfo, &p);
        printf("create %d %lu\n", r, r ? 0 : GetLastError());
        if (r) {
            WaitForSingleObject(p.hProcess, 9999);
            GetExitCodeProcess(p.hProcess, &e);
            printf("exit %lu\n", e);
        }
        s.lpAttributeList = 0;
        {
            char d[400];
            wsprintfA(d, "\"%s\" child", argv[0]);
            r = CreateProcessA(0, d, 0, 0, 0, EXTENDED_STARTUPINFO_PRESENT, 0, 0, &s.StartupInfo, &p);
            printf("null list %d\n", r);
        }
        {
            char d[400];
            wsprintfA(d, "\"%s\" child", argv[0]);
            s.StartupInfo.cb = sizeof(STARTUPINFOA);
            SetLastError(77);
            r = CreateProcessA(0, d, 0, 0, 0, EXTENDED_STARTUPINFO_PRESENT, 0, 0, &s.StartupInfo, &p);
            printf("small cb %d %lu\n", r, r ? 0 : GetLastError());
        }
    }
    DeleteProcThreadAttributeList(l);
    return 0;
}
