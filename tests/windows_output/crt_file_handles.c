/* SPDX-License-Identifier: MIT */
/* C runtime descriptors made from handles and pipes. */
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
static void bad(const wchar_t *a, const wchar_t *b, const wchar_t *c, unsigned d, uintptr_t e) {}
int main(void) {
    HANDLE h;
    int f, g, p[2], n;
    char b[64];
    DWORD m;
    _set_invalid_parameter_handler(bad);
    setvbuf(stdout, 0, _IONBF, 0);
    h = CreateFileA("osf.tmp", GENERIC_READ | GENERIC_WRITE, 3, 0, CREATE_ALWAYS, 0, 0);
    f = _open_osfhandle((intptr_t)h, 0);
    printf("fd %d same %d\n", f, (HANDLE)_get_osfhandle(f) == h);
    n = _write(f, "a\nb\n", 4);
    printf("write %d size %lu\n", n, GetFileSize(h, 0));
    _lseek(f, 0, SEEK_SET);
    memset(b, 0, 64);
    n = _read(f, b, 60);
    printf("binary read %d\n", n);
    printf("mode %x\n", _setmode(f, _O_BINARY));
    printf("close %d handle open %d\n", _close(f), (int)GetFileSize(h, 0));
    h = CreateFileA("osf.tmp", GENERIC_READ | GENERIC_WRITE, 3, 0, OPEN_EXISTING, 0, 0);
    f = _open_osfhandle((intptr_t)h, _O_TEXT | _O_APPEND);
    printf("text %x\n", _setmode(f, _O_TEXT));
    n = _write(f, "c\nd\n", 4);
    printf("write %d size %lu\n", n, GetFileSize(h, 0));
    _close(f);
    errno = 0;
    f = _open_osfhandle((intptr_t)INVALID_HANDLE_VALUE, 0);
    printf("invalid %d errno %d\n", f, errno);
    errno = 0;
    f = _open_osfhandle(0, 0);
    printf("zero %d errno %d\n", f, errno);
    errno = 0;
    f = _open_osfhandle(0x7770, 0);
    printf("garbage %d errno %d\n", f, errno);
    n = _pipe(p, 4096, _O_BINARY);
    printf("pipe %d %d %d\n", n, p[0], p[1]);
    printf("w %d\n", _write(p[1], "x\ny", 3));
    printf("r %d\n", _read(p[0], b, 60));
    GetHandleInformation((HANDLE)_get_osfhandle(p[0]), &m);
    printf("flags %d\n", (int)m);
    _close(p[1]);
    printf("eof %d\n", _read(p[0], b, 60));
    _close(p[0]);
    n = _pipe(p, 4096, _O_TEXT | _O_NOINHERIT);
    printf("pipe %d\n", n);
    printf("w %d\n", _write(p[1], "x\ny", 3));
    {
        DWORD q = 0;
        PeekNamedPipe((HANDLE)_get_osfhandle(p[0]), 0, 0, 0, &q, 0);
        printf("bytes %lu\n", q);
    }
    printf("r %d\n", _read(p[0], b, 60));
    GetHandleInformation((HANDLE)_get_osfhandle(p[0]), &m);
    printf("flags %d\n", (int)m);
    errno = 0;
    n = _pipe(0, 10, _O_TEXT);
    printf("null %d errno %d\n", n, errno);
    errno = 0;
    p[0] = 5;
    n = _pipe(p, 10, _O_TEXT | _O_BINARY);
    printf("both %d errno %d %d\n", n, errno, p[0]);
    {
        FILE *s;
        h = CreateFileA("osf.tmp", GENERIC_READ, 3, 0, OPEN_EXISTING, 0, 0);
        s = _fdopen(_open_osfhandle((intptr_t)h, _O_RDONLY), "r");
        while (fgets(b, 60, s))
            printf("%d ", (int)strlen(b));
        puts("");
        fclose(s);
    }
    _unlink("osf.tmp");
    return 0;
}
