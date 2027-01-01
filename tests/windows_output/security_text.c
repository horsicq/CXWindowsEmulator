/* SPDX-License-Identifier: MIT */
/* Security descriptor text: accepted forms, errors and the text that comes back. */
#include <windows.h>
#include <sddl.h>
#include <stdio.h>
#pragma comment(lib, "advapi32.lib")
static const char *const strings[] = {
    "", "D:", "S:", "O:", "G:", "O:BA", "G:SY", "O:BAG:SY", "G:SYO:BA", "O:BAG:SYD:", "D:P", "D:AI", "D:PAI", "D:AR", "D:PARAI", "D:NO_ACCESS_CONTROL",
    "D:(A;;GA;;;WD)", "D:(D;;GA;;;WD)", "D:(A;;GA;;;WD)(D;;GR;;;BU)", "D:P(A;OICI;FA;;;SY)(A;OICIIO;GA;;;CO)", "D:(A;OICINPIOID;0x1200a9;;;BU)",
    "D:(A;;FR;;;AU)", "D:(A;;FW;;;AU)", "D:(A;;FX;;;AU)", "D:(A;;KA;;;AU)", "D:(A;;KR;;;AU)", "D:(A;;KW;;;AU)", "D:(A;;KX;;;AU)",
    "D:(A;;RCSDWDWO;;;BA)", "D:(A;;CCDCLCSWRPWPDTLOCR;;;BA)", "D:(A;;GRGWGX;;;BA)", "D:(A;;0;;;BA)", "D:(A;;0x0;;;BA)", "D:(A;;0xffffffff;;;BA)", "D:(A;;0x1ffffffff;;;BA)", "D:(A;;2032127;;;BA)", "D:(A;;017;;;BA)",
    "D:(A;;GA;;;S-1-5-32-544)", "D:(A;;GA;;;S-1-1-0)", "D:(A;;GA;;;S-1-5-21-1-2-3-1000)", "D:(A;;GA;;;S-1-5)", "D:(A;;GA;;;S-1)", "D:(A;;GA;;;XX)", "D:(A;;GA;;;)", "D:(A;;GA;;WD)", "D:(A;;GA;;;WD", "D:A;;GA;;;WD)", "D:(A;;GA;;;WD))", "D:(Q;;GA;;;WD)", "D:(A;ZZ;GA;;;WD)", "D:(A;;ZZ;;;WD)", "D:(A;;GA;;;WD)x", "X:", "D:D:", "O:BAO:SY",
    "d:(a;;ga;;;wd)", " D:(A;;GA;;;WD)", "D: (A;;GA;;;WD)", "D:(A; ;GA;;;WD)", "D:( A;;GA;;;WD)", "D:(A;;GA;;; WD)", "D:(A;;GA;;;WD) ", "D:(A;;GA;;;WD) (A;;GR;;;BU)", "D:(A;;GR GW;;;WD)",
    "S:(AU;SAFA;GA;;;WD)", "S:(AU;SA;GA;;;WD)", "S:(AU;;GA;;;WD)", "S:(ML;;NW;;;LW)", "S:(ML;;NWNRNX;;;HI)", "S:(ML;;NW;;;S-1-16-8192)", "S:(ML;;NW;;;WD)", "S:P(AU;FA;GA;;;WD)", "D:(AU;SA;GA;;;WD)", "S:(A;;GA;;;WD)",
    "O:SYG:SYD:P(A;;GA;;;SY)S:(ML;;NW;;;ME)", "S:(ML;;NW;;;ME)D:(A;;GA;;;SY)",
    "D:(OA;;CR;ab721a53-1e2f-11d0-9819-00aa0040529b;;WD)", "D:(OA;;CR;ab721a53-1e2f-11d0-9819-00aa0040529b;bf967aba-0de6-11d0-a285-00aa003049e2;WD)", "D:(OA;;CR;;bf967aba-0de6-11d0-a285-00aa003049e2;WD)", "D:(OA;;CR;;;WD)", "D:(OD;;CR;ab721a53-1e2f-11d0-9819-00aa0040529b;;WD)", "D:(OA;;CR;ab721a53;;WD)", "D:(A;;CR;ab721a53-1e2f-11d0-9819-00aa0040529b;;WD)",
    "D:(A;;GA;;;AC)", "D:(A;;GA;;;S-1-15-2-1)", "D:(A;;GA;;;OW)", "D:(A;;GA;;;IU)(A;;GA;;;SU)(A;;GA;;;NU)(A;;GA;;;LS)(A;;GA;;;NS)(A;;GA;;;AN)(A;;GA;;;RC)(A;;GA;;;WR)(A;;GA;;;PS)(A;;GA;;;CG)(A;;GA;;;ED)", "D:(A;;GA;;;BG)(A;;GA;;;PU)(A;;GA;;;AO)(A;;GA;;;SO)(A;;GA;;;PO)(A;;GA;;;BO)(A;;GA;;;RE)(A;;GA;;;RU)(A;;GA;;;RD)(A;;GA;;;NO)",
    "S:(SP;;;;;S-1-17-1)",
};
int main(void)
{
    SetErrorMode(0x8007);
    for (unsigned i = 0; i < sizeof strings / sizeof *strings; ++i) {
        PSECURITY_DESCRIPTOR d = NULL; ULONG size = 0; char *text = NULL; DWORD revision; SECURITY_DESCRIPTOR_CONTROL control = 0;
        SetLastError(0);
        BOOL ok = ConvertStringSecurityDescriptorToSecurityDescriptorA(strings[i], 1, &d, &size);
        printf("[%s] %d %lu size %lu", strings[i], ok, ok ? 0 : GetLastError(), ok ? size : 0);
        if (ok) {
            unsigned hash = 2166136261u;
            GetSecurityDescriptorControl(d, &control, &revision);
            for (ULONG n = 0; n < size; ++n) hash = (hash ^ ((unsigned char *)d)[n]) * 16777619u;
            printf(" control %04x hash %08x", control, hash);
            SetLastError(0);
            ok = ConvertSecurityDescriptorToStringSecurityDescriptorA(d, 1, 0x17, &text, NULL);
            printf(" -> %d %lu %s", ok, ok ? 0 : GetLastError(), ok ? text : "-");
        }
        printf("\n"); fflush(stdout);
    }
    return 0;
}
