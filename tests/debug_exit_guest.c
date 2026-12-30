#define WIN32_LEAN_AND_MEAN
#include <windows.h>
typedef int (__cdecl *set_mode_fn)(int,int);
typedef void *(__cdecl *set_file_fn)(int,void *);
typedef int (__cdecl *flags_fn)(int);
typedef void *(__cdecl *alloc_fn)(SIZE_T);
typedef void (__cdecl *free_fn)(void *);
typedef void (__cdecl *exit_fn)(int);
typedef int (__cdecl *atexit_fn)(void (__cdecl *)(void));
static void *block;
static free_fn release;
#ifdef CX_FREE_AT_EXIT
static void __cdecl cleanup(void) { release(block); }
#endif

void entry(void)
{
    HMODULE crt = LoadLibraryA("ucrtbased.dll");
    if (!crt) ExitProcess(10);
    set_mode_fn mode = (set_mode_fn)GetProcAddress(crt, "_CrtSetReportMode");
    set_file_fn file = (set_file_fn)GetProcAddress(crt, "_CrtSetReportFile");
    flags_fn flags = (flags_fn)GetProcAddress(crt, "_CrtSetDbgFlag");
    alloc_fn allocate = (alloc_fn)GetProcAddress(crt, "malloc");
    release = (free_fn)GetProcAddress(crt, "free");
    exit_fn finish = (exit_fn)GetProcAddress(crt, "exit");
    if (!mode || !file || !flags || !allocate || !release || !finish) ExitProcess(11);
    mode(0, 1);
    file(0, (void *)(INT_PTR)-5);
    flags(1 | 32); /* _CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF */
    block = allocate(10);
    if (!block) ExitProcess(12);
    char *text = (char *)block;
    text[0] = 'a';
    text[1] = 'b';
    text[2] = 'c';
    text[3] = 0;
#ifdef CX_FREE_AT_EXIT
    atexit_fn on_exit = (atexit_fn)GetProcAddress(crt, "atexit");
    if (!on_exit || on_exit(cleanup)) ExitProcess(14);
#endif
    finish(0);
    ExitProcess(15);
}
