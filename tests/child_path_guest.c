/* SPDX-License-Identifier: MIT */
/* child_path_guest DIRECTORY LIBRARY: a child program and a library that lie
 * in DIRECTORY, which can be on another drive, know where they are. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

static int same_path(HMODULE module, const char *expected)
{
    char path[MAX_PATH] = "";
    GetModuleFileNameA(module, path, sizeof(path));
    if (!_stricmp(path, expected)) return 1;
    printf("path '%s', expected '%s'\n", path, expected);
    return 0;
}

int main(int argc, char **argv)
{
    char own[MAX_PATH], child[MAX_PATH], library[MAX_PATH], line[3 * MAX_PATH];
    STARTUPINFOA startup = {sizeof(startup)};
    PROCESS_INFORMATION process;
    DWORD code = 99;
    HMODULE module;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    if (argc == 4) return same_path(NULL, argv[3]) && GetFileAttributesA(argv[3]) != INVALID_FILE_ATTRIBUTES ? 0 : 5;
    if (argc != 3) return 1;
    snprintf(child, sizeof(child), "%s\\child", argv[1]);
    CreateDirectoryA(child, NULL);
    snprintf(library, sizeof(library), "%s\\copy.dll", child);
    strcat(child, "\\child.exe");
    if (!GetModuleFileNameA(NULL, own, sizeof(own)) || !CopyFileA(own, child, FALSE) || !CopyFileA(argv[2], library, FALSE)) return 2;
    module = LoadLibraryA(library);
    if (!module) {
        printf("LoadLibrary failed: %lu\n", GetLastError());
        return 3;
    }
    if (!same_path(module, library)) return 4;
    FreeLibrary(module);
    snprintf(line, sizeof(line), "\"%s\" a b \"%s\"", child, child);
    if (!CreateProcessA(NULL, line, NULL, NULL, FALSE, CREATE_DEFAULT_ERROR_MODE, NULL, NULL, &startup, &process)) return 6;
    WaitForSingleObject(process.hProcess, INFINITE);
    GetExitCodeProcess(process.hProcess, &code);
    return (int)code;
}
