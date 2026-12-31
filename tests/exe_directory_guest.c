#define API __declspec(dllimport)
API void __stdcall ExitProcess(unsigned);
API void *__stdcall GetModuleHandleA(const char *);
API void *__stdcall GetProcAddress(void *, const char *);
API int __stdcall SetEnvironmentVariableA(const char *, const char *);
API int __stdcall NeedCurrentDirectoryForExePathA(const char *);
API int __stdcall NeedCurrentDirectoryForExePathW(const unsigned short *);

typedef int (__stdcall *need_a)(const char *);
typedef int (__stdcall *need_w)(const unsigned short *);

static int check(need_a a, need_w w, int bare)
{
    return a("test.exe") == bare && w(L"test.exe") == bare &&
           a("C:test.exe") == bare && w(L"sub/test.exe") == bare &&
           a(".\\test.exe") && w(L"sub\\test.exe");
}

void entry(void)
{
    void *kernel = GetModuleHandleA("kernel32.dll");
    need_a a = (need_a)GetProcAddress(kernel, "NeedCurrentDirectoryForExePathA");
    need_w w = (need_w)GetProcAddress(kernel, "NeedCurrentDirectoryForExePathW");
    static const char *const values[] = {"0", "", "1", 0};
    if (!a || !w) ExitProcess(1);
    for (unsigned i = 0u; i < 5u; ++i) {
        if (i && !SetEnvironmentVariableA("NODEFAULTcurrentDirectoryInExePath", values[i - 1u])) ExitProcess(2);
        int bare = i == 0u || i == 4u;
        if (!check(NeedCurrentDirectoryForExePathA, NeedCurrentDirectoryForExePathW, bare)) ExitProcess(3 + i);
        if (!check(a, w, bare)) ExitProcess(8 + i);
    }
    ExitProcess(0);
}
