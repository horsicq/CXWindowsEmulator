#define API __declspec(dllimport)
typedef unsigned short lang_id;
typedef lang_id (__stdcall *set_language)(lang_id);
API void __stdcall ExitProcess(unsigned);
API void *__stdcall LoadLibraryA(const char *);
API void *__stdcall GetProcAddress(void *, const char *);
API unsigned __stdcall GetLastError(void);
API lang_id __stdcall GetUserDefaultUILanguage(void);
API lang_id __stdcall GetSystemDefaultUILanguage(void);
API lang_id __stdcall GetThreadUILanguage(void);
API lang_id __stdcall SetThreadUILanguage(lang_id);

static int check_language(set_language select_language)
{
    /* The emulator has one console language. A failed request must not change it. */
    enum { en_us = 0x0409 };
    for (unsigned i = 0; i < 32; ++i) {
        if (select_language(i & 1 ? en_us : 0) != en_us) return 1;
        if (GetThreadUILanguage() != en_us) return 2;
    }
    if (select_language(0xffff) != 0 || GetLastError() != 87) return 3;
    if (GetThreadUILanguage() != en_us) return 4;
    return 0;
}

void entry(void)
{
    lang_id user = GetUserDefaultUILanguage();
    lang_id system = GetSystemDefaultUILanguage();
    int status = check_language(SetThreadUILanguage);
    if (status) ExitProcess(status);

    void *api = LoadLibraryA("api-ms-win-core-localization-l1-2-0.dll");
    if (!api) ExitProcess(5);
    set_language select_language = (set_language)GetProcAddress(api, "SetThreadUILanguage");
    if (!select_language || check_language(select_language)) ExitProcess(6);
    if (GetProcAddress(api, "setthreaduilanguage")) ExitProcess(7);
    if (user != GetUserDefaultUILanguage() || system != GetSystemDefaultUILanguage()) ExitProcess(8);
    ExitProcess(0);
}
