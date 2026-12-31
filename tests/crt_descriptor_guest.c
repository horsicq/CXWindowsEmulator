#define _CRT_SECURE_NO_WARNINGS
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <windows.h>
#ifdef _DEBUG
#include <crtdbg.h>
#endif

static void __cdecl ignore_invalid(const wchar_t *a, const wchar_t *b, const wchar_t *c, unsigned d, uintptr_t e)
{
    (void)a; (void)b; (void)c; (void)d; (void)e;
}

int main(void)
{
    int flags = _O_WRONLY | _O_CREAT | _O_TRUNC | _O_BINARY;
    int mode = _S_IREAD | _S_IWRITE;
    int fd, old;
    FILE *one, *two, *attached;
#ifdef _DEBUG
    _CrtSetReportMode(_CRT_ASSERT, 0);
#endif
    _set_invalid_parameter_handler(ignore_invalid);
    if (_dup2(1, 20) != 0 || _write(20, "x", 1) != 1 || _close(20)) return 1;
    fd = _open("descriptor.bin", flags, mode);
    old = _open("replaced.bin", flags, mode);
    if (fd < 0 || old < 0 || _write(old, "old", 3) != 3) return 2;
    if (_dup2(fd, old) || _dup2(old, old) || _write(fd, "a", 1) != 1 || _write(old, "\n", 1) != 1) return 3;
    errno = 0;
    if (_dup2(-1, old) != -1 || errno != EBADF) return 4;
    errno = 0;
    if (_dup2(fd, -1) != -1 || errno != EBADF) return 5;
    if (_write(old, "c", 1) != 1 || _close(old)) return 6;
    one = fopen("one.txt", "w");
    two = fopen("two.txt", "w");
    old = _open("attached.txt", flags, mode);
    attached = _fdopen(old, "wb");
    if (!one || !two || !attached || _fileno(attached) != old) return 7;
    if (fputs("one\n", one) < 0 || fputs("two\n", two) < 0 || fputs("three\n", attached) < 0) return 8;
    if (_flushall() != 6) return 9;
    if (fputs("last", attached) < 0) return 10;
    if (_fcloseall() != 3 || _fcloseall() != 0 || _flushall() != 3) return 11;
    if (_write(fd, "d", 1) != 1 || _close(fd)) return 12;
    for (int dest = 1; dest <= 2; ++dest) {
        DWORD which = dest == 1 ? STD_OUTPUT_HANDLE : STD_ERROR_HANDLE;
        DWORD written = 0;
        int saved = _dup(dest);
        fd = _open(dest == 1 ? "out.bin" : "err.bin", flags, mode);
        if (saved < 0 || fd < 0 || _dup2(fd, dest) || _close(fd)) return 13;
        if (GetStdHandle(which) != (HANDLE)_get_osfhandle(dest)) return 14;
        if (!WriteFile(GetStdHandle(which), "api\n", 4, &written, NULL) || written != 4) return 15;
        if (_write(dest, "crt", 3) != 3 || _dup2(saved, dest) || _close(saved)) return 16;
        if (GetStdHandle(which) != (HANDLE)_get_osfhandle(dest)) return 17;
    }
    return 0;
}
