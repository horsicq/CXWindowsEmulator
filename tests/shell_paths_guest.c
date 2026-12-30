#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <shlwapi.h>
#include <shlobj.h>

void entry(void)
{
    static char a[MAX_PATH];
    static WCHAR w[MAX_PATH];
    static const char text[] = "abcDEF";
    static const WCHAR wide[] = L"Agnes";
    if (PathCombineA(a, "C:\\x", "..\\y") != a || lstrcmpA(a, "C:\\y")) ExitProcess(1);
    if (PathCombineW(w, L"C:\\x", L"y") != w || lstrcmpW(w, L"C:\\x\\y")) ExitProcess(2);
    if (!PathCanonicalizeA(a, "one\\.\\two\\..\\file") || lstrcmpA(a, "one\\file")) ExitProcess(3);
    if (!PathCanonicalizeW(w, L"\\\\srv\\share\\dir\\..\\file") || lstrcmpW(w, L"\\\\srv\\share\\file")) ExitProcess(4);
    if (!PathRemoveFileSpecA(a) || lstrcmpA(a, "one") ||
        !PathRemoveFileSpecW(w) || lstrcmpW(w, L"\\\\srv\\share")) ExitProcess(5);
    if (!PathMatchSpecA("abc.txt", "*.bin; *.TXT") || PathMatchSpecW(L"a.txt", L"??.txt")) ExitProcess(6);
    if (StrToIntA("42x") != 42 || StrToIntW(L"-17") != -17 || StrToIntA("") != 0) ExitProcess(7);
    if (StrStrIA(text, "cd") != text + 2 || StrStrIW(wide, L"NE") != wide + 2 || StrStrIW(L"abc", L"def")) ExitProcess(8);
    if (StrCmpLogicalW(L"file2", L"file10") >= 0 || StrCmpLogicalW(L"A", L"a")) ExitProcess(9);
    if (StrFormatByteSizeA(1024, a, MAX_PATH) != a || lstrcmpA(a, "1.00 KB")) ExitProcess(10);
    if (StrFormatByteSizeW(1048576, w, MAX_PATH) != w || lstrcmpW(w, L"1.00 MB")) ExitProcess(11);
    if (!GetFullPathNameA("cx-dir\\child", MAX_PATH, a, NULL) || SHCreateDirectoryExA(NULL, a, NULL) ||
        !PathFileExistsA(a)) ExitProcess(12);
    if (!GetFullPathNameW(L"cx-dir\\child", MAX_PATH, w, NULL) ||
        SHCreateDirectoryExW(NULL, w, NULL) != ERROR_ALREADY_EXISTS || !PathFileExistsW(w)) ExitProcess(13);
    if (!RemoveDirectoryW(w) || !RemoveDirectoryA("cx-dir") || PathFileExistsA(a)) ExitProcess(14);
    if (!PathCanonicalizeW(w, L"") || lstrcmpW(w, L"\\")) ExitProcess(15);
    if (!PathCombineA(a, "C:\\", "a") || !PathRemoveFileSpecA(a) || lstrcmpA(a, "C:\\") || PathRemoveFileSpecA(a))
        ExitProcess(16);
    if (!PathCombineW(w, L"D:\\x\\y", L"\\leaf") || lstrcmpW(w, L"D:\\leaf")) ExitProcess(17);
    if (!PathCombineW(w, w, L"..\\x") || lstrcmpW(w, L"D:\\x")) ExitProcess(18);
    if (!StrFormatByteSizeW(1LL << 33, w, MAX_PATH) || lstrcmpW(w, L"8.00 GB")) ExitProcess(19);
    ExitProcess(0);
}
