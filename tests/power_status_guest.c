#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void entry(void)
{
    struct {
        DWORD before;
        SYSTEM_POWER_STATUS status;
        DWORD after;
    } test;
    SYSTEM_POWER_STATUS *s = &test.status;
    for (unsigned i = 0; i < 2; ++i) {
        volatile BYTE *p = (volatile BYTE *)&test;
        for (unsigned j = 0; j < sizeof(test); ++j) p[j] = 0xee;
        if (!GetSystemPowerStatus(s) || s->ACLineStatus != 1 || s->BatteryFlag != 128) ExitProcess(1);
        if (s->BatteryLifePercent != 255 || s->SystemStatusFlag != 0 ||
            s->BatteryLifeTime != 0xffffffffu || s->BatteryFullLifeTime != 0xffffffffu) ExitProcess(2);
        if (test.before != 0xeeeeeeeeu || test.after != 0xeeeeeeeeu) ExitProcess(3);
    }
    if (GetSystemPowerStatus(NULL)) ExitProcess(4);
    ExitProcess(0);
}
