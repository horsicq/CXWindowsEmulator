/* Redirected standard handles and the console opened by name.
 * Every expected value was measured on Windows 11. */
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define CHECK(condition) do { if (!(condition)) return fail(__LINE__); } while (0)
#define FAILS(call, error) (SetLastError(0), !(call) && GetLastError() == (error))

static char text[] = "one two three four five six seven";
static char program[MAX_PATH + 16];

static int fail(int line)
{
    char message[32];
    DWORD count;
    /* Standard output can be under test, so leave a file as well. */
    FILE *log = fopen("standard_streams.log", "a");
    if (log) {
        fprintf(log, "line %d, error %lu\n", line, GetLastError());
        fclose(log);
    }
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), message, (DWORD)sprintf(message, "line %d\n", line), &count, NULL);
    return 1;
}

static int console_objects(void)
{
    LARGE_INTEGER zero = {0}, value;
    CONSOLE_SCREEN_BUFFER_INFO info;
    struct _stat64 status;
    HANDLE in, out, copy;
    DWORD mode, count;
    FILE *stream;
    int fd;
    CHECK(GetFileType(GetStdHandle(STD_OUTPUT_HANDLE)) != FILE_TYPE_CHAR && GetFileType(GetStdHandle(STD_ERROR_HANDLE)) != FILE_TYPE_CHAR);
    in = CreateFileA("CONIN$", GENERIC_READ | GENERIC_WRITE, 3, NULL, OPEN_EXISTING, 0, NULL);
    out = CreateFileA("CONOUT$", GENERIC_READ | GENERIC_WRITE, 3, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(in != INVALID_HANDLE_VALUE && out != INVALID_HANDLE_VALUE && in != out);
    CHECK(GetFileType(in) == FILE_TYPE_CHAR && GetFileType(out) == FILE_TYPE_CHAR);
    CHECK(GetConsoleMode(in, &mode) && GetConsoleMode(out, &mode));
    CHECK(GetConsoleScreenBufferInfo(out, &info) && !GetConsoleScreenBufferInfo(in, &info));
    CHECK(FAILS(GetFileSizeEx(out, &value), ERROR_INVALID_FUNCTION));
    CHECK(FAILS(PeekNamedPipe(in, NULL, 0, NULL, NULL, NULL), ERROR_INVALID_FUNCTION));
    CHECK(SetFilePointerEx(out, zero, &value, FILE_CURRENT) && !value.QuadPart);
    CHECK(FlushFileBuffers(in) && FAILS(FlushFileBuffers(out), ERROR_INVALID_HANDLE));
    CHECK(WriteFile(out, "a", 1, &count, NULL) && count == 1);
    CHECK(WriteConsoleW(out, L"bc", 2, &count, NULL) && count == 2);
    CHECK(DuplicateHandle(GetCurrentProcess(), out, GetCurrentProcess(), &copy, 0, FALSE, DUPLICATE_SAME_ACCESS));
    CHECK(CloseHandle(out) && GetConsoleMode(copy, &mode) && CloseHandle(copy) && !GetConsoleMode(copy, &mode) && CloseHandle(in));
    fd = _open("CONOUT$", _O_WRONLY);
    CHECK(fd >= 0 && _isatty(fd) && _write(fd, "d\n", 2) == 2);
    CHECK(!_fstat64(fd, &status) && status.st_mode == _S_IFCHR && !_close(fd));
    stream = fopen("CONOUT$", "w");
    CHECK(stream && fprintf(stream, "text\n") == 5 && fputs("more\n", stream) >= 0 && fputwc(L'w', stream) == L'w');
    CHECK(!fclose(stream));
    CHECK(!_isatty(1) && !_isatty(2));
    return 0;
}

static int input_file(void)
{
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    LARGE_INTEGER zero = {0}, value;
    struct _stat64 status;
    static char data[70000];
    DWORD count;
    CHECK(GetFileType(in) == FILE_TYPE_DISK && GetFileSizeEx(in, &value) && value.QuadPart == 70000);
    CHECK(GetFileSize(in, &count) == 70000 && !count);
    CHECK(!_fstat64(0, &status) && status.st_size == 70000 && (status.st_mode & _S_IFMT) == _S_IFREG);
    CHECK(FAILS(ReadConsoleA(in, data, 1, &count, NULL), ERROR_INVALID_PARAMETER));
    /* One call returns everything that it asks for. */
    CHECK(ReadFile(in, data, 60000, &count, NULL) && count == 60000 && data[0] == 'a' && data[59999] == 'a' + 59999 % 26);
    CHECK(SetFilePointerEx(in, zero, &value, FILE_CURRENT) && value.QuadPart == 60000);
    CHECK(SetFilePointer(in, 0, NULL, FILE_CURRENT) == 60000);
    CHECK(_setmode(0, _O_BINARY) >= 0 && _read(0, data, 4000) == 4000 && data[0] == 'a' + 60000 % 26);
    CHECK(fread(data, 1, sizeof(data), stdin) == 6000 && data[5999] == 'a' + 69999 % 26 && feof(stdin));
    CHECK(ReadFile(in, data, 1, &count, NULL) && !count);
    return 0;
}

static int input_pipe(void)
{
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    LARGE_INTEGER value;
    char data[8];
    DWORD count = 0, ready = 0;
    CHECK(GetFileType(in) == FILE_TYPE_PIPE);
    for (int i = 0; i < 1000000 && ready < 3; ++i) {
        CHECK(PeekNamedPipe(in, data, 3, &count, &ready, NULL));
        if (ready < 3) Sleep(1);
    }
    CHECK(count == 3 && ready >= 3 && !memcmp(data, "one", 3));
    CHECK(GetFileSizeEx(in, &value) && value.QuadPart >= 3);
    CHECK(ReadFile(in, data, 3, &count, NULL) && count == 3 && !memcmp(data, "one", 3));
    CHECK(FAILS(ReadConsoleA(in, data, 1, &count, NULL), ERROR_INVALID_FUNCTION));
    return 0;
}

/* Read exactly this many bytes: a pipe can return fewer. */
static int take(size_t at, DWORD size)
{
    char data[16];
    DWORD done = 0, count;
    while (done < size && ReadFile(GetStdHandle(STD_INPUT_HANDLE), data + done, size - done, &count, NULL) && count) done += count;
    return done == size && !memcmp(data, text + at, size);
}

static int start(const char *mode)
{
    char command[sizeof(program) + 16];
    STARTUPINFOA startup = {sizeof(startup)};
    PROCESS_INFORMATION process;
    DWORD code = 99;
    sprintf(command, "\"%s\" %s", program, mode);
    if (!CreateProcessA(NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &startup, &process)) return 98;
    if (WaitForSingleObject(process.hProcess, INFINITE) == WAIT_OBJECT_0) GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return (int)code;
}

/* A process and its descendants consume one standard input. */
static int shared(void)
{
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    LARGE_INTEGER zero = {0}, value;
    CHECK(take(0, 4));
    CHECK(start("child") == 0);
    if (GetFileType(in) == FILE_TYPE_DISK) CHECK(SetFilePointerEx(in, zero, &value, FILE_CURRENT) && value.QuadPart == 14);
    CHECK(take(14, 7) && take(21, 12));
    CHECK(start("ended") == 0);
    return 0;
}

int main(int argc, char **argv)
{
    const char *mode = argc > 1 ? argv[1] : "";
    GetModuleFileNameA(NULL, program, MAX_PATH);
    if (!strcmp(mode, "emit") || !strcmp(mode, "letters")) {
        if (_setmode(1, _O_BINARY) < 0) return 2;
        if (mode[0] == 'e') return fputs(text, stdout) < 0;
        for (int i = 0; i < 70000; ++i) if (putchar('a' + i % 26) == EOF) return 2;
        return 0;
    }
    if (!strcmp(mode, "console")) return console_objects();
    if (!strcmp(mode, "file")) return input_file();
    if (!strcmp(mode, "pipe")) return input_pipe();
    if (!strcmp(mode, "share")) return shared();
    if (!strcmp(mode, "child")) {
        CHECK(take(4, 5));
        return start("grandchild");
    }
    if (!strcmp(mode, "grandchild")) {
        CHECK(take(9, 5));
        return 0;
    }
    if (!strcmp(mode, "ended")) {
        DWORD count = 1;
        char byte;
        BOOL read = ReadFile(GetStdHandle(STD_INPUT_HANDLE), &byte, 1, &count, NULL);
        CHECK(!count && (read || GetLastError() == ERROR_BROKEN_PIPE));
        return 0;
    }
    return 3;
}
