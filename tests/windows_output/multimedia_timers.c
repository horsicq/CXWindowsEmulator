/* SPDX-License-Identifier: MIT */
/* timeSetEvent, timeKillEvent and timeGetDevCaps, and a window text longer than 255 characters. */
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <string.h>
#pragma comment(lib, "winmm.lib")

static volatile LONG calls;
static HANDLE done;
static UINT seen, message, killed;
static DWORD_PTR values[3];
static DWORD thread;

static void CALLBACK once(UINT id, UINT m, DWORD_PTR user, DWORD_PTR one, DWORD_PTR two)
{
    seen = id;
    message = m;
    values[0] = user;
    values[1] = one;
    values[2] = two;
    thread = GetCurrentThreadId();
    InterlockedIncrement(&calls);
    SetEvent(done);
}

static void CALLBACK three(UINT id, UINT m, DWORD_PTR user, DWORD_PTR one, DWORD_PTR two)
{
    (void)m; (void)user; (void)one; (void)two;
    if (InterlockedIncrement(&calls) != 3) return;
    killed = timeKillEvent(id);
    SetEvent(done);
}

static void failing(const char *name, UINT delay, LPTIMECALLBACK procedure)
{
    SetLastError(77);
    const UINT id = timeSetEvent(delay, 0, procedure, 0, TIME_ONESHOT);
    printf("%s %d error %lu\n", name, id != 0, GetLastError());
}

int main(void)
{
    TIMECAPS caps = {0};
    char text[1000], read[256];
    UINT id, other;
    DWORD wait;
    done = CreateEventA(NULL, FALSE, FALSE, NULL);
    id = timeGetDevCaps(&caps, sizeof(caps));
    printf("caps %u: %u %u\n", id, caps.wPeriodMin, caps.wPeriodMax);
    printf("caps null %u\n", timeGetDevCaps(NULL, 8));
    printf("caps short %u\n", timeGetDevCaps(&caps, 4));
    id = timeSetEvent(20, 0, once, 0x1234, TIME_ONESHOT);
    wait = WaitForSingleObject(done, 5000);
    printf("once %d wait %lu same %d message %u values %x %x %x other thread %d\n", id != 0, wait, id == seen, message,
           (unsigned)values[0], (unsigned)values[1], (unsigned)values[2], thread != GetCurrentThreadId());
    Sleep(50);
    printf("kill finished %u\n", timeKillEvent(id));
    printf("kill zero %u\n", timeKillEvent(0));
    printf("kill unknown %u\n", timeKillEvent(0x7777));
    calls = 0;
    id = timeSetEvent(10, 1, three, 0, TIME_PERIODIC);
    wait = WaitForSingleObject(done, 5000);
    Sleep(60);
    printf("periodic %d wait %lu killed %u calls %ld\n", id != 0, wait, killed, calls);
    calls = 0;
    id = timeSetEvent(200, 1, once, 0, TIME_ONESHOT);
    printf("kill waiting %u\n", timeKillEvent(id));
    Sleep(300);
    printf("calls %ld\n", calls);
    HANDLE event = CreateEventA(NULL, FALSE, FALSE, NULL);
    id = timeSetEvent(10, 0, (LPTIMECALLBACK)event, 0, TIME_PERIODIC | TIME_CALLBACK_EVENT_SET);
    for (int i = 0; i < 3; ++i) printf("event %lu\n", WaitForSingleObject(event, 5000));
    printf("kill event %u\n", timeKillEvent(id));
    failing("no delay", 0, once);
    failing("long delay", 1000001, once);
    failing("no procedure", 10, NULL);
    id = timeSetEvent(5000, 0, once, 0, TIME_ONESHOT);
    other = timeSetEvent(5000, 0, once, 0, TIME_ONESHOT | TIME_KILL_SYNCHRONOUS);
    printf("two timers %d\n", id != other);
    printf("kill %u\n", timeKillEvent(id));
    printf("kill %u\n", timeKillEvent(other));
    printf("kill again %u\n", timeKillEvent(other));

    memset(text, 'a', sizeof(text));
    text[sizeof(text) - 1] = 0;
    HWND window = CreateWindowExA(0, "STATIC", text, WS_OVERLAPPED, 0, 0, 100, 100, NULL, NULL, NULL, NULL);
    printf("long text %d start %d\n", window != NULL, GetWindowTextA(window, read, 200) == 199 && !memcmp(text, read, 199));
    return 0;
}
