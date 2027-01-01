/* Buffers and positions of C and C++ file streams. stream_files.py compares
 * every part with the same program on this Windows. */
#include <windows.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <share.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fstream>
#include <iostream>

static const char *T = "stream_files.tmp";
static char big[40000];
static long size_now(void) {
    HANDLE h = CreateFileA(T, GENERIC_READ, 7, NULL, OPEN_EXISTING, 0, NULL);
    long n = h == INVALID_HANDLE_VALUE ? -1 : (long)GetFileSize(h, NULL);
    CloseHandle(h);
    return n;
}
static void show(const char *what, FILE *f) {
    fprintf(stderr, "%s: size %ld tell %ld os %ld\n", what, size_now(), f ? ftell(f) : -2L, f ? _lseek(_fileno(f), 0, 1) : -2L);
}
static void content(const char *what) {
    char b[200];
    DWORD n = 0, i;
    HANDLE h = CreateFileA(T, GENERIC_READ, 7, NULL, OPEN_EXISTING, 0, NULL);
    ReadFile(h, b, 150, &n, NULL);
    CloseHandle(h);
    fprintf(stderr, "%s: ", what);
    for (i = 0; i < n; ++i)
        fprintf(stderr, b[i] < ' ' ? "\\%d" : "%c", b[i]);
    fprintf(stderr, "\n");
}
static int buffers(void) {
    FILE *f, *g;
    char buf[64] = {0}, own[512];
    int i;
    memset(big, 'x', sizeof big);
    f = fopen(T, "w");
    fprintf(f, "one\n");
    show("printf", f);
    fputs("two\n", f);
    fputc('3', f);
    show("puts", f);
    fflush(f);
    show("fflush", f);
    fputs("tail", f);
    fseek(f, 1, SEEK_SET);
    show("fseek", f);
    fputs("N", f);
    show("over", f);
    rewind(f);
    show("rewind", f);
    fclose(f);
    content("text");
    f = fopen(T, "wb");
    for (i = 0; i < 5; ++i) {
        fwrite(big, 1, 1500, f);
        show("1500", f);
    }
    fclose(f);
    show("closed", NULL);
    f = fopen(T, "wb");
    fwrite(big, 1, 8999, f);
    show("8999", f);
    fputs("q", f);
    show("q", f);
    fclose(f);
    show("closed", NULL);
    f = fopen(T, "wb");
    setvbuf(f, NULL, _IONBF, 0);
    fputs("abc", f);
    show("nbf", f);
    fclose(f);
    f = fopen(T, "wb");
    setvbuf(f, NULL, _IOFBF, 16);
    fputs("0123456789", f);
    show("16a", f);
    fputs("abcdefghij", f);
    show("16b", f);
    fclose(f);
    memset(own, '.', sizeof own);
    f = fopen(T, "wb");
    setvbuf(f, own, _IOFBF, sizeof own);
    fputs("visible", f);
    fprintf(stderr, "own %.9s\n", own);
    show("own", f);
    own[0] = 'V';
    fclose(f);
    content("own");
    f = fopen(T, "a");
    fputs("+app", f);
    show("append", f);
    fclose(f);
    content("append");
    f = fopen(T, "r+b");
    fputs("RW", f);
    show("r+", f);
    fseek(f, 0, SEEK_CUR);
    i = (int)fread(buf, 1, 5, f);
    fprintf(stderr, "read %d %.5s\n", i, buf);
    fseek(f, 0, SEEK_CUR);
    fputs("##", f);
    show("r+2", f);
    fclose(f);
    content("r+");
    f = fopen(T, "wb");
    fputs("A", f);
    (void)_write(_fileno(f), "B", 1);
    fputs("C", f);
    fclose(f);
    content("order");
    f = fopen(T, "wb");
    fputs("lost", f);
    i = _dup(_fileno(f));
    _close(_fileno(f));
    _dup2(i, _fileno(f));
    _close(i);
    fprintf(stderr, "dup2 size %ld\n", size_now());
    fclose(f);
    content("dup2");
    f = fopen(T, "wb");
    fputs("dup", f);
    i = _dup(_fileno(f));
    _write(i, "1", 1);
    fflush(f);
    _close(i);
    fclose(f);
    content("dup");
    i = _open(T, _O_CREAT | _O_TRUNC | _O_RDWR | _O_BINARY, 0600);
    f = _fdopen(i, "wb");
    g = _fdopen(i, "wb");
    fprintf(stderr, "two streams %d\n", f != g);
    fputs("first ", f);
    fputs("second ", g);
    fputs("third ", f);
    fflush(g);
    fflush(f);
    content("streams");
    fprintf(stderr, "same fd %d\n", _fileno(f) == _fileno(g));
    fclose(f);
    _open(T, _O_RDONLY);
    fclose(g);
    f = fopen(T, "wb");
    fputs("x", f);
    _putc_nolock('y', f);
    _fwrite_nolock("zz", 1, 2, f);
    show("nolock", f);
    i = _flushall();
    fprintf(stderr, "flushall %d size %ld\n", i, size_now());
    fclose(f);
    f = fopen(T, "wb");
    fputs("exit", f);
    {
        fpos_t p;
        fgetpos(f, &p);
        fprintf(stderr, "pos %d\n", (int)p);
    }
    i = -1;
    {
        errno_t e = _sopen_s(&i, T, _O_RDONLY | _O_BINARY, _SH_DENYNO, 0);
        fprintf(stderr, "sopen_s %d %d", e, i > 2);
        _close(i);
        e = _sopen_s(&i, "missing.tmp", _O_RDONLY, _SH_DENYNO, 0);
        fprintf(stderr, " %d %d %d\n", e, i, errno);
    }
    i = _open("missing.tmp", _O_RDONLY);
    fprintf(stderr, "open %d %d\n", i, errno);
    i = _dup(0);
    _close(0);
    {
        int second = _open(T, _O_RDONLY);
        fprintf(stderr, "lowest %d\n", second);
        _dup2(i, 0);
        _close(i);
    }
    fprintf(stderr, "out: type %lu", GetFileType(GetStdHandle(STD_OUTPUT_HANDLE)));
    printf("hello\n");
    fprintf(stderr, " tell %ld", ftell(stdout));
    fflush(stdout);
    fprintf(stderr, " tell %ld", ftell(stdout));
    {
        LARGE_INTEGER z = {0}, n = {0}, s = {0};
        HANDLE o = GetStdHandle(STD_OUTPUT_HANDLE);
        BOOL ok;
        DWORD e;
        SetLastError(0);
        ok = GetFileSizeEx(o, &s);
        e = GetLastError();
        fprintf(stderr, " size %d %lld %lu", ok, s.QuadPart, e);
        SetLastError(0);
        ok = SetFilePointerEx(o, z, &n, FILE_CURRENT);
        e = GetLastError();
        fprintf(stderr, " pos %d %lld %lu", ok, n.QuadPart, e);
        n.QuadPart = 0;
        z.QuadPart = -1;
        SetLastError(0);
        ok = SetFilePointerEx(o, z, &n, FILE_END);
        e = GetLastError();
        fprintf(stderr, " end-1 %d %lld %lu", ok, n.QuadPart, e);
        z.QuadPart = -100;
        SetLastError(0);
        ok = SetFilePointerEx(o, z, NULL, FILE_BEGIN);
        e = GetLastError();
        fprintf(stderr, " neg %d %lu\n", ok, e);
        z.QuadPart = 0;
        SetFilePointerEx(o, z, NULL, FILE_END);
        fprintf(stderr, "lseek %ld filelength %ld", _lseek(1, 0, SEEK_END), _filelength(1));
        {
            struct _stat st;
            _fstat(1, &st);
            fprintf(stderr, " fstat %d %ld %o\n", 0, (long)st.st_size, st.st_mode);
        }
    }
    printf("world\n");
    i = fseek(stdout, 2, SEEK_SET);
    printf("LL");
    fprintf(stderr, "fseek %d tell %ld\n", i, ftell(stdout));
    rewind(stdout);
    printf("J");
    fseek(stdout, 0, SEEK_END);
    printf("end\n");
    fflush(stdout);
    {
        HANDLE o = GetStdHandle(STD_OUTPUT_HANDLE);
        BOOL ok;
        SetFilePointer(o, -2, NULL, FILE_END);
        ok = SetEndOfFile(o);
        fprintf(stderr, "truncate %d %lu size %lu\n", ok, ok ? 0 : GetLastError(), GetFileSize(o, NULL));
    }
    f = _fdopen(1, "w");
    fprintf(stderr, "alias %d\n", f != stdout);
    printf("S1 ");
    fprintf(f, "A1 ");
    printf("S2 ");
    fprintf(f, "A2 ");
    fflush(f);
    fflush(stdout);
    _dup2(2, 1);
    fclose(f);
    _dup2(2, 1);
    return 0;
}

static int streams(const char *program, int child) {
    if (child) {
        char b[64];
        int n = 0;
        while (fgets(b, 64, stdin))
            ++n;
        printf("child %d\n", n);
        return 0;
    }
    memset(big, 'y', sizeof big - 1);
    {
        std::ofstream o(T);
        o << "stream " << 12;
        fprintf(stderr, "of %ld", size_now());
        o.flush();
        fprintf(stderr, " flush %ld", size_now());
        o << "x";
        o.seekp(0);
        fprintf(stderr, " seekp %ld", size_now());
        o << std::string(5000, 'z');
        fprintf(stderr, " 5000 %ld tell %d\n", size_now(), (int)o.tellp());
    }
    fprintf(stderr, "closed %ld\n", size_now());
    {
        std::fstream f(T, std::ios::in | std::ios::out | std::ios::binary);
        char q[5] = {0};
        f.read(q, 4);
        f.seekp(1);
        f << "@@";
        f.seekg(0);
        f.read(q, 4);
        fprintf(stderr, "fstream %s\n", q);
    }
    FILE *f = fopen(T, "wb");
    setvbuf(f, NULL, _IOFBF, 20000);
    fwrite(big, 1, 15000, f);
    fprintf(stderr, "big %ld", size_now());
    fwrite(big, 1, 15000, f);
    fprintf(stderr, " %ld", size_now());
    fclose(f);
    fprintf(stderr, " %ld\n", size_now());
    f = fopen(T, "wb");
    setbuf(f, NULL);
    fputc('a', f);
    fprintf(stderr, "setbuf %ld\n", size_now());
    fclose(f);
    f = fopen(T, "wb");
    for (int i = 0; i < 5000; i++)
        fputc('a' + i % 26, f);
    fprintf(stderr, "putc %ld tell %ld\n", size_now(), ftell(f));
    fprintf(f, "%s", big);
    fprintf(stderr, "printf %ld\n", size_now());
    fclose(f);
    f = fopen(T, "w");
    for (int i = 0; i < 3000; i++)
        fputs("l\n", f);
    fprintf(stderr, "lines %ld tell %ld\n", size_now(), ftell(f));
    fclose(f);
    f = fopen(T, "w");
    fputws(L"wide", f);
    fputwc(L'!', f);
    fwprintf(f, L"%d", 5);
    fprintf(stderr, "wide %ld tell %ld\n", size_now(), ftell(f));
    f = freopen(T, "a", f);
    fputs("more", f);
    fprintf(stderr, "freopen %ld\n", size_now());
    _fcloseall();
    fprintf(stderr, "fcloseall %ld\n", size_now());
    char cmd[300];
    sprintf(cmd, "%s child", program);
    fflush(stdout);
    f = _popen(cmd, "w");
    for (int i = 0; i < 2000; i++)
        fputs("line\n", f);
    int r = _pclose(f);
    fprintf(stderr, "pclose %d\n", r);
    f = tmpfile();
    fputs("abc", f);
    rewind(f);
    fprintf(stderr, "tmp %c\n", fgetc(f));
    fclose(f);
    f = fopen(T, "w+");
    fputs("one\ntwo\n", f);
    fseek(f, 0, SEEK_SET);
    char l[9] = {0};
    fgets(l, 9, f);
    long t = ftell(f);
    fseek(f, 0, SEEK_CUR);
    fputs("TWO", f);
    fseek(f, 0, SEEK_END);
    fprintf(stderr, "w+ %ld %ld %s", t, ftell(f), l);
    fclose(f);
    std::cout << "cout ";
    printf("printf ");
    std::cout << "again\n";
    std::cerr << "cerr\n";
    printf("last");
    return 0;
}

static int input(void) {
    char b[16] = {0};
    DWORD n = 0;
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    LARGE_INTEGER z = {0}, p = {0};
    int i;
    const struct {
        int d, m;
    } t[] = {{0, 1}, {5, 0}, {-3, 1}, {-4, 2}, {0, 0}, {100, 0}, {2, 1}, {-500, 1}, {3, 0}};
    ReadFile(h, b, 4, &n, NULL);
    printf("first %lu %.4s\n", n, b);
    for (i = 0; i < 9; ++i) {
        BOOL ok;
        DWORD e;
        z.QuadPart = t[i].d;
        SetLastError(0);
        ok = SetFilePointerEx(h, z, &p, t[i].m);
        e = GetLastError();
        memset(b, 0, 16);
        n = 0;
        ReadFile(h, b, 4, &n, NULL);
        printf("%d %d: %d %lld err %lu read %lu '%s'\n", t[i].d, t[i].m, ok, p.QuadPart, ok ? 0 : e, n, b);
    }
    i = fseek(stdin, 6, SEEK_SET);
    fgets(b, 9, stdin);
    printf("fseek %d '%s' tell %ld\n", i, b, ftell(stdin));
    rewind(stdin);
    fgets(b, 9, stdin);
    printf("rewind '%s' tell %ld\n", b, ftell(stdin));
    while (fgets(b, 16, stdin)) {
    }
    printf("eof %d\n", feof(stdin));
    rewind(stdin);
    fgets(b, 9, stdin);
    printf("again '%s' eof %d\n", b, feof(stdin));
    printf("lseek %ld", _lseek(0, 3, SEEK_SET));
    memset(b, 0, 16);
    n = _read(0, b, 4);
    printf(" read %lu '%s'\n", n, b);
    return 0;
}

static int finish(int how) {
    FILE *f = fopen("stream_end.tmp", "w");
    fputs("text", f);
    printf("out");
    switch (how) {
    case 0:
        TerminateProcess(GetCurrentProcess(), 5);
        break;
    case 1:
        FatalExit(7);
        break;
    case 2:
        RaiseException(0xe0000001, 0, 0, 0);
        break;
    case 3:
        _exit(6);
    case 4:
        exit(8);
    case 5:
        return 9;
    default:
        ExitProcess(4);
    }
    return 1;
}

int main(int argc, char **argv) {
    SetErrorMode(0x8007);
    if (argc > 2)
        return finish(atoi(argv[2]));
    if (argc < 2)
        return buffers();
    return !strcmp(argv[1], "input") ? input() : streams(argv[0], !strcmp(argv[1], "child"));
}
