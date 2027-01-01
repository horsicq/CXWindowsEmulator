/* Page protection as VirtualQuery and VirtualProtect report it. Every expected
 * value was measured on Windows 11; the program also passes there. Image pages
 * and copy views are copy-on-write until the first write. */
#include <stdio.h>
#include <windows.h>

#pragma comment(linker, "/SECTION:.rwx,ERW")
#pragma section(".ro", read)
#pragma section(".rwx", read, execute) /* and writable, see above */
#pragma section(".fresh", read, write)
__declspec(allocate(".ro")) const volatile char constant[16384] = {1};
__declspec(allocate(".rwx")) volatile char everything[16384] = {1};
__declspec(allocate(".fresh")) volatile char fresh[65536] = {1};
#pragma section(".common", read, write, shared)
__declspec(allocate(".common")) volatile char common[16384] = {1};

#define CHECK(value, expected) do { unsigned long got = (unsigned long)(value); \
    if (got != (expected)) { printf("line %d: %lx, expected %lx\n", __LINE__, got, (unsigned long)(expected)); return 1; } } while (0)

static char *page(const volatile void *address) { return (char *)(((ULONG_PTR)address + 4095) & ~(ULONG_PTR)4095); }
static MEMORY_BASIC_INFORMATION query(const void *address) { MEMORY_BASIC_INFORMATION info = {0}; VirtualQuery(address, &info, sizeof(info)); return info; }
static DWORD now(const void *address) { return query(address).Protect; }
/* The old protection, or the error code with the top bit. */
static DWORD protect(void *address, SIZE_T size, DWORD value)
{
    DWORD old = 0xeeee;
    return VirtualProtect(address, size, value, &old) ? old : 0x80000000 | GetLastError();
}
static DWORD write_fault(volatile char *address)
{
    __try { *address = 1; } __except (EXCEPTION_EXECUTE_HANDLER) { return GetExceptionCode(); }
    return 0;
}

static int image_pages(void)
{
    static const struct { DWORD value, first, copied; } table[] = {
        {1, 1, 1}, {2, 2, 2}, {4, 8, 4}, {8, 8, 4}, {0x10, 0x10, 0x10}, {0x20, 0x20, 0x20}, {0x40, 0x80, 0x40}, {0x80, 0x80, 0x40},
        {0x102, 0x102, 0x102}, {0x104, 0x108, 0x104}, {0x108, 0x108, 0x104}, {0x140, 0x180, 0x140}, {0x180, 0x180, 0x140}};
    char *a = page(fresh), *code = (char *)((ULONG_PTR)image_pages & ~(ULONG_PTR)4095);
    unsigned i;
    CHECK(now(page(constant)), 2); CHECK(now(page(everything)), 0x80); CHECK(now(code), 0x20); CHECK(now(GetModuleHandleA(NULL)), 2);
    CHECK(query(a).AllocationProtect, 0x80); CHECK(query(a).Type, MEM_IMAGE); CHECK(query(a).AllocationBase == GetModuleHandleA(NULL), 1);
    CHECK(a[0], 1); CHECK(now(a), 8); a[0] = 2; CHECK(now(a), 4); CHECK(now(a + 4096), 8); CHECK(query(a).RegionSize, 4096);
    page(everything)[0] = 2; CHECK(now(page(everything)), 0x40); CHECK(now(page(everything) + 4096), 0x80);
    CHECK(write_fault(code), EXCEPTION_ACCESS_VIOLATION); CHECK(write_fault(page(constant)), EXCEPTION_ACCESS_VIOLATION);
    for (i = 0; i < sizeof(table) / sizeof(*table); ++i) {
        protect(a, 4096, table[i].value); CHECK(now(a), table[i].copied);
        protect(a + 4096, 4096, table[i].value); CHECK(now(a + 4096), table[i].first);
    }
    /* A range with different pages; only the first old value is returned. */
    a = page(fresh) + 8192; a[4096] = 1;
    CHECK(protect(a, 12288, 0x40), 8); CHECK(now(a), 0x80); CHECK(now(a + 4096), 0x40); CHECK(now(a + 8192), 0x80);
    CHECK(protect(a + 4095, 2, 2), 0x80); CHECK(now(a + 4096), 2); CHECK(now(a + 8192), 0x80);
    CHECK(protect(a, 4096, 0x204), 0x80000057); CHECK(protect(a, 4096, 0), 0x80000057);
    /* Writes by the system count too. */
    a = page(fresh) + 20480; CHECK(now(a), 8); GetSystemTimeAsFileTime((FILETIME *)a); CHECK(now(a), 4);
    a += 4096; CHECK(WriteProcessMemory(GetCurrentProcess(), a, "x", 1, NULL), 1); CHECK(now(a), 4);
    a += 4096; CHECK(VirtualProtect(page(fresh) + 32768, 4096, 4, (DWORD *)a), 1); CHECK(*(DWORD *)a, 8); CHECK(now(a), 4);
    a = page(fresh) + 36864; CHECK(protect(a, 4096, 0x104), 8); CHECK(now(a), 0x108);
    CHECK(write_fault(a), STATUS_GUARD_PAGE_VIOLATION); CHECK(now(a), 8); CHECK(write_fault(a), 0); CHECK(now(a), 4);
    CHECK(protect(code, 4096, 0x40), 0x20); CHECK(now(code), 0x80); *(volatile char *)code = *(volatile char *)code; CHECK(now(code), 0x40);
    CHECK(protect(code, 4096, 0x20), 0x40); CHECK(now(code), 0x20);
    return 0;
}

static int private_pages(void)
{
    char *a = VirtualAlloc(NULL, 8192, MEM_COMMIT, 4);
    CHECK(protect(a, 4096, 0x204), 4); CHECK(now(a), 4); CHECK(protect(a, 4096, 0x402), 4); CHECK(now(a), 2); CHECK(protect(a, 4096, 8), 0x80000057);
    a = VirtualAlloc(NULL, 8192, MEM_COMMIT, 0x204);
    CHECK(now(a), 0x204); CHECK(protect(a, 4096, 2), 0x204); CHECK(now(a), 0x202); CHECK(protect(a, 4096, 1), 0x202); CHECK(now(a), 1);
    CHECK(protect(a, 4096, 0x104), 1); CHECK(now(a), 0x204); CHECK(protect(a, 4096, 0x20), 0x204); CHECK(now(a), 0x220);
    a = VirtualAlloc(NULL, 8192, MEM_COMMIT, 0x404);
    CHECK(protect(a, 4096, 0x202), 0x404); CHECK(now(a), 0x402); CHECK(protect(a, 4096, 0x20), 0x80000057);
    VirtualFree(a, 4096, MEM_DECOMMIT); CHECK(VirtualAlloc(a, 4096, MEM_COMMIT, 4) == a, 1); CHECK(now(a), 0x404);
    return 0;
}

static int mapped_pages(void)
{
    HANDLE section = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_EXECUTE_READWRITE, 0, 8192, NULL);
    char *reading = MapViewOfFile(section, FILE_MAP_READ, 0, 0, 0), *writing = MapViewOfFile(section, FILE_MAP_WRITE, 0, 0, 0);
    char *copy = MapViewOfFile(section, FILE_MAP_COPY, 0, 0, 0), *code = MapViewOfFile(section, FILE_MAP_COPY | FILE_MAP_EXECUTE, 0, 0, 0);
    char *peer = MapViewOfFile(section, FILE_MAP_WRITE, 0, 0, 0);
    CHECK(now(reading), 2); CHECK(protect(reading, 4096, 4), 0x80000057); CHECK(protect(reading, 4096, 0x20), 0x80000057); CHECK(protect(reading, 4096, 8), 2);
    CHECK(now(writing), 4); CHECK(protect(writing, 4096, 8), 4); CHECK(now(writing), 8); CHECK(protect(writing, 4096, 4), 8); CHECK(now(writing), 4);
    CHECK(now(copy), 8); copy[0] = 1; CHECK(now(copy), 4); CHECK(now(copy + 4096), 8); CHECK(writing[0], 0);
    CHECK(protect(copy, 4096, 4), 0x80000057); CHECK(protect(copy, 4096, 8), 4); CHECK(now(copy), 4);
    CHECK(now(code), 0x80); code[0] = 1; CHECK(now(code), 0x40); CHECK(protect(code, 4096, 0x40), 0x80000057); CHECK(protect(code, 4096, 0x20), 0x40);
    /* A shared view can become private one page at a time. The next
     * page stays shared, even in a FILE_MAP_COPY view until written. */
    CHECK(protect(writing, 4096, PAGE_WRITECOPY), PAGE_READWRITE);
    peer[0] = 2; CHECK(writing[0], 2); CHECK(copy[0], 1);
    writing[0] = 3; writing[4096] = 4;
    CHECK(now(writing), PAGE_READWRITE); CHECK(peer[0], 2); CHECK(copy[4096], 4);
    peer[0] = 5; CHECK(writing[0], 3);
    CHECK(protect(writing, 4096, PAGE_READWRITE), PAGE_READWRITE);
    writing[0] = 6; CHECK(FlushViewOfFile(writing, 8192), 1);
    CHECK(peer[0], 5); CHECK(peer[4096], 4);
    return 0;
}

static DWORD patch(char *address, SIZE_T size, SIZE_T *count)
{
    static const char bytes[16] = {0};
    *count = 99;
    return WriteProcessMemory(GetCurrentProcess(), address, bytes, size, count) ? 0 : GetLastError();
}

/* WriteProcessMemory opens code pages for the copy, but not data pages. */
static int patched_pages(void)
{
    static const struct { DWORD value, error; SIZE_T count; } table[] = {
        {1, 998, 99}, {2, 998, 99}, {4, 0, 4}, {0x10, 0, 4}, {0x20, 0, 4}, {0x40, 0, 4}};
    char *a = VirtualAlloc(NULL, 65536, MEM_COMMIT, 4), *code = (char *)((ULONG_PTR)image_pages & ~(ULONG_PTR)4095);
    SIZE_T count;
    DWORD old;
    unsigned i;
    for (i = 0; i < sizeof(table) / sizeof(*table); ++i) {
        a[0] = 1; protect(a, 4096, table[i].value);
        CHECK(patch(a, 4, &count), table[i].error); CHECK(count, table[i].count); CHECK(now(a), table[i].value);
        protect(a, 4096, 4); CHECK(a[0], table[i].error != 0);
    }
    protect(a + 4096, 4096, 0x20); protect(a + 8192, 4096, 2);
    CHECK(patch(a + 4088, 16, &count), 299); CHECK(count, 8);
    CHECK(patch(a + 8184, 16, &count), 0); CHECK(count, 8);
    CHECK(WriteProcessMemory(GetCurrentProcess(), code, code, 4, NULL), 1); CHECK(now(code), 0x20);
    /* Execute-only pages can be read, too. */
    a += 16384;
    memcpy(a, "\xb8\7\0\0\0\xc3", 6); CHECK(VirtualProtect(a, 4096, 0x10, &old), 1);
    CHECK(((int (*)(void))a)(), 7); CHECK(*(volatile unsigned char *)a, 0xb8); CHECK(memcmp(a, "\xb8\7\0\0\0\xc3", 6), 0);
    CHECK(write_fault(a), EXCEPTION_ACCESS_VIOLATION);
    a = page(common); CHECK(now(a), 4); a[0] = 2; CHECK(now(a), 4);
    return 0;
}

int main(void)
{
    return image_pages() || private_pages() || mapped_pages() || patched_pages();
}
