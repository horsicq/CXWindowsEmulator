#define API __declspec(dllimport)
API void __stdcall ExitProcess(unsigned);
API void *__stdcall GetModuleHandleA(const char *);
API void *__stdcall LoadLibraryA(const char *);
API void *__stdcall GetProcAddress(void *, const char *);
API char *__stdcall GetEnvironmentStrings(void);
API int __stdcall FreeEnvironmentStringsA(char *);
API int __stdcall SetEnvironmentVariableA(const char *, const char *);
API unsigned __stdcall GetEnvironmentVariableA(const char *, char *, unsigned);
API int _initialize_narrow_environment(void);
API char **_get_initial_narrow_environment(void);
API char **_o__get_initial_narrow_environment(void);

typedef char **(__cdecl *getter)(void);
static char startup[512];

/* Compare every entry with the original Win32 block, including both
 * the string terminators and the null pointer after the last entry. */
static int matches_startup(char **env)
{
    const char *p = startup;
    if (!env || !*env) return 0;
    while (*p) {
        const char *s = *env++;
        if (!s || *p == '=') return 0;
        int separator = 0;
        while (*p) {
            if (*p == '=') separator = 1;
            if (*s++ != *p++) return 0;
        }
        if (!separator || *s) return 0;
        ++p;
    }
    return !*env;
}

static int change(const char *key)
{
    char value[2];
    return SetEnvironmentVariableA(key, "x") && GetEnvironmentVariableA(key, value, sizeof(value)) == 1 &&
           value[0] == 'x' && !value[1];
}

static int check(void)
{
    char *block = GetEnvironmentStrings();
    if (!block || !*block) return 1;
    unsigned n = 0;
    do {
        if (n == sizeof(startup)) return 2;
        startup[n] = block[n];
        ++n;
    } while (n < 2 || startup[n - 1] || startup[n - 2]);
    if (!FreeEnvironmentStringsA(block)) return 3;

    /* A snapshot taken on the first CRT call would already be too late. */
    if (!change("PATH") || _initialize_narrow_environment()) return 4;
    char **env = _get_initial_narrow_environment();
    if (!matches_startup(env) || _o__get_initial_narrow_environment() != env) return 5;
    if (!change("CX_ADDED") || !matches_startup(env)) return 6;
    if (_get_initial_narrow_environment() != env || _o__get_initial_narrow_environment() != env || !matches_startup(env)) return 7;

    void *runtime = GetModuleHandleA("api-ms-win-crt-runtime-l1-1-0.dll");
    void *private_crt = GetModuleHandleA("api-ms-win-crt-private-l1-1-0.dll");
    void *host = LoadLibraryA("ucrtbase.dll");
    void *legacy = LoadLibraryA("msvcrt.dll");
    void *older = LoadLibraryA("msvcr100.dll");
    void *kernel = GetModuleHandleA("kernel32.dll");
    if (!runtime || !private_crt || !host || !legacy || !older || !kernel) return 8;
    const char *base = "_get_initial_narrow_environment", *alias = "_o__get_initial_narrow_environment";
    if (GetProcAddress(runtime, base) != (void *)_get_initial_narrow_environment ||
        GetProcAddress(private_crt, alias) != (void *)_o__get_initial_narrow_environment) return 9;
    if (GetProcAddress(runtime, alias) || GetProcAddress(private_crt, base) ||
        GetProcAddress(legacy, base) || GetProcAddress(legacy, alias) ||
        GetProcAddress(older, base) || GetProcAddress(older, alias) ||
        GetProcAddress(kernel, base) || GetProcAddress(kernel, alias)) return 10;
    getter read_initial = (getter)GetProcAddress(host, base);
    getter read_alias = (getter)GetProcAddress(host, alias);
    if (!read_initial || !read_alias || read_initial() != env || read_alias() != env) return 11;
    return 0;
}

void entry(void)
{
    ExitProcess(check());
}
