/* Compile without a Windows SDK so both guest widths use the exact CRT imports. */
#define API __declspec(dllimport)
API void __stdcall ExitProcess(unsigned);
API void *__stdcall LoadLibraryA(const char *);
API void *__stdcall GetProcAddress(void *, const char *);
API int _time32(int *);
API long long _time64(long long *);

typedef int (__cdecl *clock32)(int *);

static int check_clock(clock32 read_time)
{
    struct {
        unsigned before;
        int value;
        unsigned after;
    } dest = {0x12345678, 0, 0x90abcdef};
    long long first, last;
    long long start = _time64(&first);
    int now = read_time(&dest.value);
    int next = read_time(0);
    long long end = _time64(&last);

    if (dest.before != 0x12345678 || dest.after != 0x90abcdef) return 1;
    if (first != start || last != end || now != dest.value) return 2;
    if (start > 0x7fffffffLL) return now != -1 || next != -1;
    if (start < 0 || end < start || now < start || next < now || next > end) return 3;
    return 0;
}

void entry(void)
{
    int status = check_clock(_time32);
    if (status) ExitProcess(status);

    /* A direct contract import must not be needed to populate the host DLL. */
    void *host = LoadLibraryA("ucrtbase.dll");
    clock32 resolved = (clock32)GetProcAddress(host, "_time32");
    if (!host || !resolved) ExitProcess(4);
    for (unsigned i = 0; i < 16; ++i) {
        if (check_clock(resolved)) ExitProcess(5);
    }
    ExitProcess(0);
}
