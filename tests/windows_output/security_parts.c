/* SPDX-License-Identifier: MIT */
/* Reading and changing SIDs, lists and descriptors. */
#include <windows.h>
#include <sddl.h>
#include <stdio.h>
#pragma comment(lib, "advapi32.lib")
static void parts(const char *title, PSECURITY_DESCRIPTOR d)
{
    BOOL present = 7, flag = 7; PACL acl = (PACL)(ULONG_PTR)0x1234; PSID sid = (PSID)(ULONG_PTR)0x1234; char *t; SECURITY_DESCRIPTOR_CONTROL control = 0; DWORD revision = 0;
    BOOL ok = GetSecurityDescriptorControl(d, &control, &revision);
    printf("%s: valid %d control %d %04x length %lu", title, IsValidSecurityDescriptor(d), ok, control, (control & 0x8000) ? GetSecurityDescriptorLength(d) : GetSecurityDescriptorLength(d) - (DWORD)sizeof(SECURITY_DESCRIPTOR));
    ok = GetSecurityDescriptorOwner(d, &sid, &flag); t = NULL; if (sid) ConvertSidToStringSidA(sid, &t); printf(" | owner %d %s %d", ok, t ? t : "-", flag);
    sid = NULL; flag = 7; ok = GetSecurityDescriptorGroup(d, &sid, &flag); t = NULL; if (sid) ConvertSidToStringSidA(sid, &t); printf(" | group %d %s %d", ok, t ? t : "-", flag);
    flag = 7; ok = GetSecurityDescriptorDacl(d, &present, &acl, &flag); printf(" | dacl %d %d %s %d", ok, present, acl == (PACL)(ULONG_PTR)0x1234 ? "same" : acl ? "list" : "null", flag);
    if (present && acl) printf(" size %u entries %u revision %u", acl->AclSize, acl->AceCount, acl->AclRevision);
    acl = (PACL)(ULONG_PTR)0x1234; flag = 7; present = 7; ok = GetSecurityDescriptorSacl(d, &present, &acl, &flag); printf(" | sacl %d %d %s %d", ok, present, acl == (PACL)(ULONG_PTR)0x1234 ? "same" : acl ? "list" : "null", flag);
    if (present && acl) printf(" size %u entries %u revision %u", acl->AclSize, acl->AceCount, acl->AclRevision);
    printf("\n");
}
int main(void)
{
    static const char *const list[] = {"", "D:", "O:BAG:SYD:(A;;GA;;;WD)(D;;GR;;;BU)S:(AU;SA;GA;;;WD)", "D:NO_ACCESS_CONTROL", "D:(OA;;CR;ab721a53-1e2f-11d0-9819-00aa0040529b;;WD)"};
    PSECURITY_DESCRIPTOR d; SECURITY_DESCRIPTOR s; BOOL ok; BYTE copy[16]; void *ace; PACL acl; BOOL p, q;
    BYTE sid[] = {1, 2, 0, 0, 0, 0, 0, 5, 32, 0, 0, 0, 0x20, 2, 0, 0}, many[] = {1, 16}, other[] = {2, 1}, zero[] = {1, 0, 0, 0, 0, 0, 0, 5};
    WCHAR *wide = NULL; PSID back = NULL; ULONG n = 0;
    SetErrorMode(0x8007);
    for (int i = 0; i < 5; ++i) { ConvertStringSecurityDescriptorToSecurityDescriptorA(list[i], 1, &d, NULL); parts(list[i], d); }
    InitializeSecurityDescriptor(&s, 1); parts("empty", &s);
    SetSecurityDescriptorOwner(&s, sid, TRUE); SetSecurityDescriptorGroup(&s, sid, FALSE); SetSecurityDescriptorDacl(&s, TRUE, NULL, TRUE); parts("absolute", &s);
    printf("valid %d %d %d %d %d\n", IsValidSid(sid), IsValidSid(many), IsValidSid(other), IsValidSid(zero), IsValidSid(NULL));
    printf("count %d authority %d value %lu %lu\n", *GetSidSubAuthorityCount(sid), GetSidIdentifierAuthority(sid)->Value[5], *GetSidSubAuthority(sid, 0), *GetSidSubAuthority(sid, 1));
    SetLastError(0); ok = CopySid(15, copy, sid); printf("copy %d %lu", ok, ok ? 0 : GetLastError()); ok = CopySid(16, copy, sid); printf(" %d %d\n", ok, EqualSid(copy, sid));
    ConvertStringSecurityDescriptorToSecurityDescriptorA(list[2], 1, &d, NULL); GetSecurityDescriptorDacl(d, &p, &acl, &q);
    for (int i = -1; i < 4; ++i) { SetLastError(0); ace = NULL; ok = GetAce(acl, (DWORD)i, &ace); printf("ace %d: %d %lu %ld\n", i, ok, ok ? 0 : GetLastError(), ok ? (long)((BYTE *)ace - (BYTE *)acl) : -1); }
    static const WORD controls[][2] = {{0x1000, 0x1000}, {0x3f00, 0x0500}, {0x1000, 0x2000}, {0x0004, 0}, {0x8000, 0x8000}, {0x0100, 0}, {0x4000, 0x4000}, {0, 0}, {0x00c0, 0x0080}};
    for (int i = 0; i < 9; ++i) { SECURITY_DESCRIPTOR_CONTROL c = 0; DWORD r; SetLastError(0); ok = SetSecurityDescriptorControl(d, controls[i][0], controls[i][1]); printf("set %04x %04x: %d %lu", controls[i][0], controls[i][1], ok, ok ? 0 : GetLastError()); GetSecurityDescriptorControl(d, &c, &r); printf(" %04x\n", c); }
    ConvertSidToStringSidW(sid, &wide); printf("wide %ls\n", wide); ok = ConvertStringSidToSidW(L"S-1-5-32-544", &back); printf("back %d %d\n", ok, EqualSid(back, sid));
    LocalFree(wide); wide = NULL; ok = ConvertSecurityDescriptorToStringSecurityDescriptorW(d, 1, 0x1f, &wide, &n); printf("text %d %ls %lu\n", ok, wide, n);
    ok = ConvertStringSecurityDescriptorToSecurityDescriptorW(wide, 1, &d, &n); printf("descriptor %d %lu\n", ok, n);
    return 0;
}
