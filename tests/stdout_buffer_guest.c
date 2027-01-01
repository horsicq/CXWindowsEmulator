/* What a program prints through stdio and through WriteFile, in the order in
 * which a redirected standard output receives it. The expected texts were
 * recorded on Windows 11. */
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static char big[9000];

static void raw(const char *text)
{
    DWORD done;
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, (DWORD)strlen(text), &done, NULL);
}

static void at_exit(void) { printf("bye "); raw("B "); }

static void print(int test)
{
    int i;
    switch (test) {
    case 0: printf("a "); raw("R "); break;
    case 1: printf("a "); raw("R "); fflush(stdout); raw("S "); printf("b "); break;
    case 2: printf("a "); raw("R "); fflush(NULL); raw("S "); break;
    case 3: atexit(at_exit); printf("a "); raw("R "); exit(3);
    case 4: printf("a "); raw("R "); TerminateProcess(GetCurrentProcess(), 4); break;
    case 5: printf("a "); raw("R "); RaiseException(0xe0000001u, 0, 0, NULL); break;
    case 6: printf("a "); fwrite(big, 1, 4999, stdout); raw("R "); printf("b "); raw("S "); break;
    case 7: fputs(big + 4000, stdout); raw("R "); break; /* 4999 characters */
    case 8: printf("%s", big + 4903); raw("R "); printf("b"); raw("S "); break; /* 4096 */
    case 9: fwrite(big, 1, 4096, stdout); raw("R "); break;
    case 10: setvbuf(stdout, NULL, _IONBF, 0); printf("a "); raw("R "); printf("b "); break;
    case 11: setvbuf(stdout, NULL, _IOFBF, 16); printf("0123456789"); raw("R "); printf("abcdefghij"); raw("S "); printf("klm"); raw("T "); break;
    case 12: setvbuf(stdout, NULL, _IOFBF, 65536); fwrite(big, 1, 8999, stdout); raw("R "); break;
    case 13: printf("a "); raw("R "); (void)_write(1, "W ", 2); raw("S "); break;
    case 14: putchar('p'); raw("R "); puts("q"); raw("S "); putwchar(L'w'); raw("T "); wprintf(L"ww "); fputws(L"f ", stdout); raw("U "); break;
    case 15: printf("a\n"); raw("R "); (void)_setmode(1, _O_BINARY); printf("b\n"); raw("S "); break;
    case 16: printf("a "); raw("R "); (void)freopen("NUL", "w", stdout); raw("S "); printf("b "); break;
    case 17: printf("a "); raw("R "); fclose(stdout); break;
    case 18: fprintf(stdout, "a "); fprintf(stderr, "e "); raw("R "); _flushall(); raw("S "); break;
    case 19: setbuf(stdout, NULL); printf("a "); raw("R "); setbuf(stdout, big + 1000); printf("b "); raw("S "); break;
    case 20: printf("a "); raw("R "); _putws(L"ws"); _fputchar('x'); raw("S "); break;
    case 21: {
        const int out = _dup(1), file = _open("stdout_buffer.tmp", _O_CREAT | _O_TRUNC | _O_RDWR, 0600);
        printf("a "); _dup2(file, 1); printf("file "); _dup2(out, 1); printf("b ");
        raw("R "); printf("%ld ", _lseek(file, 0, SEEK_END)); _close(file); _close(out); remove("stdout_buffer.tmp");
        break;
    }
    case 22: for (i = 0; i < 5; ++i) { fputs(big + 7499, stdout); raw("R "); } break; /* 1500 each */
    case 23: setvbuf(stdout, NULL, _IOFBF, 8192); fwrite(big, 1, 8192, stdout); raw("R "); break;
    }
}

static const struct { DWORD code; const char *text; } expected[] = {
    {0, "R a "}, {0, "R a S b "}, {0, "R a S "}, {3, "R B a bye "}, {4, "R "}, {0xe0000001u, "R "},
    {0, "a <x4094>R S <x905>b "}, {0, "<x4096>R <x903>"}, {0, "R <x4096>S b"}, {0, "<x4096>R "}, {0, "a R b "},
    {0, "R 0123456789abcdefS T ghijklm"}, {0, "R <x8999>"}, {0, "R W S a "}, {0, "R S T U pq\r\nwww f "}, {0, "R S a\nb\n"},
    {0, "R a "}, {0, "R a "}, {0, "R a S "}, {0, "a R S b "}, {0, "R S a ws\r\nx"}, {0, "R a file b 0 "},
    {0, "R R <x4096>R R R <x3404>"}, {0, "<x8192>R "}
};

/* A buffer as large as the pipe: nothing may get lost when the pipe is full. */
static int large(void)
{
    SECURITY_ATTRIBUTES inherit = {sizeof(inherit), NULL, TRUE};
    STARTUPINFOA start = {sizeof(start)};
    PROCESS_INFORMATION child;
    HANDLE reader, writer;
    char line[MAX_PATH + 16], data[5000];
    DWORD got, size = 0, i, lines = 0;
    line[0] = '"';
    GetModuleFileNameA(NULL, line + 1, MAX_PATH);
    strcat(line, "\" lines");
    if (!CreatePipe(&reader, &writer, &inherit, 65536)) return 1;
    start.dwFlags = STARTF_USESTDHANDLES;
    start.hStdOutput = writer;
    if (!CreateProcessA(NULL, line, NULL, NULL, TRUE, 0, NULL, NULL, &start, &child)) return 1;
    CloseHandle(writer);
    while (ReadFile(reader, data, sizeof(data), &got, NULL) && got) {
        size += got;
        for (i = 0; i < got; ++i) lines += data[i] == '\n';
    }
    CloseHandle(reader); CloseHandle(child.hProcess); CloseHandle(child.hThread);
    if (size == 228890 && lines == 20000) return 0;
    fprintf(stderr, "large buffer: %lu bytes, %lu lines\n", size, lines);
    return 1;
}

int main(int argc, char **argv)
{
    static char output[20000], shown[20000];
    SECURITY_ATTRIBUTES inherit = {sizeof(inherit), NULL, TRUE};
    int failed = 0;
    unsigned test;
    memset(big, 'x', sizeof(big) - 1);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    if (argc > 1 && !strcmp(argv[1], "stop")) { printf("first\nsecond"); for (;;) test = GetTickCount(); }
    if (argc > 1 && !strcmp(argv[1], "lines")) {
        setvbuf(stdout, NULL, _IOFBF, 65536);
        for (test = 0; test < 20000; ++test) printf("line %u\n", test);
        return 0;
    }
    if (argc > 1) { print(atoi(argv[1])); return 0; }
    failed = large();
    for (test = 0; test < sizeof(expected) / sizeof(*expected); ++test) {
        STARTUPINFOA start = {sizeof(start)};
        PROCESS_INFORMATION child;
        HANDLE reader, writer;
        char self[MAX_PATH], line[MAX_PATH + 16];
        DWORD code = 0, size = 0, got, i, run;
        char *to = shown;
        GetModuleFileNameA(NULL, self, sizeof(self));
        sprintf(line, "\"%s\" %u", self, test);
        if (!CreatePipe(&reader, &writer, &inherit, 65536)) return 100;
        start.dwFlags = STARTF_USESTDHANDLES;
        start.hStdOutput = writer;
        start.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        start.hStdError = GetStdHandle(STD_ERROR_HANDLE);
        if (!CreateProcessA(self, line, NULL, NULL, TRUE, 0, NULL, NULL, &start, &child)) return 101;
        CloseHandle(writer);
        while (size < sizeof(output) - 1 && ReadFile(reader, output + size, sizeof(output) - 1 - size, &got, NULL) && got) size += got;
        WaitForSingleObject(child.hProcess, INFINITE);
        GetExitCodeProcess(child.hProcess, &code);
        for (i = 0; i < size; i += run) {
            for (run = 1; i + run < size && output[i + run] == output[i]; ++run) {}
            if (run >= 10) to += sprintf(to, "<%c%lu>", output[i], run);
            else { memcpy(to, output + i, run); to += run; }
        }
        *to = 0;
        if (code != expected[test].code || strcmp(shown, expected[test].text)) {
            fprintf(stderr, "%u: exit %lx \"%s\", expected %lx \"%s\"\n", test, code, shown, expected[test].code, expected[test].text);
            ++failed;
        }
        CloseHandle(reader); CloseHandle(child.hProcess); CloseHandle(child.hThread);
    }
    return failed;
}
