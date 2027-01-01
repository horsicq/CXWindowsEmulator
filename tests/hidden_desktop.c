/* Runs a program on a desktop of its own, so that its windows stay out of sight,
 * and returns its exit code. */
#include <windows.h>
#include <stdio.h>
#include <wchar.h>

int main(void)
{
    wchar_t name[64], *command = GetCommandLineW();
    STARTUPINFOW startup = {sizeof(startup)};
    PROCESS_INFORMATION child;
    DWORD code = 125;
    HDESK desktop;
    /* The rest of the command line, after this program's name. */
    if (*command == L'"') {
        command = wcschr(command + 1, L'"');
        if (command) ++command;
    } else command = wcschr(command, L' ');
    while (command && *command == L' ') ++command;
    if (!command || !*command) return 125;
    swprintf(name, 64, L"cxtest-%lu", GetCurrentProcessId());
    desktop = CreateDesktopW(name, NULL, NULL, 0, GENERIC_ALL, NULL);
    if (!desktop) return 125;
    startup.lpDesktop = name;
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    if (CreateProcessW(NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &startup, &child)) {
        if (WaitForSingleObject(child.hProcess, 60000) != WAIT_OBJECT_0) TerminateProcess(child.hProcess, 124);
        WaitForSingleObject(child.hProcess, INFINITE);
        GetExitCodeProcess(child.hProcess, &code);
    }
    CloseDesktop(desktop);
    return (int)code;
}
