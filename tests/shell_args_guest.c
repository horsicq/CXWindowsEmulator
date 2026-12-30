#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

static int equal(const WCHAR *s, const WCHAR *t)
{
    while (*s && *s == *t) {
        ++s;
        ++t;
    }
    return *s == *t;
}

static int check(const WCHAR *line, const WCHAR *a, const WCHAR *b, const WCHAR *c)
{
    int n = -1;
    WCHAR **args = CommandLineToArgvW(line, &n);
    if (!args || n != 3 || args[3] || !equal(args[0], a) || !equal(args[1], b) || !equal(args[2], c)) return 0;
    return LocalFree(args) == NULL;
}

void entry(void)
{
    if (!check(L"a.exe \"b c\" d", L"a.exe", L"b c", L"d")) ExitProcess(1);
    if (!check(L"\"a b.exe\" \t \"\" xyz  ", L"a b.exe", L"", L"xyz")) ExitProcess(2);
    if (!check(L"  a \tb", L"", L"a", L"b")) ExitProcess(3);
    if (!check(L"p a\\\"b c\\\\\"d e\"", L"p", L"a\"b", L"c\\d e")) ExitProcess(4);
    if (!check(L"p a\"b c\"d \"\u03b1 \u4e2d", L"p", L"ab cd", L"\u03b1 \u4e2d")) ExitProcess(5);
    if (!check(L"p \"a\"\"b c", L"p", L"a\"b", L"c")) ExitProcess(6);
    WCHAR path[MAX_PATH];
    int n;
    WCHAR **args = CommandLineToArgvW(L"", &n);
    if (!GetModuleFileNameW(NULL, path, MAX_PATH) || !args || n != 1 || args[1] ||
        !equal(args[0], path) || LocalFree(args)) ExitProcess(7);
    ExitProcess(0);
}
