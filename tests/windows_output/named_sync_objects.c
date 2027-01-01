/* SPDX-License-Identifier: MIT */
/* Named semaphores, mutexes and events. */
#include <stdio.h>
#include <windows.h>
static void P(const char *t, HANDLE h) {
    printf("%s %d %lu\n", t, h != 0, GetLastError());
    SetLastError(77);
}
int main(void) {
    HANDLE a, b, c, d;
    LONG n;
    DWORD w;
    SetLastError(77);
    setvbuf(stdout, 0, _IONBF, 0);
    a = CreateSemaphoreW(0, 1, 3, L"Gone one");
    P("create", a);
    b = CreateSemaphoreW(0, 2, 5, L"Gone two");
    P("second", b);
    c = CreateSemaphoreW(0, 0, 9, L"Gone one");
    P("again", c);
    c = CreateSemaphoreW(0, 0, 9, L"gone one");
    P("case", c);
    w = ReleaseSemaphore(b, 1, &n);
    printf("prev two %lu %ld\n", w, n);
    c = OpenSemaphoreW(SEMAPHORE_ALL_ACCESS, 0, L"Local\\Gone one");
    P("open", c);
    w = ReleaseSemaphore(c, 2, &n);
    printf("prev one %lu %ld\n", w, n);
    SetLastError(77);
    w = ReleaseSemaphore(a, 1, &n);
    printf("full %lu %lu\n", w, GetLastError());
    SetLastError(77);
    P("open none", OpenSemaphoreA(SEMAPHORE_ALL_ACCESS, 0, "none"));
    P("open null", OpenSemaphoreW(SEMAPHORE_ALL_ACCESS, 0, 0));
    P("open event", OpenEventW(EVENT_ALL_ACCESS, 0, L"Gone one"));
    P("open mutex none", OpenMutexW(MUTEX_ALL_ACCESS, 0, L"mm"));
    P("bad", CreateSemaphoreW(0, 4, 3, 0));
    P("bad max", CreateSemaphoreW(0, 0, 0, 0));
    P("ex", d = CreateSemaphoreExW(0, 2, 3, L"ex", 0, SEMAPHORE_ALL_ACCESS));
    printf("wait %lu %lu %lu\n", WaitForSingleObject(d, 0), WaitForSingleObject(d, 0), WaitForSingleObject(d, 0));
    SetLastError(77);
    P("exA", CreateSemaphoreExA(0, 2, 3, "Gone two", 0, SEMAPHORE_ALL_ACCESS));
    P("mutex", d = CreateMutexExW(0, L"mm", 1, MUTEX_ALL_ACCESS));
    P("open mutex", OpenMutexA(MUTEX_ALL_ACCESS, 0, "mm"));
    printf("rel %d %d\n", ReleaseMutex(d), ReleaseMutex(d));
    SetLastError(77);
    P("mutex flags", CreateMutexExW(0, 0, 2, MUTEX_ALL_ACCESS));
    P("ev", d = CreateEventExW(0, L"ee", 3, EVENT_ALL_ACCESS));
    printf("wait %lu %lu\n", WaitForSingleObject(d, 0), WaitForSingleObject(d, 0));
    P("ev2", d = CreateEventExA(0, 0, 2, EVENT_ALL_ACCESS));
    printf("wait %lu %lu\n", WaitForSingleObject(d, 0), WaitForSingleObject(d, 0));
    SetLastError(77);
    P("ev3", CreateEventExA(0, 0, 4, EVENT_ALL_ACCESS));
    P("ev again", CreateEventExW(0, L"ee", 0, EVENT_ALL_ACCESS));
    return 0;
}
