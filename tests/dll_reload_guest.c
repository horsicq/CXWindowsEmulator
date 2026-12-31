#include <stdio.h>
#include <windows.h>

typedef int (*value_fn)(void);

static int cycle(const char *path, int expected)
{
    HMODULE h = LoadLibraryA(path);
    value_fn fn;
    if (!h) {
        printf("load %s failed %lu\n", path, (unsigned long)GetLastError());
        return 1;
    }
    fn = (value_fn)GetProcAddress(h, "value");
    if (!fn || fn() != expected) {
        printf("call %s failed\n", path);
        FreeLibrary(h);
        return 2;
    }
    if (!FreeLibrary(h)) {
        printf("free %s failed %lu\n", path, (unsigned long)GetLastError());
        return 3;
    }
    return 0;
}

int main(int argc, char **argv)
{
    int i, rc;
    if (argc < 4) return 99;
    for (i = 0; i < 10; ++i) {
        if ((rc = cycle(argv[1], 7)) != 0) return rc;
    }
    for (i = 0; i < 10; ++i) {
        if ((rc = cycle(argv[2], 11)) != 0) return 10 + rc;
    }
    for (i = 0; i < 5; ++i) {
        if ((rc = cycle(argv[1], 7)) != 0) return 20 + rc;
        if ((rc = cycle(argv[2], 11)) != 0) return 30 + rc;
    }
    for (i = 0; i < 5; ++i) {
        if ((rc = cycle(argv[3], 7)) != 0) return 40 + rc;
    }
    printf("OK\n");
    return 0;
}
