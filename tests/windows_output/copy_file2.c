/* CopyFile2: the messages to the progress routine, the last error and directories. */
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>
static int stop_at = -1, count, action;
static COPYFILE2_MESSAGE_ACTION CALLBACK cb(const COPYFILE2_MESSAGE *m, PVOID c)
{
    printf(" %d pad%lu ctx%d", m->Type, m->dwPadding, c == (void *)&count);
    if (m->Type == COPYFILE2_CALLBACK_STREAM_STARTED) { char n[300] = ""; DWORD r = GetFileType(m->Info.StreamStarted.hSourceFile); printf(" s%lu r%lu %d%d t%lu %llu %llu", m->Info.StreamStarted.dwStreamNumber, m->Info.StreamStarted.dwReserved, m->Info.StreamStarted.hSourceFile != 0, m->Info.StreamStarted.hDestinationFile != 0, r, m->Info.StreamStarted.uliStreamSize.QuadPart, m->Info.StreamStarted.uliTotalFileSize.QuadPart); (void)n; }
    if (m->Type == COPYFILE2_CALLBACK_CHUNK_STARTED) printf(" s%lu r%lu c%llu z%llu/%llu %llu/%llu", m->Info.ChunkStarted.dwStreamNumber, m->Info.ChunkStarted.dwReserved, m->Info.ChunkStarted.uliChunkNumber.QuadPart, m->Info.ChunkStarted.uliChunkSize.QuadPart, 0ull, m->Info.ChunkStarted.uliStreamSize.QuadPart, m->Info.ChunkStarted.uliTotalFileSize.QuadPart);
    if (m->Type == COPYFILE2_CALLBACK_CHUNK_FINISHED) printf(" s%lu f%lu c%llu z%llu %llu %llu %llu %llu", m->Info.ChunkFinished.dwStreamNumber, m->Info.ChunkFinished.dwFlags, m->Info.ChunkFinished.uliChunkNumber.QuadPart, m->Info.ChunkFinished.uliChunkSize.QuadPart, m->Info.ChunkFinished.uliStreamSize.QuadPart, m->Info.ChunkFinished.uliStreamBytesTransferred.QuadPart, m->Info.ChunkFinished.uliTotalFileSize.QuadPart, m->Info.ChunkFinished.uliTotalBytesTransferred.QuadPart);
    if (m->Type == COPYFILE2_CALLBACK_STREAM_FINISHED) printf(" s%lu r%lu %llu %llu %llu %llu", m->Info.StreamFinished.dwStreamNumber, m->Info.StreamFinished.dwReserved, m->Info.StreamFinished.uliStreamSize.QuadPart, m->Info.StreamFinished.uliStreamBytesTransferred.QuadPart, m->Info.StreamFinished.uliTotalFileSize.QuadPart, m->Info.StreamFinished.uliTotalBytesTransferred.QuadPart);
    if (m->Type == COPYFILE2_CALLBACK_POLL_CONTINUE || m->Type == COPYFILE2_CALLBACK_ERROR) printf(" other");
    puts("");
    return count++ == stop_at ? (COPYFILE2_MESSAGE_ACTION)action : COPYFILE2_PROGRESS_CONTINUE;
}
static void messages(void)
{
    static const DWORD size[] = {0, 3, 70000, 1048576}; /* with more chunks their order depends on the disk */
    int i, k; static char b[1048576];
    printf("size %u %u off %u\n", (unsigned)sizeof(COPYFILE2_EXTENDED_PARAMETERS), (unsigned)sizeof(COPYFILE2_MESSAGE), (unsigned)offsetof(COPYFILE2_MESSAGE, Info));
    for (i = 0; i < 4; ++i) for (k = 0; k < (i == 2 ? 10 : 1); ++k) {
        COPYFILE2_EXTENDED_PARAMETERS p; HRESULT h; FILE *f = fopen("m1.tmp", "wb"); WIN32_FILE_ATTRIBUTE_DATA d; fwrite(b, 1, size[i], f); fclose(f); DeleteFileA("m2.tmp");
        memset(&p, 0, sizeof(p)); p.dwSize = sizeof(p); p.pProgressRoutine = cb; p.pvCallbackContext = &count; count = 0;
        stop_at = k ? (k - 1) % 3 : -1; action = k ? 1 + (k - 1) / 3 : 0;
        printf("%lu stop %d action %d\n", size[i], stop_at, action);
        h = CopyFile2(L"m1.tmp", L"m2.tmp", &p); printf("= %08lx %d\n", h, GetFileAttributesExA("m2.tmp", GetFileExInfoStandard, &d) ? (int)d.nFileSizeLow : -1);
    }
    DeleteFileA("m1.tmp"); DeleteFileA("m2.tmp");
}
static COPYFILE2_MESSAGE_ACTION CALLBACK quiet(const COPYFILE2_MESSAGE *m, PVOID c) { (void)m; (void)c; return COPYFILE2_PROGRESS_CONTINUE; }
static void errors(void)
{
    static const wchar_t *from[] = {L"q1.tmp", L"q1.tmp", L"none.tmp", L"nodir\\x", L"q1.tmp", L"qd.tmp", L"q1.tmp", L"q1.tmp"};
    static const wchar_t *to[] = {L"q2.tmp", L"nodir\\q2.tmp", L"q2.tmp", L"q2.tmp", L"qd.tmp", L"q3.tmp", L"q2.tmp", L"a\\b\\c"};
    int i, r; FILE *f = fopen("q1.tmp", "wb"); fputs("abc", f); fclose(f); CreateDirectoryA("qd.tmp", NULL);
    for (i = 0; i < 8; ++i) for (r = 0; r < 4; ++r) {
        COPYFILE2_EXTENDED_PARAMETERS p = {sizeof(p), 0}; unsigned long h, e;
        if (r == 1) p.pProgressRoutine = quiet;
        if (i == 6) p.dwCopyFlags = COPY_FILE_FAIL_IF_EXISTS;
        SetLastError(77);
        h = r == 2 ? (unsigned long)CopyFileExW(from[i], to[i], NULL, NULL, NULL, p.dwCopyFlags) : r == 3 ? (unsigned long)CopyFileW(from[i], to[i], i == 6) : (unsigned long)CopyFile2(from[i], to[i], &p);
        e = GetLastError(); printf("%d %d %08lx %lu\n", i, r, h, e);
    }
    DeleteFileA("q1.tmp"); DeleteFileA("q2.tmp"); RemoveDirectoryA("qd.tmp");
}
static void directories(void)
{
    static const wchar_t *to[] = {L"qn.tmp", L"qn.tmp", L"no\\dir", L"qd.tmp"};
    int i, v;
    CreateDirectoryA("qd.tmp", NULL);
    fclose(fopen("qd.tmp\\in", "wb"));
    for (v = 0; v < 2; ++v) for (i = 0; i < 4; ++i) {
        COPYFILE2_EXTENDED_PARAMETERS p = {sizeof(p), 0x80 | v};
        unsigned long h, e;
        SetLastError(77); h = (unsigned long)CopyFile2(L"qd.tmp", to[i], &p); e = GetLastError();
        printf("directory %d %d %08lx %lu %d %d\n", v, i, h, e, GetFileAttributesW(to[i]) != ~0u, GetFileAttributesW(L"qn.tmp\\in") != ~0u);
    }
    DeleteFileA("qd.tmp\\in"); RemoveDirectoryA("qd.tmp"); RemoveDirectoryA("qn.tmp");
}
int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    messages(); errors(); directories();
    return 0;
}
