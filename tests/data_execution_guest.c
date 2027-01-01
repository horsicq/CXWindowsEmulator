/* Runs code from data pages. "blocked" and "allowed" say what must happen;
 * "crash" has no handler, "child" repeats the first word in a child process. */
#include <windows.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>

static const unsigned char code[] = {0xb8, 7, 0, 0, 0, 0xc3}; /* mov eax, 7; ret */
__declspec(align(4096)) static unsigned char image[2][4096] = {{0xb8, 7, 0, 0, 0, 0xc3}, {0xb8, 7, 0, 0, 0, 0xc3}};
static int failures;

static int call(void *page)
{
    __try {
        return ((int (*)(void))page)();
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION && GetExceptionInformation()->ExceptionRecord->ExceptionInformation[0] == 8 &&
                GetExceptionInformation()->ExceptionRecord->ExceptionInformation[1] == (ULONG_PTR)page) {
        return -1;
    }
}

static void check(const char *name, void *page, int expected)
{
    const int result = call(page);
    printf("%s %d\n", name, result);
    if (result != expected) ++failures;
}

/* Blocks of executable and ordinary heaps never share a page. */
static void mixed_heaps(int expected)
{
    HANDLE executable = HeapCreate(HEAP_CREATE_ENABLE_EXECUTE, 0, 0), ordinary = HeapCreate(0, 0, 0);
    void *run[200], *data[200], *block;
    int i, wrong = 0;
    for (i = 0; i < 200; ++i) {
        run[i] = HeapAlloc(executable, 0, 16 + i * 13 % 700);
        data[i] = HeapAlloc(i & 1 ? ordinary : GetProcessHeap(), 0, 16 + i * 7 % 700);
        memcpy(run[i], code, sizeof(code));
        memcpy(data[i], code, sizeof(code));
    }
    for (i = 0; i < 200; ++i) wrong += (call(run[i]) != 7) + (call(data[i]) != expected);
    for (i = 0; i < 200; i += 3) HeapFree(executable, 0, run[i]);
    for (i = 0; i < 200; ++i) {
        block = malloc(40 + i * 5);
        memcpy(block, code, sizeof(code));
        wrong += call(block) != expected;
    }
    if (!HeapValidate(executable, 0, NULL) || !HeapDestroy(executable)) ++wrong;
    for (i = 0; i < 200; ++i) {
        block = malloc(4000 + i * 64);
        memcpy(block, code, sizeof(code));
        wrong += call(block) != expected;
    }
    printf("mixed heaps: %d wrong\n", wrong);
    failures += wrong != 0;
}

typedef BOOL(WINAPI *set_policy)(DWORD);
typedef BOOL(WINAPI *get_policy)(HANDLE, DWORD *, BOOL *);
typedef LONG(NTAPI *query_process)(HANDLE, int, void *, ULONG, ULONG *);

static void policy_is(void *page, DWORD expected_flags, BOOL expected_permanent, ULONG expected_bits)
{
    DWORD flags = 99;
    BOOL permanent = 99;
    ULONG bits = 99;
    ((get_policy)GetProcAddress(GetModuleHandleA("kernel32"), "GetProcessDEPPolicy"))(GetCurrentProcess(), &flags, &permanent);
    ((query_process)GetProcAddress(GetModuleHandleA("ntdll"), "NtQueryInformationProcess"))(GetCurrentProcess(), 0x22, &bits, 4, NULL);
    printf("policy %lu %d %lx\n", flags, permanent, bits);
    if (flags != expected_flags || permanent != expected_permanent || bits != expected_bits || call(page) != (flags ? -1 : 7)) ++failures;
}

static void policy_set(DWORD flags, DWORD expected_error)
{
    DWORD error = 0;
    if (!((set_policy)GetProcAddress(GetModuleHandleA("kernel32"), "SetProcessDEPPolicy"))(flags)) error = GetLastError();
    printf("set %lu error %lu\n", flags, error);
    if (error != expected_error) ++failures;
}

/* Only a 32-bit program without NX_COMPAT may change its policy, and only until it turns DEP on. */
static void policy(void *page, int may_change)
{
    if (!may_change) {
        policy_is(page, 3, TRUE, 0xd);
        policy_set(0, sizeof(void *) == 8 ? 50 : 5);
        policy_set(4, sizeof(void *) == 8 ? 50 : 87);
        policy_is(page, 3, TRUE, 0xd);
        return;
    }
    policy_is(page, 0, FALSE, 0x32);
    policy_set(0, 0);
    policy_set(2, 87);
    policy_is(page, 0, FALSE, 0x32);
    policy_set(3, 0);
    policy_is(page, 3, TRUE, 0x3d);
    policy_set(0, 5);
    policy_is(page, 3, TRUE, 0x3d);
}

int main(int argc, char **argv)
{
    const int expected = argc > 1 && strcmp(argv[1], "allowed") == 0 ? 7 : -1;
    unsigned char *page = (unsigned char *)VirtualAlloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    void *heap = malloc(64), *stack = _alloca(64);
    MEMORY_BASIC_INFORMATION memory;
    HANDLE executable;
    DWORD old;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    if (argc > 2 && strcmp(argv[2], "child") == 0) {
        char command[MAX_PATH + 32], path[MAX_PATH];
        STARTUPINFOA startup = {sizeof(startup)};
        PROCESS_INFORMATION child;
        GetModuleFileNameA(NULL, path, sizeof(path));
        _snprintf(command, sizeof(command), "\"%s\" %s", path, argv[1]);
        if (!CreateProcessA(path, command, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &child)) return 2;
        WaitForSingleObject(child.hProcess, INFINITE);
        GetExitCodeProcess(child.hProcess, &old);
        return (int)old;
    }
    image[1][100] = 1;
    memcpy(page, code, sizeof(code));
    memcpy(stack, code, sizeof(code));
    memcpy(heap, code, sizeof(code));
    if (argc > 2 && strcmp(argv[2], "policy") == 0) {
        policy(page, expected == 7);
        return failures;
    }
    if (argc > 1 && strcmp(argv[1], "crash") == 0) {
        puts("before");
        fflush(stdout);
        return ((int (*)(void))image[1])();
    }
    check("image", image[0], expected);
    check("written image", image[1], expected);
    check("VirtualAlloc", page, expected);
    check("stack", stack, expected);
    check("heap", heap, expected);
    if (VirtualQuery(heap, &memory, sizeof(memory)) != sizeof(memory) || memory.Protect != PAGE_READWRITE ||
        memory.AllocationProtect != PAGE_READWRITE) ++failures;
    executable = HeapCreate(HEAP_CREATE_ENABLE_EXECUTE, 0, 0);
    heap = HeapAlloc(executable, 0, 64);
    memcpy(heap, code, sizeof(code));
    check("executable heap", heap, 7);
    heap = HeapReAlloc(executable, 0, heap, 0x180000);
    check("large block", heap, 7);
    mixed_heaps(expected);
    VirtualProtect(page, 4096, PAGE_EXECUTE_READ, &old);
    check("executable", page, 7);
    return failures;
}
