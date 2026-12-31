#define API __declspec(dllimport)
API void __stdcall ExitProcess(unsigned);
API void *__stdcall GetProcessHeap(void);
API void *__stdcall GetModuleHandleA(const char *);
API void *__stdcall GetProcAddress(void *, const char *);
API int __stdcall HeapSetInformation(void *, unsigned, void *, __SIZE_TYPE__);
API int __stdcall HeapValidate(void *, unsigned, void *);
API void *__stdcall HeapAlloc(void *, unsigned, __SIZE_TYPE__);
API int __stdcall HeapFree(void *, unsigned, void *);
API unsigned __stdcall GetLastError(void);
API const char *__stdcall GetCommandLineA(void);

typedef int (__stdcall *set_info)(void *, unsigned, void *, __SIZE_TYPE__);

static unsigned check(void)
{
    void *heap = GetProcessHeap();
    void *kernel = GetModuleHandleA("kernel32.dll");
    set_info set = (set_info)GetProcAddress(kernel, "HeapSetInformation");
    if (!heap || !kernel || !set || !HeapValidate(heap, 0, 0)) return 1;
    const char *start = GetCommandLineA(), *args = start;
    while (*args) ++args;
    int terminate = args > start && args[-1] == '!';
    if (terminate) {
        /* Exercise only xxemul's own synthetic descriptor, never a native
           heap. A failed validation without the policy must be recoverable. */
        volatile unsigned *meta = (volatile unsigned *)((char *)heap + 0x100);
        if (meta[0] != 0x58485031u || meta[1] != 1u) return 2;
        meta[1] = 0;
        if (HeapValidate(heap, 0, 0)) return 3;
        meta[1] = 1;
        if (!HeapValidate(heap, 0, 0)) return 4;
    }
    for (unsigned i = 0; i < 10; ++i) {
        if (!HeapSetInformation(0, 1, 0, 0) || !set(heap, 1, 0, 0)) return 5;
    }
    if (set(heap, 100, 0, 0) || GetLastError() != 50) return 6;
    if (HeapValidate(0, 0, 0) || GetLastError() != 6) return 7;
    void *p = HeapAlloc(heap, 0, 24);
    if (!p || !HeapValidate(heap, 0, p) || !HeapFree(heap, 0, p) || !HeapValidate(heap, 0, 0)) return 8;
    if (terminate) {
        volatile unsigned *meta = (volatile unsigned *)((char *)heap + 0x100);
        meta[1] = 0;
        HeapValidate(heap, 0, 0);
        return 9;
    }
    return 0;
}

void entry(void)
{
    ExitProcess(check());
}
