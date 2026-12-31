#define API __declspec(dllimport)
typedef unsigned short WCHAR;
API void __stdcall ExitProcess(unsigned);
API unsigned __stdcall GetLastError(void);
API void __stdcall SetLastError(unsigned);
API int __stdcall SetConsoleCP(unsigned);
API unsigned __stdcall GetConsoleInputExeNameA(unsigned, char *);
API unsigned __stdcall GetConsoleInputExeNameW(unsigned, WCHAR *);
API int __stdcall SetConsoleInputExeNameA(const char *);
API int __stdcall SetConsoleInputExeNameW(const WCHAR *);
API void *__stdcall GetModuleHandleA(const char *);
API void *__stdcall GetProcAddress(void *, const char *);

static int equal(const char *a, const char *b)
{
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

static int check(void)
{
    char text[257];
    WCHAR wide[257];
    enum { invalid_parameter = 87, buffer_overflow = 111 };
    if (GetConsoleInputExeNameA(sizeof(text), text) != 1 || !equal(text, "guest.exe")) return 1;

    /* Exercise the one- and two-argument stdcall exports repeatedly on i686. */
    for (unsigned i = 0; i < 16; ++i) {
        if (!SetConsoleInputExeNameW(L"sample.exe")) return 2;
        text[11] = '!';
        if (GetConsoleInputExeNameA(11, text) != 1 || !equal(text, "sample.exe") || text[11] != '!') return 3;
    }
    /* The A functions use the system ANSI page even with UTF-8 console input. */
    if (!SetConsoleCP(65001) || !SetConsoleInputExeNameA("A\x80")) return 4;
    wide[3] = '!';
    if (GetConsoleInputExeNameW(3, wide) != 1 || wide[0] != 'A' || wide[1] != 0x20ac || wide[2] || wide[3] != '!') return 5;
    if (!SetConsoleInputExeNameW(L"\u4e2d\u00e9")) return 6;
    if (GetConsoleInputExeNameA(3, text) != 1 || !equal(text, "?\xe9")) return 7;
    if (GetConsoleInputExeNameW(3, wide) != 1 || wide[0] != 0x4e2d || wide[1] != 0xe9 || wide[2]) return 8;

    /* The size includes the terminator. A short buffer must not overrun its bounds. */
    SetLastError(0);
    if (GetConsoleInputExeNameA(0, 0) != 2 || GetLastError() != buffer_overflow) return 9;
    SetLastError(0);
    if (GetConsoleInputExeNameW(0, 0) != 3 || GetLastError() != buffer_overflow) return 10;
    text[0] = text[1] = text[2] = '!';
    SetLastError(0);
    if (GetConsoleInputExeNameA(2, text) != 2 || GetLastError() != buffer_overflow || text[0] != '?' || text[1] || text[2] != '!') return 11;
    wide[0] = wide[2] = '!';
    SetLastError(0);
    if (GetConsoleInputExeNameW(2, wide) != 3 || GetLastError() != buffer_overflow || wide[0] != '!' || wide[2] != '!') return 12;

    if (SetConsoleInputExeNameA(0) || GetLastError() != invalid_parameter) return 13;
    if (SetConsoleInputExeNameW(L"") || GetLastError() != invalid_parameter) return 14;
    for (unsigned i = 0; i < 256; ++i) {
        wide[i] = 0x20ac;
        text[i] = 'x';
    }
    wide[256] = 0;
    text[256] = 0;
    if (SetConsoleInputExeNameW(wide) || GetLastError() != invalid_parameter) return 15;
    if (SetConsoleInputExeNameA(text) || GetLastError() != invalid_parameter) return 16;
    if (GetConsoleInputExeNameA(3, text) != 1 || !equal(text, "?\xe9")) return 17;
    wide[255] = 0;
    if (!SetConsoleInputExeNameW(wide)) return 18;
    text[256] = '!';
    if (GetConsoleInputExeNameA(256, text) != 1 || (unsigned char)text[254] != 0x80 || text[255] || text[256] != '!') return 19;
    void *kernel = GetModuleHandleA("kernel32.dll");
    if (!kernel || !GetProcAddress(kernel, "SetConsoleInputExeNameW") || !GetProcAddress(kernel, "GetConsoleInputExeNameA")) return 20;
    return 0;
}

void entry(void)
{
    ExitProcess(check());
}
