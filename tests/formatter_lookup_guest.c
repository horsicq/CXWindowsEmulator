#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>

typedef FILE *(__cdecl *stream_fn)(unsigned);
typedef int (__cdecl *format_fn)(unsigned __int64, FILE *, const char *, _locale_t, va_list);

static int print_value(format_fn format, FILE *stream, const char *pattern, ...)
{
    va_list args;
    va_start(args, pattern);
    int result = format(0, stream, pattern, NULL, args);
    va_end(args);
    return result;
}

int main(void)
{
    const char *modules[] = {"ucrtbased.dll", "ucrtbase.dll"};
    int direct = print_value(__stdio_common_vfprintf, stdout, "[%d]", 42);
    if (direct != 4) return 1;
    for (unsigned i = 0; i < 2; ++i) {
        HMODULE crt = LoadLibraryA(modules[i]);
        if (!crt) return 2;
        stream_fn stream = (stream_fn)GetProcAddress(crt, "__acrt_iob_func");
        format_fn format = (format_fn)GetProcAddress(crt, "__stdio_common_vfprintf");
        if (!stream || !GetProcAddress(crt, "_setmode")) return 3;
        if (!format) return 4;
        if (print_value(format, stream(1), "[%d]", 42) != direct) return 5;
        FreeLibrary(crt);
    }
    return 0;
}
