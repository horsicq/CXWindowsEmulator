/* SPDX-License-Identifier: MIT */
/* DOS paths as native ones, and the ntdll calls that take them. */
#include <stdio.h>
#include <string.h>
#include <windows.h>
typedef struct {
    USHORT l, m;
    PWSTR b;
} US;
typedef struct {
    US r;
    HANDLE d;
    PVOID c;
} REL;
typedef struct {
    ULONG n;
    HANDLE r;
    US *o;
    ULONG a;
    PVOID s, q;
} OA;
typedef struct {
    PVOID s;
    ULONG_PTR i;
} IO;
#define F(t, n) t n = (t)GetProcAddress(GetModuleHandleA("ntdll.dll"), #n)
typedef BOOLEAN(NTAPI *D)(PCWSTR, US *, PWSTR *, REL *);
typedef LONG(NTAPI *S)(PCWSTR, US *, PWSTR *, REL *);
typedef void(NTAPI *V)(void *);
typedef BOOLEAN(NTAPI *C)(US *, PCSTR);
typedef ULONG(NTAPI *E)(LONG);
typedef LONG(NTAPI *O)(HANDLE *, ACCESS_MASK, OA *, IO *, ULONG, ULONG);
typedef LONG(NTAPI *I)(HANDLE, IO *, void *, ULONG, int);
typedef LONG(NTAPI *Cl)(HANDLE);
typedef CCHAR(NTAPI *B)(ULONGLONG);
static WCHAR cur[300];
static void P(const char *t, US *u) {
    int i, n = (int)wcslen(cur);
    printf("%s %d ", t, u->m - u->l);
    for (i = 0; i < u->l / 2; i++) {
        if (i == 4 && !_wcsnicmp(u->b + 4, cur, n) && (!wcsncmp(u->b + 5 + n, L"a.txt", 5) || !wcsncmp(u->b + 5 + n, L"sub", 3))) {
            printf("<cur>");
            i += n - 1;
            continue;
        }
        printf("%c", u->b[i]);
    }
    puts(u->b && !u->b[u->l / 2] ? " z" : " -");
}
int main(void) {
    F(D, RtlDosPathNameToNtPathName_U);
    F(S, RtlDosPathNameToRelativeNtPathName_U_WithStatus);
    F(V, RtlReleaseRelativeName);
    F(V, RtlFreeUnicodeString);
    F(C, RtlCreateUnicodeStringFromAsciiz);
    F(E, RtlNtStatusToDosError);
    F(O, NtOpenFile);
    F(I, NtSetInformationFile);
    F(I, NtQueryVolumeInformationFile);
    F(Cl, NtClose);
    F(B, RtlFindLeastSignificantBit);
    static const WCHAR *n[] = {L"a.txt",         L"C:\\x\\y.txt", L"C:\\x\\..\\z\\",    L"sub\\b.txt", L"\\\\srv\\shr\\f", L"",
                               L"C:\\dir\\.\\q", L"NUL",          L"\\\\?\\C:\\a\\.\\b"};
    int i;
    US u;
    PWSTR p;
    REL r;
    HANDLE h;
    IO io;
    OA oa;
    LONG s;
    setvbuf(stdout, 0, _IONBF, 0);
    GetCurrentDirectoryW(300, cur);
    if (cur[wcslen(cur) - 1] == L'\\')
        cur[wcslen(cur) - 1] = 0;
    for (i = 0; i < 9; i++) {
        memset(&u, 0, sizeof u);
        p = (PWSTR)1;
        printf("dos %d ", RtlDosPathNameToNtPathName_U(n[i], &u, &p, 0));
        if (u.b) {
            printf("part %S ", p ? p : L"(none)");
            P("", &u);
            RtlFreeUnicodeString(&u);
            printf("freed %d %d %d\n", u.l, u.m, !!u.b);
        } else
            puts("-");
    }
    for (i = 0; i < 9; i++) {
        memset(&u, 0, sizeof u);
        memset(&r, 1, sizeof r);
        p = 0;
        printf("rel %lx ", s = RtlDosPathNameToRelativeNtPathName_U_WithStatus(n[i], &u, &p, &r));
        if (s >= 0) {
            P("", &u);
            if (i == 1)
                printf("relative %d %d\n", r.r.l, !!r.d);
            RtlReleaseRelativeName(&r);
            RtlFreeUnicodeString(&u);
        } else
            puts("");
    }
    printf("asciiz %d ", RtlCreateUnicodeStringFromAsciiz(&u, "hello"));
    P("", &u);
    RtlFreeUnicodeString(&u);
    printf("bits %d %d %d %d\n", RtlFindLeastSignificantBit(0), RtlFindLeastSignificantBit(1), RtlFindLeastSignificantBit(0x100000000ull),
           RtlFindLeastSignificantBit(24));
    h = CreateFileA("nt.tmp", GENERIC_WRITE, 7, 0, CREATE_ALWAYS, 0, 0);
    CloseHandle(h);
    RtlDosPathNameToNtPathName_U(L"nt.tmp", &u, 0, 0);
    memset(&oa, 0, sizeof oa);
    oa.n = sizeof oa;
    oa.o = &u;
    oa.a = 0x40;
    s = NtOpenFile(&h, DELETE | SYNCHRONIZE, &oa, &io, 7, 0x20 | 0x40);
    printf("open %lx\n", s);
    {
        ULONG v[2] = {9, 9};
        s = NtQueryVolumeInformationFile(h, &io, v, 8, 4);
        printf("vol %lx type %lu\n", s, v[0]);
        s = NtQueryVolumeInformationFile(h, &io, v, 4, 4);
        printf("short %lx\n", s);
    }
    {
        BYTE d = 1;
        s = NtSetInformationFile(h, &io, &d, 1, 13);
        printf("disp %lx\n", s);
    }
    NtClose(h);
    printf("gone %d\n", GetFileAttributesA("nt.tmp") == -1);
    s = NtOpenFile(&h, DELETE | SYNCHRONIZE, &oa, &io, 7, 0x20 | 0x40);
    printf("open %lx dos %lu\n", s, RtlNtStatusToDosError(s));
    {
        BYTE d = 1;
        s = NtSetInformationFile((HANDLE)0x7770, &io, &d, 1, 13);
        printf("bad %lx\n", s);
    }
    {
        int ro;
        for (ro = 0; ro < 4; ro++) {
            h = CreateFileA("nt.tmp", GENERIC_WRITE, 7, 0, CREATE_ALWAYS, ro == 1 ? FILE_ATTRIBUTE_READONLY : 0, 0);
            CloseHandle(h);
            s = NtOpenFile(&h, ro == 2 ? GENERIC_READ | SYNCHRONIZE : DELETE | SYNCHRONIZE, &oa, &io, 7, 0x1020 | (ro == 3 ? 0 : 0x40));
            printf("doc %d %lx ", ro, s);
            if (s >= 0)
                NtClose(h);
            printf("left %d\n", GetFileAttributesA("nt.tmp") != -1);
            SetFileAttributesA("nt.tmp", 128);
            DeleteFileA("nt.tmp");
        }
        CreateDirectoryA("nt.dir", 0);
        RtlDosPathNameToNtPathName_U(L"nt.dir", &u, 0, 0);
        s = NtOpenFile(&h, DELETE | SYNCHRONIZE, &oa, &io, 7, 0x1021);
        printf("dir %lx ", s);
        if (s >= 0)
            NtClose(h);
        printf("left %d\n", GetFileAttributesA("nt.dir") != -1);
        RemoveDirectoryA("nt.dir");
    }
    {
        ULONG v[2];
        HANDLE k = CreateFileA("NUL", GENERIC_WRITE, 3, 0, 3, 0, 0), a, b;
        NtQueryVolumeInformationFile(k, &io, v, 8, 4);
        printf("nul %lx ", v[0]);
        CreatePipe(&a, &b, 0, 0);
        NtQueryVolumeInformationFile(a, &io, v, 8, 4);
        printf("pipe %lx\n", v[0]);
    }
    {
        static const ULONG c[] = {0, 0xc0000022, 0xc0000034, 0x80000006, 0xc0000999, 0xc000007c};
        for (i = 0; i < 6; i++)
            printf("%lx=%lu ", c[i], RtlNtStatusToDosError(c[i]));
        puts("");
    }
    return 0;
}
