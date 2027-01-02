/* DLLs loaded as data, module handles and resource handles. The expected values are those of Windows 11. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

static int failures;
static void check(int condition, int line)
{
    if (!condition) {
        fprintf(stderr, "line %d, error %lu\n", line, GetLastError());
        ++failures;
    }
}
#define CHECK(condition) check((condition) != 0, __LINE__)

static const char *library = "data_file_library.dll";

static void check_resources(HMODULE module)
{
    WCHAR text[20];
    HRSRC found = FindResourceA(module, MAKEINTRESOURCEA(9), (char *)RT_RCDATA);
    HGLOBAL loaded = LoadResource(module, found);
    CHECK(found != NULL && SizeofResource(module, found) == 10);
    CHECK(loaded != NULL && LockResource(loaded) == (void *)loaded && memcmp(loaded, "0123456789", 10) == 0);
    /* The handle is the address of the data entry, which holds the size. */
    CHECK(((IMAGE_RESOURCE_DATA_ENTRY *)found)->Size == 10);
    CHECK(LoadStringW(module, 1, text, 20) == 5 && wcscmp(text, L"Hello") == 0);
    SetLastError(0);
    CHECK(FindResourceA(module, MAKEINTRESOURCEA(8), (char *)RT_RCDATA) == NULL && GetLastError() == ERROR_RESOURCE_NAME_NOT_FOUND);
    CHECK(SizeofResource(module, NULL) == 0 && GetLastError() == ERROR_INVALID_PARAMETER);
}

int main(void)
{
    static const struct { DWORD flags; unsigned tag; DWORD type; } data[] = {
        {LOAD_LIBRARY_AS_DATAFILE, 1, MEM_MAPPED}, {LOAD_LIBRARY_AS_IMAGE_RESOURCE, 2, MEM_IMAGE},
        {LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE, 2, MEM_IMAGE}, {LOAD_LIBRARY_AS_DATAFILE | DONT_RESOLVE_DLL_REFERENCES, 1, MEM_MAPPED}};
    static const DWORD normal[] = {0, DONT_RESOLVE_DLL_REFERENCES, LOAD_WITH_ALTERED_SEARCH_PATH, LOAD_LIBRARY_SEARCH_DEFAULT_DIRS};
    char path[MAX_PATH];
    MEMORY_BASIC_INFORMATION memory;
    HMODULE module, other;
    size_t i;
    SetErrorMode(0x8007);
    for (i = 0; i < sizeof(data) / sizeof(*data); ++i) {
        module = LoadLibraryExA(library, NULL, data[i].flags);
        CHECK(module != NULL && ((size_t)module & 0xffff) == data[i].tag);
        if (!module) continue;
        CHECK(VirtualQuery((void *)((size_t)module & ~(size_t)3), &memory, sizeof(memory)) && memory.Type == data[i].type && memory.Protect == PAGE_READONLY);
        check_resources(module);
        CHECK(GetModuleHandleA(library) == NULL && GetLastError() == ERROR_MOD_NOT_FOUND);
        CHECK(GetModuleFileNameA(module, path, MAX_PATH) == 0 && GetLastError() == ERROR_MOD_NOT_FOUND);
        CHECK(GetProcAddress(module, "data_file_function") == NULL && GetLastError() == ERROR_MOD_NOT_FOUND);
        other = LoadLibraryExA(library, NULL, data[i].flags);
        CHECK(other != NULL && other != module);
        CHECK(FreeLibrary(other) && FreeLibrary(module));
        CHECK(!FreeLibrary(module) && GetLastError() == ERROR_BAD_EXE_FORMAT);
    }
    for (i = 0; i < sizeof(normal) / sizeof(*normal); ++i) {
        module = LoadLibraryExA(library, NULL, normal[i]);
        CHECK(module != NULL && ((size_t)module & 0xffff) == 0);
        if (!module) continue;
        check_resources(module);
        CHECK(GetModuleHandleA(library) == module);
        CHECK(GetModuleFileNameA(module, path, MAX_PATH) != 0 && strrchr(path, '\\') && strcmp(strrchr(path, '\\') + 1, library) == 0);
        CHECK(GetProcAddress(module, "data_file_function") != NULL);
        CHECK(FreeLibrary(module));
        CHECK(!FreeLibrary(module) && GetLastError() == ERROR_MOD_NOT_FOUND);
    }
    CHECK(LoadLibraryExA("missing.dll", NULL, LOAD_LIBRARY_AS_DATAFILE) == NULL && GetLastError() == ERROR_FILE_NOT_FOUND);
    CHECK(LoadLibraryExA("missing.dll", NULL, 0) == NULL && GetLastError() == ERROR_MOD_NOT_FOUND);
    CHECK(LoadLibraryExA(library, NULL, 0x100000) == NULL && GetLastError() == ERROR_INVALID_PARAMETER);
    CHECK(LoadLibraryExA(library, NULL, LOAD_LIBRARY_SEARCH_SYSTEM32) == NULL && GetLastError() == ERROR_MOD_NOT_FOUND);
    CHECK(GetModuleFileNameA(NULL, path, MAX_PATH) != 0 && LoadLibraryA(path) == GetModuleHandleA(NULL));
    return failures != 0;
}
