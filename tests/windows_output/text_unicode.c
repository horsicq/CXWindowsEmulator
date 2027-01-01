/* IsTextUnicode, the last error from an NTSTATUS, _wgetenv */
#pragma comment(lib, "advapi32.lib")
#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef BOOLEAN (NTAPI *F)(const void *, ULONG, INT *);
int main(void)
{
    F f = (F)GetProcAddress(GetModuleHandleA("ntdll.dll"), "RtlIsTextUnicode");
    static const struct { const char *t; ULONG n; } s[] = {{"one\r\n", 5}, {"one two three\r\n", 15}, {"o\0n\0e\0", 6}, {"\xff\xfeo\0", 4}, {"", 0}, {"a", 1}, {"\xef\xbb\xbfx", 4}, {"\xfe\xff\0a", 4}};
    int i, r, flags[] = {-1, 1, 2, 8, 0xffff};
    setvbuf(stdout, NULL, _IONBF, 0);
    for (i = 0; i < 8; ++i) for (r = 0; r < 6; ++r) { INT v = r < 5 ? flags[r] : 0; BOOLEAN b = f(s[i].t, s[i].n, r < 5 ? &v : NULL); BOOL a; INT w = r < 5 ? flags[r] : 0; a = IsTextUnicode(s[i].t, s[i].n, r < 5 ? &w : NULL);
        printf("%d %d: %d %x | %d %x\n", i, r, b, v, a, w); }
    { typedef DWORD (NTAPI *S)(LONG); S q = (S)GetProcAddress(GetModuleHandleA("ntdll.dll"), "RtlSetLastWin32ErrorAndNtStatusFromNtStatus"); if (q) { q((LONG)0xc0000022); printf("status %lu\n", GetLastError()); } else puts("no export"); }
    _wputenv(L"CMTEST=value1"); printf("%ls %d\n", _wgetenv(L"CMTEST"), _wgetenv(L"CM_NONE") == NULL);
    return 0;
}
