/* SPDX-License-Identifier: MIT */
/* The read buffer of the C library, pipes between threads, the identity of
 * files and the messages of CopyFile2. Passes on Windows 11 too. */
#define _WIN32_WINNT 0x0a00
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s, error %lu\n", __LINE__, #x, GetLastError()); return 1; } } while (0)

static char data[20000];
static WCHAR one[60], two[60];

static long position(FILE *file)
{
    return _lseek(_fileno(file), 0, SEEK_CUR);
}

static int read_buffer(void)
{
    static char text[20000];
    FILE *file = _wfopen(one, L"wb");
    CHECK(file && fwrite(data, 1, sizeof(data), file) == sizeof(data) && !fclose(file));
    file = _wfopen(one, L"rb");
    CHECK(file && fgetc(file) == data[0] && position(file) == 4096 && ftell(file) == 1);
    CHECK(fread(text, 1, 5000, file) == 5000 && !memcmp(text, data + 1, 5000) && ftell(file) == 5001 && position(file) == 8192);
    CHECK(!fclose(file));
    file = _wfopen(one, L"rb");
    CHECK(file && !setvbuf(file, NULL, _IOFBF, 8192) && fgetc(file) == data[0] && position(file) == 8192 && !fclose(file));
    file = _wfopen(one, L"rb");
    CHECK(file && !setvbuf(file, NULL, _IONBF, 0) && fgetc(file) == data[0] && position(file) == 2 && !fclose(file));
    /* The descriptor moves, but the library still has its block. */
    file = _wfopen(one, L"rb");
    CHECK(file && fgetc(file) == data[0] && _lseek(_fileno(file), 100, SEEK_SET) == 100 && fgetc(file) == data[1] && !fclose(file));
    file = _wfopen(one, L"r+b");
    CHECK(file && fgetc(file) == data[0] && !fseek(file, 0, SEEK_CUR) && fputc('Z', file) == 'Z' && !fclose(file));
    file = _wfopen(one, L"rb");
    CHECK(file && fread(text, 1, 3, file) == 3 && text[0] == data[0] && text[1] == 'Z' && text[2] == data[2] && !fclose(file));
    return 0;
}

static HANDLE reader, writer;

static DWORD WINAPI read_one(void *unused)
{
    char byte;
    DWORD count = 0;
    (void)unused;
    return ReadFile(reader, &byte, 1, &count, NULL) ? count : 99;
}

static DWORD WINAPI write_much(void *unused)
{
    static char block[300000];
    DWORD count = 0;
    (void)unused;
    memset(block, 'w', sizeof(block));
    WriteFile(writer, block, sizeof(block), &count, NULL);
    CloseHandle(writer);
    return count;
}

static int pipes(void)
{
    char part[1000];
    DWORD count, total = 0, code;
    HANDLE thread;
    CHECK(CreatePipe(&reader, &writer, NULL, 0));
    thread = CreateThread(NULL, 0, read_one, NULL, 0, NULL);
    CHECK(thread);
    Sleep(100);
    /* Another thread reads the pipe: its handle is busy. */
    CHECK(WaitForSingleObject(reader, 30) == WAIT_TIMEOUT);
    CHECK(WriteFile(writer, "a", 1, &count, NULL) && WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0);
    CHECK(WaitForSingleObject(reader, 30) == WAIT_OBJECT_0 && GetExitCodeThread(thread, &code) && code == 1);
    CHECK(CloseHandle(thread) && CloseHandle(reader));
    CHECK(!WriteFile(writer, "a", 1, &count, NULL) && GetLastError() == ERROR_NO_DATA && CloseHandle(writer));
    /* A write that is larger than the pipe waits until all of it is read. */
    CHECK(CreatePipe(&reader, &writer, NULL, 0));
    thread = CreateThread(NULL, 0, write_much, NULL, 0, NULL);
    CHECK(thread);
    while (ReadFile(reader, part, sizeof(part), &count, NULL) && count) total += count;
    CHECK(GetLastError() == ERROR_BROKEN_PIPE && total == 300000);
    CHECK(WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0 && GetExitCodeThread(thread, &code) && code == 300000);
    return !CloseHandle(thread) || !CloseHandle(reader);
}

static int identity(void)
{
    BY_HANDLE_FILE_INFORMATION a, b, c;
    FILETIME time = {0};
    WCHAR folder[MAX_PATH];
    HANDLE first = CreateFileW(one, GENERIC_READ, 7, NULL, OPEN_EXISTING, 0, NULL);
    HANDLE again = CreateFileW(one, GENERIC_READ, 7, NULL, OPEN_EXISTING, 0, NULL);
    HANDLE other = CreateFileW(two, GENERIC_WRITE, 7, NULL, CREATE_ALWAYS, 0, NULL);
    CHECK(GetFileInformationByHandle(first, &a) && GetFileInformationByHandle(again, &b) && GetFileInformationByHandle(other, &c));
    CHECK(a.nFileIndexLow == b.nFileIndexLow && a.nFileIndexHigh == b.nFileIndexHigh && a.dwVolumeSerialNumber == c.dwVolumeSerialNumber);
    CHECK(a.nFileIndexLow != c.nFileIndexLow || a.nFileIndexHigh != c.nFileIndexHigh);
    CHECK(a.nNumberOfLinks == 1 && a.nFileSizeLow == sizeof(data) && !c.nFileSizeLow);
    CHECK(CloseHandle(first) && CloseHandle(again) && CloseHandle(other));
    CHECK(GetCurrentDirectoryW(MAX_PATH, folder));
    first = CreateFileW(folder, 0, 7, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    CHECK(first != INVALID_HANDLE_VALUE && GetFileTime(first, &time, NULL, NULL) && time.dwHighDateTime);
    CHECK(GetFileInformationByHandle(first, &a) && (a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY));
    CHECK(!CompareFileTime(&a.ftCreationTime, &time));
    return !CloseHandle(first);
}

static char messages[200];
static COPYFILE2_MESSAGE failure;

static COPYFILE2_MESSAGE_ACTION CALLBACK progress(const COPYFILE2_MESSAGE *message, PVOID action)
{
    const size_t length = strlen(messages);
    if (length + 1 < sizeof(messages)) messages[length] = (char)('0' + message->Type);
    if (message->Type != COPYFILE2_CALLBACK_ERROR) return COPYFILE2_PROGRESS_CONTINUE;
    failure = *message;
    return (COPYFILE2_MESSAGE_ACTION)(INT_PTR)action;
}

static HRESULT copy(DWORD flags, int action)
{
    COPYFILE2_EXTENDED_PARAMETERS parameters = {sizeof(parameters)};
    parameters.dwCopyFlags = flags;
    parameters.pProgressRoutine = progress;
    parameters.pvCallbackContext = (void *)(INT_PTR)action;
    memset(messages, 0, sizeof(messages));
    memset(&failure, 0, sizeof(failure));
    return CopyFile2(one, two, &parameters);
}

static int copies(void)
{
    const ULONGLONG size = 2621440;
    const HRESULT locked = HRESULT_FROM_WIN32(ERROR_LOCK_VIOLATION), exists = HRESULT_FROM_WIN32(ERROR_FILE_EXISTS);
    DWORD count;
    HANDLE file = CreateFileW(one, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CREATE_ALWAYS, 0, NULL);
    CHECK(file != INVALID_HANDLE_VALUE);
    for (ULONGLONG i = 0; i < size; i += 16384) CHECK(WriteFile(file, data, 16384, &count, NULL));
    /* The source may be open for writing; three chunks are under way at once. */
    CHECK(copy(0, COPYFILE2_PROGRESS_CONTINUE) == S_OK && !strcmp(messages, "31112224"));
    CHECK(copy(COPY_FILE_FAIL_IF_EXISTS, COPYFILE2_PROGRESS_CONTINUE) == exists && !strcmp(messages, "6"));
    CHECK(failure.Info.Error.CopyPhase == COPYFILE2_PHASE_PREPARE_DEST && failure.Info.Error.hrFailure == exists);
    CHECK(failure.Info.Error.uliTotalFileSize.QuadPart == size && !failure.Info.Error.uliTotalBytesTransferred.QuadPart);
    CHECK(LockFile(file, 1500000, 0, 10, 0));
    CHECK(copy(0, COPYFILE2_PROGRESS_CONTINUE) == locked && !strcmp(messages, "3111246"));
    CHECK(failure.Info.Error.CopyPhase == COPYFILE2_PHASE_WRITE_DESTINATION);
    CHECK(failure.Info.Error.hrFailure == locked && failure.Info.Error.uliChunkNumber.QuadPart == 1);
    CHECK(failure.Info.Error.uliStreamBytesTransferred.QuadPart == 1048576 && GetFileAttributesW(two) == INVALID_FILE_ATTRIBUTES);
    CHECK(copy(0, COPYFILE2_PROGRESS_CANCEL) == HRESULT_FROM_WIN32(ERROR_REQUEST_ABORTED));
    CHECK(!CopyFileW(one, two, FALSE) && GetFileAttributesW(two) == INVALID_FILE_ATTRIBUTES);
    CHECK(CloseHandle(file) && DeleteFileW(one));
    CHECK(copy(0, COPYFILE2_PROGRESS_CONTINUE) == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) && !strcmp(messages, "6"));
    CHECK(failure.Info.Error.CopyPhase == COPYFILE2_PHASE_PREPARE_SOURCE && !failure.Info.Error.uliTotalFileSize.QuadPart);
    return 0;
}

static int standard_input(void)
{
    /* The pipe shows more than the emulator takes from its keyboard at once.
     * Sleep takes no real time there: the writer may need many rounds. */
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    static char seen[20000];
    DWORD shown = 0, available = 0, count, total = 0;
    for (int i = 0; i < 200000 && available < 5000; ++i) {
        Sleep(20);
        CHECK(PeekNamedPipe(in, seen, 5000, &shown, &available, NULL));
    }
    CHECK(shown == 5000 && available >= 5000 && !memcmp(seen, data, 5000));
    while (ReadFile(in, seen, 3000, &count, NULL) && count) {
        CHECK(!memcmp(seen, data + total, count));
        total += count;
    }
    CHECK(GetLastError() == ERROR_BROKEN_PIPE && total == 10000);
    return 0;
}

int main(int argc, char **argv)
{
    int result;
    SetErrorMode(0x8007);
    for (int i = 0; i < (int)sizeof(data); ++i) data[i] = (char)('a' + i % 26);
    if (argc > 1 && !strcmp(argv[1], "emit")) return fwrite(data, 1, 10000, stdout) != 10000;
    if (argc > 1 && !strcmp(argv[1], "stdin")) return standard_input();
    if (argc > 1 && !strcmp(argv[1], "conin")) {
        FILE *file = fopen("CONIN$", "r");
        char byte;
        if (!file || fread(&byte, 1, 1, file) != 1) return 3;
        return 4;
    }
    swprintf(one, 60, L"file_streams_%lu_1.tmp", GetCurrentProcessId());
    swprintf(two, 60, L"file_streams_%lu_2.tmp", GetCurrentProcessId());
    result = read_buffer() ? 1 : pipes() ? 2 : identity() ? 3 : copies() ? 4 : 0;
    DeleteFileW(one);
    DeleteFileW(two);
    return result;
}
