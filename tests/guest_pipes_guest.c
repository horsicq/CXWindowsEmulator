#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>

#define PIPE_A "\\\\.\\pipe\\cx-probe"
#define PIPE_W L"\\\\.\\pipe\\cx-probe"

static DWORD WINAPI writer(LPVOID h)
{
    DWORD n;
    Sleep(20);
    if (!WriteFile((HANDLE)h, "ping", 4, &n, NULL) || n != 4) ExitProcess(10);
    CloseHandle((HANDLE)h);
    return 0;
}

static void read_ping(HANDLE h)
{
    char bytes[8];
    DWORD n;
    if (!ReadFile(h, bytes, sizeof(bytes), &n, NULL) || n != 4 || bytes[0] != 'p' || bytes[3] != 'g') ExitProcess(2);
    if (ReadFile(h, bytes, sizeof(bytes), &n, NULL) || n || GetLastError() != ERROR_BROKEN_PIPE) ExitProcess(3);
    CloseHandle(h);
}

static HANDLE child(char *command, HANDLE output)
{
    static char image[MAX_PATH];
    static STARTUPINFOA startup;
    PROCESS_INFORMATION pi;
    startup.cb = sizeof(startup);
    if (output) {
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        startup.hStdOutput = output;
        startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    } else startup.dwFlags = 0;
    if (!GetModuleFileNameA(NULL, image, sizeof(image)) ||
        !CreateProcessA(image, command, NULL, NULL, output != NULL, 0, NULL, NULL, &startup, &pi)) ExitProcess(11);
    CloseHandle(pi.hThread);
    return pi.hProcess;
}

static void join(HANDLE worker)
{
    DWORD exit_code;
    if (WaitForSingleObject(worker, INFINITE) != WAIT_OBJECT_0 || !GetExitCodeProcess(worker, &exit_code) || exit_code)
        ExitProcess(12);
    CloseHandle(worker);
}

void entry(void)
{
    static OVERLAPPED o;
    static SECURITY_ATTRIBUTES security = {sizeof(SECURITY_ATTRIBUTES), NULL, TRUE};
    static char stdout_command[] = "!stdout", named_command[] = "!named";
    HANDLE read, write, thread, server, client, worker;
    DWORD n;
    char data[8];
    const char *args = GetCommandLineA();
    if (*args == '!') {
        if (args[1] == 's') {
            Sleep(20);
            if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), "ping", 4, &n, NULL) || n != 4) ExitProcess(16);
            ExitProcess(0); /* Process teardown closes the inherited writer. */
        }
        client = CreateFileA(PIPE_A, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (client == INVALID_HANDLE_VALUE || !ReadFile(client, data, 4, &n, NULL) || n != 4 || data[0] != 's')
            ExitProcess(13);
        ExitProcess(writer(client));
    }
    if (!CreatePipe(&read, &write, NULL, 0)) ExitProcess(1);
    thread = CreateThread(NULL, 0, writer, write, 0, NULL);
    read_ping(read);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    server = CreateNamedPipeA(PIPE_A, PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED, 0, 1, 100, 100, 0, NULL);
    o.hEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (server == INVALID_HANDLE_VALUE || ConnectNamedPipe(server, &o) || GetLastError() != ERROR_IO_PENDING)
        ExitProcess(4);
    client = CreateFileW(PIPE_W, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (client == INVALID_HANDLE_VALUE || WaitForSingleObject(o.hEvent, 500) != WAIT_OBJECT_0 ||
        !GetOverlappedResult(server, &o, &n, FALSE)) ExitProcess(5);
    if (!WriteFile(server, "ping", 4, &n, NULL) || n != 4) ExitProcess(6);
    CloseHandle(server);
    read_ping(client);
    CloseHandle(o.hEvent);
    if (!CreatePipe(&read, &write, &security, 0) || !SetHandleInformation(read, HANDLE_FLAG_INHERIT, 0)) ExitProcess(7);
    worker = child(stdout_command, write);
    CloseHandle(write);
    read_ping(read);
    join(worker);
    server = CreateNamedPipeW(PIPE_W, PIPE_ACCESS_DUPLEX, 0, 1, 100, 100, 0, NULL);
    if (server == INVALID_HANDLE_VALUE || !WaitNamedPipeA(PIPE_A, 1)) ExitProcess(8);
    worker = child(named_command, NULL);
    if (!ConnectNamedPipe(server, NULL) && GetLastError() != ERROR_PIPE_CONNECTED) ExitProcess(9);
    if (!WriteFile(server, "send", 4, &n, NULL) || n != 4 || !ReadFile(server, data, 4, &n, NULL) ||
        n != 4 || data[0] != 'p' || data[3] != 'g') ExitProcess(14);
    join(worker);
    if (!DisconnectNamedPipe(server)) ExitProcess(15);
    CloseHandle(server);
    ExitProcess(0);
}
