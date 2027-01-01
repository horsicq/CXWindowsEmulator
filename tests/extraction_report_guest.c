/* SPDX-License-Identifier: MIT */
/* What an installer can do that a journal of writes alone does not tell. */
#include <windows.h>
#include <string.h>

static int put(const wchar_t *path, const char *text)
{
    DWORD written = 0;
    HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;
    int ok = WriteFile(file, text, (DWORD)strlen(text), &written, NULL) && written == strlen(text);
    return CloseHandle(file) && ok;
}

static int value(const wchar_t *name, DWORD type, const void *data, DWORD size)
{
    HKEY key;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Probe \x4e2d", 0, NULL, 0, KEY_ALL_ACCESS, NULL, &key, NULL)) return 0;
    LONG status = data ? RegSetValueExW(key, name, 0, type, data, size) : RegDeleteValueW(key, name);
    RegCloseKey(key);
    return !status;
}

int main(int argc, char **argv)
{
    const char *mode = argc > 1 ? argv[1] : "";
    DWORD number = 1;
    if (!strcmp(mode, "child")) return !value(L"Child", REG_DWORD, &number, 4);
    if (!CreateDirectoryW(L"C:\\payload", NULL)) return 2;
    if (!strcmp(mode, "rename")) {
        return !(CreateDirectoryW(L"C:\\payload\\tmpdir", NULL) && CreateDirectoryW(L"C:\\payload\\tmpdir\\sub", NULL) &&
                 put(L"C:\\payload\\tmpdir\\app.tmp", "MZ") && put(L"C:\\payload\\tmpdir\\sub\\\x0424.txt", "deep") &&
                 MoveFileW(L"C:\\payload\\tmpdir\\app.tmp", L"C:\\payload\\tmpdir\\app.exe") &&
                 MoveFileW(L"C:\\payload\\tmpdir", L"C:\\payload\\final"));
    }
    if (!strcmp(mode, "movein")) return !MoveFileW(L"C:\\before", L"C:\\payload\\moved");
    if (!strcmp(mode, "value1") || !strcmp(mode, "value2")) {
        number = (DWORD)(mode[5] - '0');
        return !value(L"Choice", REG_DWORD, &number, 4);
    }
    if (!strcmp(mode, "seed"))
        return !(value(L"Old", REG_SZ, L"old", 8) && value(L"Gone", REG_BINARY, "\1", 1) && value(L"Kept", REG_DWORD, &number, 4));
    /* The saved registry holds Kept, Old and Gone. */
    if (!strcmp(mode, "saved"))
        return !(value(L"Old", REG_SZ, L"new", 8) && value(L"Gone", 0, NULL, 0) && value(L"Kept", REG_DWORD, &number, 4) &&
                 value(L"", REG_BINARY, "\0\xff", 2));
    if (!strcmp(mode, "children")) {
        STARTUPINFOA start = {sizeof(start)};
        PROCESS_INFORMATION process;
        char command[] = "guest.exe child";
        DWORD code = 1;
        if (!CreateProcessA("C:\\guest.exe", command, NULL, NULL, FALSE, 0, NULL, NULL, &start, &process)) return 3;
        WaitForSingleObject(process.hProcess, INFINITE);
        GetExitCodeProcess(process.hProcess, &code);
        return (int)code;
    }
    return 4;
}
