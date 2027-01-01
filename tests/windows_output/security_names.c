/* SPDX-License-Identifier: MIT */
/* SID and security descriptor text: every alias, every right, every flag and the errors. */
#include <windows.h>
#include <sddl.h>
#include <stdio.h>
#include <string.h>
#pragma comment(lib, "advapi32.lib")
static char *text_of(PSECURITY_DESCRIPTOR d, DWORD what, ULONG *length)
{
    static char copy[8192]; char *text = NULL;
    SetLastError(0);
    if (!ConvertSecurityDescriptorToStringSecurityDescriptorA(d, 1, what, &text, length)) { sprintf(copy, "error %lu", GetLastError()); return copy; }
    lstrcpynA(copy, text, sizeof copy); LocalFree(text); return copy;
}
static void convert(const char *s, DWORD what)
{
    PSECURITY_DESCRIPTOR d = NULL; ULONG size = 0, length = 0;
    SetLastError(0);
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorA(s, 1, &d, &size)) { printf("%s => error %lu\n", s, GetLastError()); return; }
    char *t = text_of(d, what, &length);
    printf("%s => %lu %s (%lu)\n", s, size, t, length); LocalFree(d);
}
static void sid_text(const char *s)
{
    PSID sid = NULL; char *back = NULL;
    SetLastError(0);
    if (!ConvertStringSidToSidA(s, &sid)) { printf("sid [%s] error %lu\n", s, GetLastError()); return; }
    DWORD n = GetLengthSid(sid);
    printf("sid [%s]", s); for (DWORD i = 0; i < n; ++i) printf(" %02x", ((BYTE *)sid)[i]);
    printf(ConvertSidToStringSidA(sid, &back) ? " = %s\n" : " = none\n", back); LocalFree(sid); LocalFree(back);
}
int main(void)
{
    char s[512]; ULONG length; DWORD revision; SECURITY_DESCRIPTOR_CONTROL control;
    SetErrorMode(0x8007);
    printf("aliases\n");
    for (char a = 'A'; a <= 'Z'; ++a) for (char b = 'A'; b <= 'Z'; ++b) {
        PSID sid = NULL; char *t = NULL; char name[3] = {a, b, 0};
        SetLastError(0);
        if (ConvertStringSidToSidA(name, &sid)) {
            ConvertSidToStringSidA(sid, &t);
            /* Accounts of this computer and domain are not comparable. */
            printf("%s %s\n", name, strncmp(t, "S-1-5-21-", 9) ? t : strrchr(t, '-'));
            LocalFree(t); LocalFree(sid);
        } else if (GetLastError() != 1337) printf("%s error %lu\n", name, GetLastError());
    }
    printf("rights\n");
    for (char a = 'A'; a <= 'Z'; ++a) for (char b = 'A'; b <= 'Z'; ++b) {
        PSECURITY_DESCRIPTOR d; PACL acl; BOOL p, q; ACCESS_ALLOWED_ACE *ace;
        for (int m = 0; m < 2; ++m) {
            sprintf(s, m ? "S:(ML;;%c%c;;;LW)" : "D:(A;;%c%c;;;WD)", a, b);
            if (ConvertStringSecurityDescriptorToSecurityDescriptorA(s, 1, &d, NULL)) {
                if (m) GetSecurityDescriptorSacl(d, &p, &acl, &q); else GetSecurityDescriptorDacl(d, &p, &acl, &q);
                GetAce(acl, 0, (void **)&ace); printf("%s %08lx\n", s, ace->Mask); LocalFree(d);
            }
        }
        for (int m = 0; m < 2; ++m) {
            sprintf(s, m ? "S:(AU;%c%c;GA;;;WD)" : "D:(A;%c%c;GA;;;WD)", a, b);
            if (ConvertStringSecurityDescriptorToSecurityDescriptorA(s, 1, &d, NULL)) {
                if (m) GetSecurityDescriptorSacl(d, &p, &acl, &q); else GetSecurityDescriptorDacl(d, &p, &acl, &q);
                GetAce(acl, 0, (void **)&ace); printf("%s %02x\n", s, ace->Header.AceFlags); LocalFree(d);
            }
        }
    }
    printf("masks\n");
    for (int i = 0; i < 32; ++i) { sprintf(s, "D:(A;;0x%x;;;WD)", 1u << i); convert(s, 4); sprintf(s, "S:(ML;;0x%x;;;LW)", 1u << i); convert(s, 16); }
    { static const unsigned masks[] = {0x1f01ff, 0x120089, 0x120116, 0x1200a0, 0xf003f, 0x20019, 0x20006, 0x1201bf, 0x1301bf, 0x1f0000, 0x1ff, 0x1f01fe, 0x1f0003, 0xf01ff, 0x120189, 0x80120089, 0x90000000, 0xf0000000, 0xf00f0000, 0x01000000, 0x02000001, 0x200, 0x3ff, 0x100000, 0x120000, 7, 0x10007, 0x1f003f, 0x1f0fff, 0x20009, 0x12019f};
      for (int i = 0; i < sizeof masks / 4; ++i) { sprintf(s, "D:(A;;%#x;;;WD)", masks[i]); convert(s, 4); sprintf(s, "S:(AU;SA;%#x;;;WD)", masks[i]); convert(s, 8); } }
    printf("flags\n");
    { PSECURITY_DESCRIPTOR d; PACL acl; BOOL p, q; ACE_HEADER *ace;
      ConvertStringSecurityDescriptorToSecurityDescriptorA("D:(A;;GA;;;WD)", 1, &d, NULL); GetSecurityDescriptorDacl(d, &p, &acl, &q); GetAce(acl, 0, (void **)&ace);
      for (int i = 0; i < 256; i = i < 32 ? i + 1 : i * 2) { ace->AceFlags = (BYTE)i; printf("%02x %s\n", i, text_of(d, 4, &length)); }
      ace->AceFlags = 0;
      for (int i = 0; i < 24; ++i) { ace->AceType = (BYTE)i; if (i == 0 || i == 1 || i == 2 || i == 3 || i == 17 || i == 19) printf("type %d %s | %s\n", i, text_of(d, 4, &length), "" ); }
      ace->AceType = 0;
      for (int i = 0; i < 16; ++i) { SetLastError(0); control = 0; revision = 0;
        BOOL ok = SetSecurityDescriptorControl(d, 0x3f00, (SECURITY_DESCRIPTOR_CONTROL)(i << 10)); printf("control %x %d %lu", i, ok, ok ? 0 : GetLastError());
        ok = GetSecurityDescriptorControl(d, &control, &revision); printf(" %d %04x %lu %s\n", ok, control, revision, text_of(d, 0x1f, &length)); }
      *(BYTE *)d = 2; SetLastError(0); control = 0x55; revision = 0x66; { BOOL ok = GetSecurityDescriptorControl(d, &control, &revision); printf("revision 2: %d %lu %x %lx\n", ok, GetLastError(), control, revision); }
      printf("revision 2: %s\n", text_of(d, 4, &length)); *(BYTE *)d = 1;
      LocalFree(d); }
    printf("parts\n");
    for (DWORD i = 0; i < 32; ++i) { char t[32]; PSECURITY_DESCRIPTOR d; ConvertStringSecurityDescriptorToSecurityDescriptorA("O:SYG:BAD:P(A;CI;GR;;;WD)S:AI(AU;SA;GW;;;WD)(ML;;NW;;;ME)", 1, &d, NULL); sprintf(t, "%lx", i); printf("%s %s\n", t, text_of(d, i, &length)); LocalFree(d); }
    { SECURITY_DESCRIPTOR d; BYTE sid[] = {1, 1, 0, 0, 0, 0, 0, 5, 18, 0, 0, 0}; InitializeSecurityDescriptor(&d, 1);
      printf("absolute %s\n", text_of(&d, 0x1f, &length)); SetSecurityDescriptorDacl(&d, TRUE, NULL, FALSE); printf("null dacl %s\n", text_of(&d, 0x1f, &length));
      SetSecurityDescriptorDacl(&d, FALSE, NULL, FALSE); SetSecurityDescriptorOwner(&d, sid, TRUE); printf("owner %s %lu\n", text_of(&d, 0x1f, &length), length);
      SetLastError(0); GetSecurityDescriptorControl(&d, &control, &revision); printf("control %04x\n", control); }
    printf("errors\n");
    { static const char *const list[] = {"O:XX", "O:S-1", "O:S-1-5-32-544G:SY", "O:S-1-5-0x20-544", "O:S-1-0x5-32", "O:BA ", "O: BA", "O:BAx", "O:BADx:", "D:x", "D:(", "D:()", "D:(A)", "D:(A;)", "D:(A;;;;;)", "D:(A;;;;;WD)", "D:(A;;G;;;WD)", "D:(A;;GAG;;;WD)", "D:(A;C;GA;;;WD)", "D:(A;CIO;GA;;;WD)", "D:(A;;GA;;;WD;)", "D:(A;;GA;;;WD;x)", "D:(A;;GA;;;WDx)", "D:(A;;GA;;;wd)", "D:(A;;ga;;;WD)", "D:(A;;GA;x;;WD)", "D:(A;;GA;;x;WD)", "D:(A;CI;GA;;;WD)(", "D:(A;CI;GA;;;WD)()",
        "D:(;;GA;;;WD)", "D:(A;;0x;;;WD)", "D:(A;;0xg;;;WD)", "D:(A;;1x;;;WD)", "D:(A;;-1;;;WD)", "D:(A;;4294967295;;;WD)", "D:(A;;4294967296;;;WD)", "D:(A;;0X10;;;WD)", "D:(A;;0x10GA;;;WD)", "D:(A;;GA0x10;;;WD)", "D:(A;;08;;;WD)", "D:(A;SA;GA;;;WD)", "D:(A;FA;GA;;;WD)", "S:(AU;CI;GA;;;WD)", "S:(ML;CI;NW;;;LW)", "S:(ML;;GA;;;LW)", "S:(ML;;;;;LW)", "S:(ML;;NW;;;SI)", "S:(ML;;NW;;;MP)", "S:NO_ACCESS_CONTROL", "D:PNO_ACCESS_CONTROL", "D:NO_ACCESS_CONTROL(A;;GA;;;WD)", "D:PP", "D:AIAI", "D:A", "D:IO", "D:ARAI", "D:AIP", "D", ":", "D:P:", "O:BA:SY", "G:", "O:G:SY", "O:S:", "(A;;GA;;;WD)", "D:(OA;CI;GA;;;WD)S:(OU;SA;GA;;;WD)", "S:(OU;SA;CR;ab721a53-1e2f-11d0-9819-00aa0040529b;;WD)", "D:(OA;;CR;{ab721a53-1e2f-11d0-9819-00aa0040529b};;WD)", "D:(OA;;CR;AB721A53-1E2F-11D0-9819-00AA0040529B;;WD)", "D:(OA;;CR;ab721a53-1e2f-11d0-9819-00aa0040529;;WD)", "D:(OA;;CR;;x;WD)", "D:(OA;;CR;;;)", "S:(AU;SA;GA;;;)", "D:(AL;;GA;;;WD)", "S:(AL;SA;GA;;;WD)", "D:\t(A;;GA;;;WD)", "D:\n(A;;GA;;;WD)", "D:(A;;GA;;;S-1-5-32-544 )", "D:(A;;GA;;;S-1-5-32-4294967296)", "D:(A;;GA;;;S-1-4294967296-1)", "D:(A;;GA;;;S-1-0x100000000-1)", "D:(A;;GA;;;S-1-5-1-2-3-4-5-6-7-8-9-10-11-12-13-14-15)", "D:(A;;GA;;;S-1-5-1-2-3-4-5-6-7-8-9-10-11-12-13-14-15-16)", "D:(A;;GA;;;S-2-5-1)", "D:(A;;GA;;;s-1-5-32)"};
      for (int i = 0; i < sizeof list / sizeof *list; ++i) convert(list[i], 0x1f); }
    { static const char *const list[] = {"", "S", "S-1", "S-1-5", "S-1-5-", "S-1-5-18", "s-1-5-18", "S-1-5-18 ", " S-1-5-18", "S-1-5-18x", "BA", "ba", "BAx", "XX", "S-1-0x5-18", "S-1-0x10000000000-1", "S-1-4294967295-1", "S-1-4294967296-1", "S-1-281474976710655-1", "S-1-5-0x12", "S-1-5-012", "S-2-5-18", "S-0-5-18", "S-1-5-4294967295", "S-1-5-4294967296", "S-1-5-1-2-3-4-5-6-7-8-9-10-11-12-13-14-15", "S-1-5-1-2-3-4-5-6-7-8-9-10-11-12-13-14-15-16", "S--1-5-18", "S-1--5", "S-1-16-4096", "S-1-5-21-1-2-3-500"};
      for (int i = 0; i < sizeof list / sizeof *list; ++i) sid_text(list[i]); }
    { char *t = NULL; PSID sid = NULL; BYTE bad[] = {1, 16, 0, 0, 0, 0, 0, 5, 18, 0, 0, 0}, rev[] = {2, 1, 0, 0, 0, 0, 0, 5, 18, 0, 0, 0}, none[] = {1, 0, 0, 0, 0, 0, 0, 5}, big[] = {1, 1, 1, 2, 3, 4, 5, 6, 18, 0, 0, 0};
      BYTE *all[] = {bad, rev, none, big, NULL}; BOOL ok;
      for (int i = 0; i < 5; ++i) { SetLastError(0); t = NULL; ok = ConvertSidToStringSidA(all[i], &t); printf("sid %d: %d %lu %s\n", i, ok, GetLastError(), ok ? t : "-"); }
      SetLastError(0); ok = ConvertSidToStringSidA(big, NULL); printf("null out %d %lu\n", ok, GetLastError()); SetLastError(0); ok = ConvertStringSidToSidA(NULL, &sid); printf("null in %d %lu\n", ok, GetLastError()); SetLastError(0); ok = ConvertStringSidToSidA("BA", NULL); printf("null out %d %lu\n", ok, GetLastError());
      PSECURITY_DESCRIPTOR d; ULONG n = 77; SetLastError(0); ok = ConvertStringSecurityDescriptorToSecurityDescriptorA("D:", 2, &d, &n); printf("revision %d %lu %lu\n", ok, GetLastError(), n);
      SetLastError(0); ok = ConvertStringSecurityDescriptorToSecurityDescriptorA(NULL, 1, &d, &n); printf("null text %d %lu %lu\n", ok, GetLastError(), n); SetLastError(0); ok = ConvertStringSecurityDescriptorToSecurityDescriptorA("D:", 1, NULL, &n); printf("null descriptor %d %lu %lu\n", ok, GetLastError(), n);
      SetLastError(0); ok = ConvertSecurityDescriptorToStringSecurityDescriptorA(NULL, 1, 4, &t, &n); printf("null source %d %lu\n", ok, GetLastError()); }
    return 0;
}
