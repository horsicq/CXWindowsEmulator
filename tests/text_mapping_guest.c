/* Code pages, character types, text mapping and path names.
 * The program checks itself and runs on Windows too. */
#define _WIN32_WINNT 0x0a00
#include <windows.h>
#include <stdio.h>
#include <string.h>

static int failures;

static void check(int line, int ok)
{
    if (ok) return;
    fprintf(stderr, "line %d: failed, error %lu\n", line, GetLastError());
    ++failures;
}
#define CHECK(x) check(__LINE__, (x))

static int map(DWORD flags, const WCHAR *from, const WCHAR *to)
{
    WCHAR text[64];
    const int length = LCMapStringW(0x409, flags, from, -1, text, 64);
    return length == (int)wcslen(to) + 1 && !wcscmp(text, to);
}

static int refused(DWORD flags, DWORD error)
{
    WCHAR text[64];
    SetLastError(0);
    return !LCMapStringW(0x409, flags, L"Ab", -1, text, 64) && GetLastError() == error;
}

static WORD type(DWORD kind, WCHAR c)
{
    WORD value = 0xffff;
    return GetStringTypeW(kind, &c, 1, &value) ? value : 0xffff;
}

static int path(int longer, const WCHAR *from, const WCHAR *to, DWORD error)
{
    WCHAR text[300];
    SetLastError(0);
    const DWORD length = longer ? GetLongPathNameW(from, text, 300) : GetShortPathNameW(from, text, 300);
    if (!to) return !length && GetLastError() == error;
    return length == wcslen(to) && !wcscmp(text, to) &&
           (longer ? GetLongPathNameW(from, NULL, 0) : GetShortPathNameW(from, NULL, 0)) == length + 1;
}

static void code_pages(void)
{
    char bytes[32];
    BOOL used = 9;
    WCHAR text[32];
    /* No program without Chinese resources gets the bytes of code page 936. */
    CHECK(WideCharToMultiByte(CP_ACP, 0, L"a\x6ce8z\xe9", -1, bytes, 32, NULL, &used) == 5);
    CHECK(!strcmp(bytes, "a?z\xe9") && used == TRUE);
    CHECK(WideCharToMultiByte(936, 0, L"\x6ce8\x518c", -1, bytes, 32, NULL, NULL) == 5 && !strcmp(bytes, "\xd7\xa2\xb2\xe1"));
    HWND window = CreateWindowExA(0, "STATIC", "cr\xe9\xe9" "e", 0, 0, 0, 10, 10, HWND_MESSAGE, NULL, NULL, NULL);
    CHECK(window && GetWindowTextW(window, text, 32) == 5 && !wcscmp(text, L"cr\xe9\xe9" L"e"));
    CHECK(SetWindowTextW(window, L"\x6ce8\x518c") && GetWindowTextA(window, bytes, 32) == 2 && !strcmp(bytes, "??"));
    DestroyWindow(window);
}

static void character_types(void)
{
    CHECK(type(CT_CTYPE2, 0x0100) == C2_LEFTTORIGHT && type(CT_CTYPE2, 0x05d0) == C2_RIGHTTOLEFT);
    CHECK(type(CT_CTYPE3, 0x0300) == (C3_NONSPACING | C3_DIACRITIC));
    CHECK(type(CT_CTYPE3, 0x4e00) == (C3_IDEOGRAPH | C3_ALPHA));
    CHECK(type(CT_CTYPE3, 0xd800) == C3_HIGHSURROGATE && type(CT_CTYPE3, 0xdc00) == C3_LOWSURROGATE);
}

static void mapping(void)
{
    CHECK(map(NORM_IGNORENONSPACE, L"A\x301" L"b-c, \xe9", L"Ab-c, e"));
    CHECK(map(NORM_IGNORESYMBOLS, L"A\x301" L"b-c, \xe9", L"A\x301" L"bc\xe9"));
    CHECK(map(NORM_IGNORENONSPACE | NORM_IGNORESYMBOLS, L"A\x301" L"b-c, \xe9", L"Abce"));
    CHECK(refused(NORM_IGNORENONSPACE | LCMAP_UPPERCASE, ERROR_INVALID_FLAGS) && refused(0x20000000, ERROR_INVALID_PARAMETER));
    CHECK(refused(LCMAP_SORTKEY | LCMAP_UPPERCASE, ERROR_INVALID_FLAGS));
    CHECK(refused(LCMAP_SORTKEY | LCMAP_SIMPLIFIED_CHINESE, ERROR_INVALID_FLAGS));
    CHECK(CompareStringEx(L"en-US", SORT_DIGITSASNUMBERS, L"a9", -1, L"a10", -1, NULL, NULL, 0) == CSTR_LESS_THAN);
    CHECK(CompareStringEx(L"en-US", SORT_DIGITSASNUMBERS, L"9", -1, L"\xb2", -1, NULL, NULL, 0) == CSTR_GREATER_THAN);
}

static void chinese(void)
{
    CHECK(map(LCMAP_SIMPLIFIED_CHINESE, L"a\x570b\x9ad4", L"a\x56fd\x4f53"));
    CHECK(map(LCMAP_TRADITIONAL_CHINESE | LCMAP_UPPERCASE, L"a\x56fd", L"A\x570b"));
    CHECK(refused(LCMAP_SIMPLIFIED_CHINESE | LCMAP_TRADITIONAL_CHINESE, ERROR_INVALID_FLAGS));
}

static void path_names(void)
{
    static const WCHAR folder[] = L"Text Services Folder", file[] = L"Text Services Folder\\A Long Name.text";
    static const WCHAR plain[] = L"Text Services Folder\\MixedUp.Txt";
    CHECK(CreateDirectoryW(folder, NULL) || GetLastError() == ERROR_ALREADY_EXISTS);
    CloseHandle(CreateFileW(file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL));
    CloseHandle(CreateFileW(plain, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL));
    CHECK(path(1, file, file, 0) && path(1, folder, folder, 0));
    /* Only a name that could be a short one takes the spelling of the disk. */
    CHECK(path(1, L"text services folder\\mixedup.txt", L"text services folder\\MixedUp.Txt", 0));
    CHECK(path(1, L"Text Services Folder\\none", NULL, ERROR_FILE_NOT_FOUND) && path(0, L"Text Services Folder\\none", NULL, ERROR_FILE_NOT_FOUND));
    CHECK(path(1, L"no folder\\x", NULL, ERROR_PATH_NOT_FOUND) && path(1, L"", NULL, ERROR_PATH_NOT_FOUND));
    CHECK(path(1, L"text*", NULL, ERROR_INVALID_NAME));
    CHECK(GetFileAttributesW(L"C:\\Windows\\System32") & FILE_ATTRIBUTE_DIRECTORY);
    /* The files stay: a deleted folder can still be there when the next run makes it again. */
}

int main(int argc, char **argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    if (argc > 1 && !strcmp(argv[1], "chinese")) chinese();
    else {
        code_pages();
        character_types();
        mapping();
        path_names();
    }
    return failures ? 1 : 0;
}
