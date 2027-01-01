/* Runs code from data pages. "blocked" and "allowed" say what must happen;
 * "crash" has no handler, "child" repeats the first word in a child process.
 * The heap is not checked: the emulator still lets its blocks run, see _TODO. */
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

int main(int argc, char **argv)
{
    const int expected = argc > 1 && strcmp(argv[1], "allowed") == 0 ? 7 : -1;
    unsigned char *page = (unsigned char *)VirtualAlloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    void *stack = _alloca(64);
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
    if (argc > 1 && strcmp(argv[1], "crash") == 0) {
        puts("before");
        fflush(stdout);
        return ((int (*)(void))image[1])();
    }
    check("image", image[0], expected);
    check("written image", image[1], expected);
    check("VirtualAlloc", page, expected);
    check("stack", stack, expected);
    VirtualProtect(page, 4096, PAGE_EXECUTE_READ, &old);
    check("executable", page, 7);
    return failures;
}
