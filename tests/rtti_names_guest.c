#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef const char *(__cdecl *type_name_fn)(void *, void *);
static SLIST_HEADER root;

/* The MSVC type_info data starts with a writable name cache. */
static struct {
    const char *cache;
    char raw[64];
    const char *expected;
} cases[] = {
    /* using F = int (*)(int); using P = F (*)(F, char *); */
    {NULL, ".P6AP6AHH@ZP6AHH@ZPAD@Z", "int (__cdecl*(__cdecl*)(int (__cdecl*)(int),char *))(int)"},
    {NULL, ".P6AP6AHH@ZP6AHH@ZPEAD@Z", "int (__cdecl*(__cdecl*)(int (__cdecl*)(int),char * __ptr64))(int)"},
    {NULL, ".?AU?$V@$1?gi@@3HA@@", "struct V<&int gi>"},
    {NULL, ".?AU?$V@$1?value@ns@@3HB@@", "struct V<&int const ns::value>"},
    {NULL, ".P6AHH@Z", "int (__cdecl*)(int)"},
    {NULL, ".?AU?$V@$1?gi@@3H@@", "?AU?$V@$1?gi@@3H@@"}
};

static int same(const char *a, const char *b)
{
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

void entry(void)
{
    for (unsigned debug = 0; debug < 2; ++debug) {
        HMODULE crt = LoadLibraryA(debug ? "vcruntime140d.dll" : "vcruntime140.dll");
        type_name_fn name = (type_name_fn)GetProcAddress(crt, "__std_type_info_name");
        if (!name) ExitProcess(1 + debug);
        for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
            cases[i].cache = NULL;
            const char *result = name(&cases[i], &root);
            if (!result || !same(result, cases[i].expected)) ExitProcess(10 + 20 * debug + i);
            if (name(&cases[i], &root) != result) ExitProcess(60 + 20 * debug + i);
        }
    }
    ExitProcess(0);
}
