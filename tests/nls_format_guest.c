#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>

static DWORD locales;

static BOOL CALLBACK locale(WCHAR *name, DWORD flags, LPARAM ctx)
{
    if (!lstrcmpW(name, L"en-US") && ctx == 7 && (flags & LOCALE_WINDOWS)) ++locales;
    return TRUE;
}

void entry(void)
{
    static SYSTEMTIME time = {2024, 2, 0, 29, 5, 6, 7, 0};
    static char a[100];
    static WCHAR w[100];
    static NUMBERFMTA number = {1, 1, 32, ",", ".", 1};
    static CURRENCYFMTW money = {2, 1, 3, L".", L",", 1, 3, L"USD"};
    if (GetDateFormatA(0x409, 0, &time, "yyyy-MM-dd", a, 100) != 11 || lstrcmpA(a, "2024-02-29")) ExitProcess(1);
    if (GetTimeFormatA(0x409, 0, &time, "HH:mm:ss", a, 100) != 9 || lstrcmpA(a, "05:06:07")) ExitProcess(2);
    if (GetNumberFormatA(0x409, 0, "1234567.891", NULL, a, 100) != 13 || lstrcmpA(a, "1,234,567.89")) ExitProcess(3);
    if (GetCurrencyFormatA(0x409, 0, "1234.995", NULL, a, 100) != 10 || lstrcmpA(a, "$1,235.00")) ExitProcess(4);
    if (GetDateFormatW(0x409, 0, &time, NULL, w, 100) != 10 || lstrcmpW(w, L"2/29/2024")) ExitProcess(5);
    if (GetTimeFormatW(LOCALE_INVARIANT, 0, &time, NULL, w, 100) != 9 || lstrcmpW(w, L"05:06:07")) ExitProcess(6);
    if (GetNumberFormatW(0x409, 0, L"-.5", NULL, w, 100) != 6 || lstrcmpW(w, L"-0.50")) ExitProcess(7);
    if (GetCurrencyFormatW(0x409, 0, L"1", NULL, w, 100) != 6 || lstrcmpW(w, L"$1.00")) ExitProcess(8);
    if (!GetDateFormatEx(L"en-US", DATE_LONGDATE, &time, NULL, w, 100, NULL) ||
        lstrcmpW(w, L"Thursday, February 29, 2024")) ExitProcess(9);
    if (GetTimeFormatEx(L"en-US", 0, &time, L"h:mm tt", w, 100) != 8 || lstrcmpW(w, L"5:06 AM")) ExitProcess(10);
    if (GetNumberFormatEx(L"en-US", 0, L"1234567.891", NULL, NULL, 0) != 13 ||
        GetCurrencyFormatEx(L"en-US", 0, L"1", NULL, NULL, 0) != 6) ExitProcess(11);
    if (LCIDToLocaleName(0x409, w, 100, 0) != 6 || lstrcmpW(w, L"en-US")) ExitProcess(12);
    if (GetLocaleInfoEx(L"en-US", LOCALE_SDECIMAL, w, 100) != 2 || lstrcmpW(w, L".")) ExitProcess(13);
    if (!EnumSystemLocalesEx(locale, LOCALE_ALL, 7, NULL) || locales != 1) ExitProcess(14);
    if (!GetNumberFormatA(0x409, 0, "-1234567.95", &number, a, 100) || lstrcmpA(a, "-12.34.568,0")) ExitProcess(15);
    if (!GetCurrencyFormatEx(L"en-US", 0, L"1234.56", &money, w, 100) || lstrcmpW(w, L"1,234.56 USD")) ExitProcess(16);
    if (!GetTimeFormatA(0x409, TIME_NOSECONDS, &time, NULL, a, 100) || lstrcmpA(a, "5:06 AM")) ExitProcess(17);
    if (!GetDateFormatW(0x409, 0, &time, L"ddd 'day' d", w, 100) || lstrcmpW(w, L"Thu day 29")) ExitProcess(18);
    if (GetDateFormatEx(L"", 0, &time, NULL, NULL, 0, NULL) != 11 || LCIDToLocaleName(LOCALE_INVARIANT, w, 100, 0) != 1 ||
        w[0] || GetLocaleInfoEx(L"", LOCALE_SNAME, NULL, 0) != 1) ExitProcess(19);
    if (GetNumberFormatA(0x409, 0, "123", NULL, a, 2) || GetLastError() != ERROR_INSUFFICIENT_BUFFER) ExitProcess(20);
    time.wYear = 2023;
    if (GetDateFormatA(0x409, 0, &time, NULL, a, 100) || GetLastError() != ERROR_INVALID_PARAMETER) ExitProcess(21);
    ExitProcess(0);
}
