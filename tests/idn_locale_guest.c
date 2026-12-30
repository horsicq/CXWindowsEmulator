#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>

void entry(void)
{
    WCHAR text[128];
    int n = NormalizeString(NormalizationC, L"e\x0301", 2, text, 128);
    if (n != 1 || text[0] != 0xe9) ExitProcess(1);
    n = IdnToAscii(0, L"b\xfc" L"cher.de", -1, text, 128);
    if (n != 17 || lstrcmpW(text, L"xn--bcher-kva.de")) ExitProcess(2);
    if (LocaleNameToLCID(L"de-DE", 0) != 1031 || LocaleNameToLCID(L"EN-us", 0) != 1033 ||
        LocaleNameToLCID(L"fr-FR", 0) != 1036) ExitProcess(3);
    if (IdnToUnicode(0, L"xn--bcher-kva.de", -1, text, 128) != 10 || lstrcmpW(text, L"b\xfc" L"cher.de"))
        ExitProcess(4);
    if (IdnToAscii(0, L"b\xfc" L"cher.de", -1, NULL, 0) != 17 ||
        IdnToAscii(0, L"b\xfc" L"cher.de", -1, text, 4) || GetLastError() != ERROR_INSUFFICIENT_BUFFER) ExitProcess(5);
    if (IdnToAscii(0, L"\x4f8b\x3048.\x30c6\x30b9\x30c8", -1, text, 128) <= 0 ||
        lstrcmpW(text, L"xn--r8jz45g.xn--zckzah")) ExitProcess(6);
    if (NormalizeString(NormalizationD, L"\xc5", -1, text, 128) != 3 || lstrcmpW(text, L"A\x030a") ||
        NormalizeString(NormalizationKC, L"\xfb01", -1, text, 128) != 3 || lstrcmpW(text, L"fi")) ExitProcess(7);
    if (NormalizeString(NormalizationC, L"\x1100\x1161", -1, text, 128) != 2 || text[0] != 0xac00) ExitProcess(8);
    if (!IsNormalizedString(NormalizationC, L"\xe9", 1) || IsNormalizedString(NormalizationC, L"e\x0301", 2)) ExitProcess(9);
    if (NormalizeString(NormalizationKD, L"\xfb01", 1, NULL, 0) != 2 ||
        NormalizeString(NormalizationKD, L"\xfb01", 1, text, 1) >= 0 ||
        GetLastError() != ERROR_INSUFFICIENT_BUFFER) ExitProcess(10);
    if (IdnToAscii(0, L"b\xfc" L"cher.de", 10, text, 128) != 17 || lstrcmpW(text, L"xn--bcher-kva.de")) ExitProcess(11);
    if (IdnToUnicode(0, L"xn--", -1, text, 128) || IdnToAscii(0, L"empty..test", -1, text, 128)) ExitProcess(12);
    if (LocaleNameToLCID(L"", 0) != LOCALE_INVARIANT || LocaleNameToLCID(L"de", 0x08000000) != 7 ||
        LocaleNameToLCID(L"de", 0) != 1031 || LocaleNameToLCID(L"invalid!", 0)) ExitProcess(13);
    if (NormalizeString(NormalizationC, L"\xd834\xdd1e", 2, text, 128) != 2 ||
        text[0] != 0xd834 || text[1] != 0xdd1e) ExitProcess(14);
    ExitProcess(0);
}
