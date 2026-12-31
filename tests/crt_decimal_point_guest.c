#define API __declspec(dllimport)
API void __stdcall ExitProcess(unsigned);
API char *setlocale(int, const char *);
struct lconv { char *decimal_point; };
API struct lconv *localeconv(void);
API int __stdio_common_vsprintf(unsigned long long, char *, __SIZE_TYPE__, const char *, void *, __builtin_va_list);
int _fltused = 0;

static int format(char *buffer, __SIZE_TYPE__ size, const char *spec, ...)
{
    __builtin_va_list args;
    __builtin_va_start(args, spec);
    int count = __stdio_common_vsprintf(2u, buffer, size, spec, 0, args);
    __builtin_va_end(args);
    return count;
}

static int check(int category, const char *name, char point)
{
    if (!setlocale(category, name)) return 0;
    const struct lconv *lc = localeconv();
    if (!lc || !lc->decimal_point || lc->decimal_point[0] != point) return 0;

    /* Only the floating conversion changes, even when the literal has a dot. */
    char text[7];
    return format(text, sizeof(text), "v.%.2f", 1.5) == 6 &&
           text[0] == 'v' && text[1] == '.' && text[2] == '1' && text[3] == point &&
           text[4] == '5' && text[5] == '0' && text[6] == '\0';
}

void entry(void)
{
    enum { LC_ALL = 0, LC_NUMERIC = 4 };
    if (!check(LC_ALL, "en-US", '.')) ExitProcess(1);
    if (!check(LC_NUMERIC, "de-DE", ',')) ExitProcess(2);
    if (!check(LC_NUMERIC, ".UTF8", '.')) ExitProcess(3);
    if (!check(LC_ALL, "German", ',')) ExitProcess(4);
    if (!check(LC_ALL, "German_Germany.1252", ',')) ExitProcess(5);
    if (!check(LC_ALL, "C", '.')) ExitProcess(6);
    ExitProcess(0);
}
