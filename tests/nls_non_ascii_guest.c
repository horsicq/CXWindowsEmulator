#include <windows.h>

static void write_line(HANDLE out, const char *s) {
    DWORD n = 0;
    DWORD len = 0;
    while (s[len]) ++len;
    WriteFile(out, s, len, &n, NULL);
}

void entry(void) {
    WCHAR out[16];
    BYTE key[64];
    int n;

    n = LCMapStringW(0x0409, LCMAP_UPPERCASE, L"\u00e9\u0436", -1, out, 16);
    if (n != 3 || out[0] != 0x00c9 || out[1] != 0x0416 || out[2] != 0) ExitProcess(1);

    n = LCMapStringW(0x0409, LCMAP_LOWERCASE, L"\u00c9\u0416", -1, out, 16);
    if (n != 3 || out[0] != 0x00e9 || out[1] != 0x0436 || out[2] != 0) ExitProcess(2);

    if (CompareStringW(0x0409, NORM_IGNORECASE, L"\u00e9", -1, L"\u00c9", -1) != CSTR_EQUAL) ExitProcess(3);
    if (CompareStringW(0x0409, 0, L"a-b", -1, L"ab", -1) != CSTR_GREATER_THAN) ExitProcess(4);
    if (CompareStringW(0x0409, SORT_STRINGSORT, L"a-b", -1, L"ab", -1) != CSTR_LESS_THAN) ExitProcess(5);

    n = FoldStringW(MAP_PRECOMPOSED, L"e\u0301", -1, out, 16);
    if (n != 2 || out[0] != 0x00e9 || out[1] != 0) ExitProcess(6);

    n = NormalizeString(NormalizationC, L"e\u0301", -1, out, 16);
    if (n != 2 || out[0] != 0x00e9 || out[1] != 0) ExitProcess(7);

    n = LCMapStringW(0x0409, LCMAP_SORTKEY, L"abc", -1, (LPWSTR)key, sizeof(key));
    if (n != 11) ExitProcess(8);

    write_line(GetStdHandle(STD_OUTPUT_HANDLE), "nls_non_ascii_ok\n");
    ExitProcess(0);
}

