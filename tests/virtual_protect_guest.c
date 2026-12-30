#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static unsigned step;

static void next_step(void)
{
    ++step;
}

static void fail(void)
{
    ExitProcess(step ? step : 1);
}

static void expect_private_ok(char *page, DWORD protect)
{
    DWORD old = 0;
    next_step();
    if (!VirtualProtect(page, 4096, PAGE_READWRITE, &old)) fail();
    if (!VirtualProtect(page, 4096, protect, &old) || old != PAGE_READWRITE) fail();
    if (!VirtualProtect(page, 4096, PAGE_READWRITE, &old)) fail();
}

static void expect_private_bad(char *page, DWORD protect)
{
    DWORD old = 0;
    MEMORY_BASIC_INFORMATION before, after;
    next_step();
    if (!VirtualProtect(page, 4096, PAGE_READWRITE, &old)) fail();
    if (!VirtualQuery(page, &before, sizeof(before))) fail();
    SetLastError(0);
    if (VirtualProtect(page, 4096, protect, &old) || GetLastError() != ERROR_INVALID_PARAMETER) fail();
    if (!VirtualQuery(page, &after, sizeof(after)) || after.Protect != before.Protect || after.State != before.State) fail();
}

static void expect_image_ok(char *page, DWORD protect)
{
    DWORD old = 0;
    next_step();
    if (!VirtualProtect(page, 4096, PAGE_READONLY, &old)) fail();
    if (!VirtualProtect(page, 4096, protect, &old) || old != PAGE_READONLY) fail();
    if (!VirtualProtect(page, 4096, PAGE_READONLY, &old)) fail();
}

static void expect_image_bad(char *page, DWORD protect)
{
    DWORD old = 0;
    MEMORY_BASIC_INFORMATION before, after;
    next_step();
    if (!VirtualProtect(page, 4096, PAGE_READONLY, &old)) fail();
    if (!VirtualQuery(page, &before, sizeof(before))) fail();
    SetLastError(0);
    if (VirtualProtect(page, 4096, protect, &old) || GetLastError() != ERROR_INVALID_PARAMETER) fail();
    if (!VirtualQuery(page, &after, sizeof(after)) || after.Protect != before.Protect || after.State != before.State) fail();
}

void entry(void)
{
    static const DWORD private_ok[] = {
        PAGE_NOACCESS,
        PAGE_READONLY, PAGE_READONLY | PAGE_GUARD, PAGE_READONLY | PAGE_NOCACHE, PAGE_READONLY | PAGE_WRITECOMBINE,
        PAGE_READWRITE, PAGE_READWRITE | PAGE_GUARD, PAGE_READWRITE | PAGE_NOCACHE, PAGE_READWRITE | PAGE_WRITECOMBINE,
        PAGE_EXECUTE, PAGE_EXECUTE | PAGE_GUARD, PAGE_EXECUTE | PAGE_NOCACHE,
        PAGE_EXECUTE_READ, PAGE_EXECUTE_READ | PAGE_GUARD, PAGE_EXECUTE_READ | PAGE_NOCACHE,
        PAGE_EXECUTE_READWRITE, PAGE_EXECUTE_READWRITE | PAGE_GUARD, PAGE_EXECUTE_READWRITE | PAGE_NOCACHE
    };
    static const DWORD private_bad[] = {
        PAGE_NOACCESS | PAGE_GUARD, PAGE_NOACCESS | PAGE_NOCACHE, PAGE_NOACCESS | PAGE_WRITECOMBINE,
        PAGE_READONLY | PAGE_GUARD | PAGE_NOCACHE, PAGE_READONLY | PAGE_GUARD | PAGE_WRITECOMBINE,
        PAGE_READONLY | PAGE_NOCACHE | PAGE_WRITECOMBINE, PAGE_READONLY | PAGE_GUARD | PAGE_NOCACHE | PAGE_WRITECOMBINE,
        PAGE_READWRITE | PAGE_GUARD | PAGE_NOCACHE, PAGE_READWRITE | PAGE_GUARD | PAGE_WRITECOMBINE,
        PAGE_READWRITE | PAGE_NOCACHE | PAGE_WRITECOMBINE, PAGE_READWRITE | PAGE_GUARD | PAGE_NOCACHE | PAGE_WRITECOMBINE,
        PAGE_EXECUTE | PAGE_WRITECOMBINE, PAGE_EXECUTE_READ | PAGE_WRITECOMBINE, PAGE_EXECUTE_READWRITE | PAGE_WRITECOMBINE,
        PAGE_EXECUTE | PAGE_GUARD | PAGE_NOCACHE, PAGE_EXECUTE_READ | PAGE_GUARD | PAGE_NOCACHE,
        PAGE_EXECUTE_READWRITE | PAGE_GUARD | PAGE_NOCACHE,
        PAGE_WRITECOPY, PAGE_EXECUTE_WRITECOPY, PAGE_WRITECOPY | PAGE_GUARD, PAGE_EXECUTE_WRITECOPY | PAGE_GUARD,
        0, 3, 5, 6, 7, 0x11, 0x12, 0x18, 0x21, 0x41, 0x81, 0x800, 0x1000
    };
    static const DWORD image_ok[] = {
        PAGE_NOACCESS,
        PAGE_READONLY, PAGE_READONLY | PAGE_GUARD,
        PAGE_READWRITE, PAGE_READWRITE | PAGE_GUARD,
        PAGE_WRITECOPY, PAGE_WRITECOPY | PAGE_GUARD,
        PAGE_EXECUTE, PAGE_EXECUTE | PAGE_GUARD,
        PAGE_EXECUTE_READ, PAGE_EXECUTE_READ | PAGE_GUARD,
        PAGE_EXECUTE_READWRITE, PAGE_EXECUTE_READWRITE | PAGE_GUARD,
        PAGE_EXECUTE_WRITECOPY, PAGE_EXECUTE_WRITECOPY | PAGE_GUARD
    };
    static const DWORD image_bad[] = {
        PAGE_NOACCESS | PAGE_GUARD, PAGE_NOACCESS | PAGE_NOCACHE, PAGE_NOACCESS | PAGE_WRITECOMBINE,
        PAGE_READONLY | PAGE_NOCACHE, PAGE_READONLY | PAGE_WRITECOMBINE,
        PAGE_READONLY | PAGE_GUARD | PAGE_NOCACHE, PAGE_READONLY | PAGE_GUARD | PAGE_WRITECOMBINE,
        PAGE_READONLY | PAGE_NOCACHE | PAGE_WRITECOMBINE, PAGE_READONLY | PAGE_GUARD | PAGE_NOCACHE | PAGE_WRITECOMBINE,
        PAGE_READWRITE | PAGE_NOCACHE, PAGE_READWRITE | PAGE_WRITECOMBINE,
        PAGE_WRITECOPY | PAGE_NOCACHE, PAGE_WRITECOPY | PAGE_WRITECOMBINE,
        PAGE_EXECUTE | PAGE_NOCACHE, PAGE_EXECUTE | PAGE_WRITECOMBINE,
        PAGE_EXECUTE_READ | PAGE_NOCACHE, PAGE_EXECUTE_READ | PAGE_WRITECOMBINE,
        PAGE_EXECUTE_READWRITE | PAGE_NOCACHE, PAGE_EXECUTE_READWRITE | PAGE_WRITECOMBINE,
        PAGE_EXECUTE_WRITECOPY | PAGE_NOCACHE, PAGE_EXECUTE_WRITECOPY | PAGE_WRITECOMBINE,
        0, 3, 5, 6, 7, 0x11, 0x12, 0x18, 0x21, 0x41, 0x81, 0x800, 0x1000
    };
    char *private_page = (char *)VirtualAlloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    char *image_pages[2];
    unsigned i, page;

    image_pages[0] = (char *)GetModuleHandleA(NULL);
    image_pages[1] = (char *)GetModuleHandleA("kernel32.dll");
    if (!private_page || !image_pages[0] || !image_pages[1]) fail();
    for (i = 0; i < sizeof(private_ok) / sizeof(private_ok[0]); ++i) expect_private_ok(private_page, private_ok[i]);
    for (i = 0; i < sizeof(private_bad) / sizeof(private_bad[0]); ++i) expect_private_bad(private_page, private_bad[i]);
    for (page = 0; page < 2; ++page) {
        for (i = 0; i < sizeof(image_ok) / sizeof(image_ok[0]); ++i) expect_image_ok(image_pages[page], image_ok[i]);
        for (i = 0; i < sizeof(image_bad) / sizeof(image_bad[0]); ++i) expect_image_bad(image_pages[page], image_bad[i]);
    }
    ExitProcess(0);
}
