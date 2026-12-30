#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <oleauto.h>

int _fltused;

static int check(WORD year, WORD month, WORD day, WORD hour, double value)
{
    SYSTEMTIME input = {year, month, 0, day, hour, 0, 0, 0}, output;
    double date = -1;
    if (!SystemTimeToVariantTime(&input, &date) || date != value) return 0;
    if (!VariantTimeToSystemTime(value, &output)) return 0;
    return output.wYear == year && output.wMonth == month && output.wDay == day &&
           output.wHour == hour && !output.wMinute && !output.wSecond && !output.wMilliseconds;
}

void entry(void)
{
    HMODULE ole = LoadLibraryA("oleaut32.dll");
    if (!check(2026, 12, 30, 6, 46386.25)) ExitProcess(1);
    if (!check(1899, 12, 30, 0, 0.0) || !check(1899, 12, 29, 6, -1.25)) ExitProcess(2);
    if (!check(2000, 2, 29, 12, 36585.5) || !check(1900, 3, 1, 0, 61.0)) ExitProcess(3);
    if (!check(100, 1, 1, 0, -657434.0) || !check(9999, 12, 31, 0, 2958465.0)) ExitProcess(4);
    if (GetProcAddress(ole, MAKEINTRESOURCEA(184)) != GetProcAddress(ole, "SystemTimeToVariantTime") ||
        GetProcAddress(ole, MAKEINTRESOURCEA(185)) != GetProcAddress(ole, "VariantTimeToSystemTime")) ExitProcess(5);
    SYSTEMTIME st;
    if (VariantTimeToSystemTime(2958466.0, &st) || VariantTimeToSystemTime(-657435.0, &st)) ExitProcess(6);
    if (!VariantTimeToSystemTime(-0.5, &st) || st.wDay != 30 || st.wHour != 12 || st.wDayOfWeek != 6) ExitProcess(7);
    ExitProcess(0);
}
