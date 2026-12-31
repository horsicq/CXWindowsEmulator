#define API __declspec(dllimport)
API void __stdcall ExitProcess(unsigned);
API int __stdcall CreateDirectoryA(const char *, void *);
API void *__stdcall CreateFileA(const char *, unsigned, unsigned, void *, unsigned, unsigned, void *);
API int __stdcall WriteFile(void *, const void *, unsigned, unsigned *, void *);
API int __stdcall CloseHandle(void *);

void entry(void)
{
    static const char text[] = "Hello from the guest!";
    unsigned written;
    if (!CreateDirectoryA("C:/payload", 0)) ExitProcess(1);
    void *file = CreateFileA("C:/payload/hello.txt", 0x40000000u, 0, 0, 1, 0, 0);
    if (file == (void *)-1) ExitProcess(2);
    if (!WriteFile(file, text, sizeof(text) - 1, &written, 0) || written != sizeof(text) - 1) ExitProcess(3);
    if (!CloseHandle(file)) ExitProcess(4);
    ExitProcess(0);
}
