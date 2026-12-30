#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>

void entry(void)
{
    HKEY key, child, other, missing;
    WCHAR wide[32];
    char ansi[32];
    DWORD v = 5, type, n = 4;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\CXRegTest", 0, NULL, 0, KEY_ALL_ACCESS, NULL, &key, NULL) ||
        RegSetValueExA(key, "v", 0, REG_DWORD, (BYTE *)&v, 4)) ExitProcess(1);
    v = 0;
    if (RegGetValueA(HKEY_CURRENT_USER, "Software\\CXRegTest", "v", RRF_RT_DWORD, &type, &v, &n) ||
        v != 5 || n != 4 || type != REG_DWORD) ExitProcess(2);
    if (RegGetValueW(key, NULL, L"v", RRF_RT_REG_SZ | RRF_ZEROONFAILURE, &type, &v, &n) != ERROR_UNSUPPORTED_TYPE || v)
        ExitProcess(3);
    n = 2;
    if (RegGetValueA(key, NULL, "v", RRF_RT_DWORD, &type, &v, &n) != ERROR_MORE_DATA || n != 4) ExitProcess(4);
    if (RegCreateKeyW(key, L"child\\nested", &child) ||
        RegCreateKeyA(HKEY_CURRENT_USER, "Software\\CXRegOther", &other) ||
        RegSetValueExW(other, L"x", 0, REG_SZ, (const BYTE *)L"abc", 6)) ExitProcess(5);
    if (RegDeleteKeyA(key, "child") != ERROR_ACCESS_DENIED || RegDeleteTreeW(key, L"child") ||
        RegOpenKeyA(key, "child", &missing) != ERROR_FILE_NOT_FOUND) ExitProcess(6);
    if (RegGetValueA(child, NULL, "x", 0, NULL, NULL, NULL) != ERROR_KEY_DELETED) ExitProcess(7);
    n = 0;
    if (RegGetValueW(other, NULL, L"x", 0, &type, NULL, &n) || type != REG_SZ || n != 8) ExitProcess(8);
    if (RegGetValueW(other, NULL, L"x", 0, &type, wide, &n) || lstrcmpW(wide, L"abc")) ExitProcess(9);
    if (!SetEnvironmentVariableA("CX_TEST", "value") ||
        RegSetValueExA(other, "env", 0, REG_EXPAND_SZ, (const BYTE *)"%CX_TEST%", 10)) ExitProcess(10);
    n = sizeof(ansi);
    if (RegGetValueA(other, NULL, "env", RRF_RT_REG_SZ, &type, ansi, &n) ||
        type != REG_SZ || n != 6 || lstrcmpA(ansi, "value")) ExitProcess(11);
    n = sizeof(wide);
    if (RegGetValueW(other, NULL, L"env", RRF_NOEXPAND | RRF_RT_REG_EXPAND_SZ, &type, wide, &n) ||
        type != REG_EXPAND_SZ || n != 20 || lstrcmpW(wide, L"%CX_TEST%")) ExitProcess(12);
    if (RegDeleteTreeA(key, NULL) || RegGetValueA(key, NULL, "v", 0, NULL, NULL, NULL) != ERROR_FILE_NOT_FOUND) ExitProcess(13);
    if (RegSetValueExA(key, "v", 0, REG_DWORD, (BYTE *)&v, 4)) ExitProcess(14);
    RegCloseKey(key);
    RegCloseKey(child);
    RegCloseKey(other);
    if (RegDeleteTreeA(HKEY_CURRENT_USER, "Software\\CXRegTest") ||
        RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\CXRegOther")) ExitProcess(15);
    ExitProcess(0);
}
