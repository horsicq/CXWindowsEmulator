#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef void *(__cdecl *open_fn)(const char *, const char *);
typedef int (__cdecl *stream_fn)(void *);
typedef void (__cdecl *clear_fn)(void *);
typedef int (__cdecl *set_fn)(int);
typedef int (__cdecl *get_fn)(void);

enum { max_streams = 8192, available = max_streams - 3 };
static void *files[available];
static const char path[] = "cx-stream-limit.tmp";

static int check(HMODULE crt)
{
    open_fn open_file = (open_fn)GetProcAddress(crt, "fopen");
    stream_fn close_file = (stream_fn)GetProcAddress(crt, "fclose");
    stream_fn read_char = (stream_fn)GetProcAddress(crt, "fgetc");
    stream_fn error = (stream_fn)GetProcAddress(crt, "ferror");
    stream_fn eof = (stream_fn)GetProcAddress(crt, "feof");
    clear_fn clear = (clear_fn)GetProcAddress(crt, "clearerr");
    set_fn set_limit = (set_fn)GetProcAddress(crt, "_setmaxstdio");
    get_fn get_limit = (get_fn)GetProcAddress(crt, "_getmaxstdio");
    if (!open_file || !close_file || !read_char || !error || !eof || !clear || !set_limit || !get_limit) return 1;

    if (get_limit() != 512) return 13;
    void *file = open_file(path, "w");
    if (!file || read_char(file) != -1 || !error(file) || eof(file)) return 2;
    clear(file);
    if (error(file) || eof(file) || read_char(file) != -1 || !error(file)) return 3;
    if (close_file(file) != 0 || set_limit(4) != 4) return 4;
    file = open_file(path, "rb");
    if (!file || error(file) || open_file(path, "rb")) return 5;
    if (read_char(file) != -1 || !eof(file) || error(file)) return 6;
    clear(file);
    if (eof(file) || close_file(file) != 0) return 7;
    if (set_limit(2048) != 2048 || get_limit() != 2048) return 8;
    for (unsigned i = 0; i < 600; ++i) {
        files[i] = open_file(path, "rb");
        if (!files[i]) return 9;
    }
    if (set_limit(512) != -1 || get_limit() != 2048) return 10;
    for (unsigned i = 0; i < 600; ++i) {
        if (error(files[i]) || read_char(files[i]) != -1 || !eof(files[i]) || close_file(files[i])) return 11;
    }
    if (set_limit(512) != 512) return 12;
    if (set_limit(max_streams) != max_streams || get_limit() != max_streams) return 14;
    /* Fill the table without requiring thousands of backing files. Exercise
     * the last slot with a regular file, including its reuse after EOF. */
    for (unsigned i = 0; i < available - 1; ++i) {
        files[i] = open_file("NUL", "rb");
        if (!files[i]) return 15;
    }
    file = open_file(path, "rb");
    if (!file || open_file(path, "rb") || read_char(file) != -1 || !eof(file)) return 16;
    if (set_limit(max_streams - 1) != -1 || get_limit() != max_streams || close_file(file)) return 17;
    file = open_file(path, "rb");
    if (!file || eof(file) || error(file) || close_file(file)) return 18;
    for (unsigned i = 0; i < available - 1; ++i) {
        if (close_file(files[i])) return 19;
    }
    return set_limit(512) == 512 && get_limit() == 512 ? 0 : 20;
}

void entry(void)
{
    HANDLE file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) ExitProcess(30);
    CloseHandle(file);
    int status = check(LoadLibraryA("ucrtbase.dll"));
    if (!status) {
        status = check(LoadLibraryA("ucrtbased.dll"));
        if (status) status += 32;
    }
    DeleteFileA(path);
    ExitProcess(status);
}
