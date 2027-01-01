/* Copyright (c) 2026 hors<horsicq@gmail.com> */
#define _CRT_SECURE_NO_WARNINGS
#include <crtdbg.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#define CHECK(test) do { if (!(test)) { printf("Failed %d: %s (errno %d)\n", __LINE__, #test, errno); return 1; } } while (0)

/* The same program is the command interpreter of the guest. */
static int interpret(const char *text)
{
    char block[256];
    long count = 0;
    size_t got;
    if (!strncmp(text, "exit ", 5)) return atoi(text + 5);
    if (!strncmp(text, "echo ", 5)) return puts(text + 5) < 0;
    if (!strcmp(text, "many")) {
        while (count < 20000) printf("line %ld\n", count++);
        return 4;
    }
    if (!strcmp(text, "count")) {
        while ((got = fread(block, 1, sizeof(block), stdin)) > 0) count += (long)got;
        return count == 200000 ? 5 : 6;
    }
    return 1;
}

static int available(void)
{
    char line[64], expected[64];
    wchar_t wide[16];
    long count = 0;
    int a = 0, b = 0;
    FILE *pipe, *other;
    CHECK(system(NULL) != 0 && system("exit 5") == 5 && system("exit 300") == 300 && system("exit -1") == -1);
    CHECK(_wsystem(L"exit 7") == 7 && system("echo shown") == 0);

    pipe = _popen("echo hi", "r");
    CHECK(pipe && fgets(line, sizeof(line), pipe) && !strcmp(line, "hi\n"));
    CHECK(!fgets(line, sizeof(line), pipe) && feof(pipe) && _pclose(pipe) == 0);
    pipe = _popen("exit 7", "rt");
    CHECK(pipe && _pclose(pipe) == 7);
    pipe = _popen("echo hi", "rb");
    CHECK(pipe && fread(line, 1, sizeof(line), pipe) == 4 && !memcmp(line, "hi\r\n", 4) && _pclose(pipe) == 0);
    pipe = _popen("echo 12 34", "r");
    CHECK(pipe && fscanf(pipe, "%d %d", &a, &b) == 2 && a == 12 && b == 34 && _pclose(pipe) == 0);
    pipe = _wpopen(L"echo wide", L"r");
    CHECK(pipe && fgetws(wide, 16, pipe) && !wcscmp(wide, L"wide\n") && _pclose(pipe) == 0);

    /* More text than a pipe holds, in both directions. */
    pipe = _popen("many", "r");
    CHECK(pipe);
    while (fgets(line, sizeof(line), pipe)) {
        sprintf(expected, "line %ld\n", count++);
        CHECK(!strcmp(line, expected));
    }
    CHECK(count == 20000 && _pclose(pipe) == 4);
    pipe = _popen("count", "w");
    CHECK(pipe);
    for (count = 0; count < 20000; ++count) CHECK(fputs("0123456789", pipe) >= 0);
    CHECK(_pclose(pipe) == 5);

    pipe = _popen("echo one", "r");
    other = _popen("echo two", "r");
    CHECK(pipe && other && fgets(line, sizeof(line), other) && !strcmp(line, "two\n"));
    CHECK(fgets(line, sizeof(line), pipe) && !strcmp(line, "one\n") && _pclose(pipe) == 0 && _pclose(other) == 0);
    return 0;
}

static int invalid_calls;

static void __cdecl invalid(const wchar_t *expression, const wchar_t *function, const wchar_t *file, unsigned line, uintptr_t reserved)
{
    (void)expression; (void)function; (void)file; (void)line; (void)reserved;
    ++invalid_calls;
}

static int missing(void)
{
    CHECK(system(NULL) == 0);
    errno = 0;
    CHECK(system("exit 5") == -1 && errno == ENOENT);
    /* The UCRT closes the descriptor twice. Without a handler Windows ends the program. */
    _set_invalid_parameter_handler(invalid);
#ifdef _DEBUG
    _CrtSetReportMode(_CRT_ASSERT, 0);
#endif
    errno = 0;
    CHECK(_popen("echo hi", "r") == NULL && errno == EBADF && invalid_calls == 1);
    return 0;
}

int main(int argc, char **argv)
{
    char *text = strstr(GetCommandLineA(), " /c ");
    if (text) return interpret(text + 4);
    if (argc == 2 && !strcmp(argv[1], "available") ? available() : missing()) return 1;
    puts("Commands passed");
    return 0;
}
