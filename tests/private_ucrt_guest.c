#define API __declspec(dllimport)
API void __stdcall ExitProcess(unsigned);
API __INTPTR_TYPE__ __stdcall GetStdHandle(unsigned);
API void *__stdcall GetModuleHandleA(const char *);
API void *__stdcall GetProcAddress(void *, const char *);

int _fltused = 0;
API double _o_fabs(double);
API void _set_app_type(int);
API void _o__set_app_type(int);
API void *malloc(__SIZE_TYPE__);
API void *_o_malloc(__SIZE_TYPE__);
API void free(void *);
API void _o_free(void *);
API __INTPTR_TYPE__ _get_osfhandle(int);
API __INTPTR_TYPE__ _o__get_osfhandle(int);
API int _set_fmode(int);
API int _o__set_fmode(int);
API int _get_fmode(int *);
API int _o__get_fmode(int *);

static int check(void)
{
    _set_app_type(1);
    _o__set_app_type(1);

    /* Each spelling must be able to free the other one's allocation. */
    volatile unsigned char *p = _o_malloc(17);
    volatile unsigned char *q = malloc(17);
    if (!p || !q || p == q) return 11;
    p[16] = 77;
    q[16] = 98;
    if (p[16] != 77 || q[16] != 98) return 12;
    free((void *)p);
    _o_free((void *)q);

    __INTPTR_TYPE__ out = GetStdHandle((unsigned)-11);
    if (!out || out == -1 || _get_osfhandle(1) != out || _o__get_osfhandle(1) != out) return 13;

    /* The previously supported fmode aliases share state with the stdio imports. */
    enum { text = 0x4000, binary = 0x8000 };
    int mode = 0;
    if (_set_fmode(binary) || _o__get_fmode(&mode) || mode != binary) return 14;
    if (_o__set_fmode(text) || _get_fmode(&mode) || mode != text) return 15;

    void *crt = GetModuleHandleA("api-ms-win-crt-private-l1-1-0.dll");
    void *heap = GetModuleHandleA("api-ms-win-crt-heap-l1-1-0.dll");
    if (!crt || !heap || crt == heap) return 16;
    if (GetProcAddress(crt, "_o_malloc") != (void *)_o_malloc ||
        GetProcAddress(heap, "malloc") != (void *)malloc) return 17;
    if (GetProcAddress(heap, "_o_malloc") || GetProcAddress(crt, "_o_Malloc") ||
        GetProcAddress(crt, "_o__o_malloc") || GetProcAddress(crt, "_o_GetStdHandle") ||
        GetProcAddress(crt, "_o_strlen")) return 18;
    /* The isolated math exports have their own per-architecture availability. */
    volatile double negative = -17.5;
    if (_o_fabs(negative) != 17.5) return 19;
    return 0;
}

void entry(void)
{
    ExitProcess(check());
}
