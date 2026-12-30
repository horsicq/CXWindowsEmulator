#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>

void entry(void)
{
    HKEY key, child, read_only;
    DWORD v = 3, values = 0, type = 0, size = sizeof v, len = 20;
    DWORD subkeys, max_key, max_name, max_data;
    WCHAR name[20];
    char ansi[8];
    const WCHAR *path = L"Software\\CXRegValues";
    if (RegCreateKeyExW(HKEY_CURRENT_USER, path, 0, NULL, 0, KEY_ALL_ACCESS, NULL, &key, NULL) ||
        RegSetValueExW(key, L"v", 0, REG_DWORD, (const BYTE *)&v, sizeof v)) ExitProcess(1);
    if (RegQueryInfoKeyW(key, NULL, NULL, NULL, NULL, NULL, NULL, &values, NULL, NULL, NULL, NULL) || values != 1) ExitProcess(2);
    if (RegEnumValueW(key, 0, name, &len, NULL, &type, NULL, &size) || len != 1 ||
        name[0] != L'v' || name[1] || type != REG_DWORD || size != sizeof v) ExitProcess(3);
    if (RegCreateKeyW(key, L"child", &child) ||
        RegSetValueExW(child, L"another", 0, REG_DWORD, (const BYTE *)&v, sizeof v) ||
        RegSetValueExW(key, NULL, 0, REG_SZ, (const BYTE *)L"abcd", 10)) ExitProcess(4);
    if (RegQueryInfoKeyW(key, NULL, NULL, NULL, &subkeys, &max_key, NULL, &values, &max_name, &max_data, NULL, NULL) ||
        subkeys != 1 || max_key != 5 || values != 2 || max_name != 1 || max_data != 10) ExitProcess(5);
    len = 1;
    if (RegEnumValueW(key, 0, name, &len, NULL, NULL, NULL, NULL) != ERROR_MORE_DATA) ExitProcess(6);
    v = 0;
    len = 20;
    size = 1;
    if (RegEnumValueW(key, 0, name, &len, NULL, NULL, (BYTE *)&v, &size) != ERROR_MORE_DATA || size != 4 || v) ExitProcess(7);
    len = 20;
    if (RegEnumValueW(key, 0, name, &len, NULL, NULL, (BYTE *)&v, &size) || v != 3) ExitProcess(8);
    if (RegOpenKeyExW(key, NULL, 0, KEY_QUERY_VALUE, &read_only) ||
        RegDeleteValueW(read_only, L"v") != ERROR_ACCESS_DENIED) ExitProcess(9);
    RegCloseKey(read_only);
    if (RegDeleteValueW(key, L"V") || RegDeleteValueW(key, L"v") != ERROR_FILE_NOT_FOUND ||
        RegQueryValueExW(key, L"v", NULL, NULL, NULL, NULL) != ERROR_FILE_NOT_FOUND) ExitProcess(10);
    len = 20;
    size = sizeof ansi;
    if (RegEnumValueA(key, 0, ansi, &len, NULL, &type, NULL, &size) || len || ansi[0] || size != 5 || type != REG_SZ) ExitProcess(11);
    len = 20;
    if (RegEnumValueW(key, 1, name, &len, NULL, NULL, NULL, NULL) != ERROR_NO_MORE_ITEMS ||
        RegDeleteValueA(key, NULL) || RegQueryInfoKeyA(key, NULL, NULL, NULL, NULL, NULL, NULL, &values, NULL, NULL, NULL, NULL) ||
        values != 0) ExitProcess(12);
    RegCloseKey(child);
    RegCloseKey(key);
    if (RegDeleteTreeW(HKEY_CURRENT_USER, path)) ExitProcess(13);
    ExitProcess(0);
}
