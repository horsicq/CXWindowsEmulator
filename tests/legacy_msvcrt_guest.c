#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef void *(__cdecl *OpenFd)(int, const char *);
typedef int (__cdecl *GetArgs)(int *, WCHAR ***, WCHAR ***, int, void *);
typedef int (__cdecl *GetPid)(void);
typedef int (__cdecl *IntFn)(int);
typedef int (__cdecl *Compare)(const WCHAR *, const WCHAR *);
typedef int (__cdecl *Open)(const char *, int, int);
typedef int (__cdecl *FileFn)(void *);
typedef SIZE_T (__cdecl *Write)(const char *, SIZE_T, SIZE_T, void *);

void entry(void)
{
    static const char *names[] = {"_fdopen", "__wgetmainargs", "_getpid", "_umask", "_wcsicmp", "_assert", "_dup", "_amsg_exit"};
    static FARPROC funcs[8];
    HMODULE crt = LoadLibraryA("msvcrt.dll");
    WCHAR **argv, **env;
    int argc, startup = 0, mode, fd, other;
    void *stream;
    for (int i = 0; i < 8; ++i) if (!(funcs[i] = GetProcAddress(crt, names[i]))) ExitProcess(1 + i);
    if (((GetArgs)funcs[1])(&argc, &argv, &env, 0, &startup) || argc < 1 || !argv || !*argv || !**argv ||
        argv[argc] || !env || !*env || !**env) ExitProcess(9);
    if ((DWORD)((GetPid)funcs[2])() != GetCurrentProcessId()) ExitProcess(10);
    mode = ((IntFn)funcs[3])(0x80);
    if (((IntFn)funcs[3])(mode) != 0x80) ExitProcess(11);
    if (((Compare)funcs[4])(L"Test", L"tEst") || ((Compare)funcs[4])(L"a", L"B") >= 0) ExitProcess(12);
    fd = ((Open)GetProcAddress(crt, "_open"))("cx_legacy.tmp", 0x8301, 0x180);
    if (fd < 0 || (other = ((IntFn)funcs[6])(fd)) < 0 || other == fd) ExitProcess(13);
    stream = ((OpenFd)funcs[0])(other, "wb");
    if (!stream || ((FileFn)GetProcAddress(crt, "_fileno"))(stream) != other ||
        ((Write)GetProcAddress(crt, "fwrite"))("test", 1, 4, stream) != 4 ||
        ((FileFn)GetProcAddress(crt, "fclose"))(stream)) ExitProcess(14);
    if (((IntFn)GetProcAddress(crt, "_filelength"))(fd) != 4 || ((IntFn)GetProcAddress(crt, "_close"))(fd)) ExitProcess(15);
    DeleteFileA("cx_legacy.tmp");
    if (((OpenFd)funcs[0])(-1, "rb") || ((IntFn)funcs[6])(-1) != -1) ExitProcess(16);
    ((IntFn)funcs[3])(0x80);
    fd = ((Open)GetProcAddress(crt, "_open"))("cx_legacy.tmp", 0x8301, 0x180);
    if (fd < 0 || ((IntFn)GetProcAddress(crt, "_close"))(fd)) ExitProcess(17);
    ((IntFn)funcs[3])(mode);
    if (!(GetFileAttributesA("cx_legacy.tmp") & FILE_ATTRIBUTE_READONLY)) ExitProcess(18);
    SetFileAttributesA("cx_legacy.tmp", FILE_ATTRIBUTE_NORMAL);
    DeleteFileA("cx_legacy.tmp");
    ExitProcess(0);
}
