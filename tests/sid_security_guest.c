#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <sddl.h>

static void fail(unsigned code)
{
    ExitProcess(code);
}

void entry(void)
{
    SID_IDENTIFIER_AUTHORITY nt = SECURITY_NT_AUTHORITY;
    PSID sid = NULL;
    PSECURITY_DESCRIPTOR sd = NULL;
    ULONG sd_size = 0;
    unsigned char *bytes;

    if (!AllocateAndInitializeSid(&nt, 2, 32, 544, 0, 0, 0, 0, 0, 0, &sid) || !sid) fail(1);
    if (GetLengthSid(sid) != 16) fail(2);
    bytes = (unsigned char *)sid;
    if (bytes[0] != 1 || bytes[1] != 2 || bytes[7] != 5) fail(3);
    if (bytes[8] != 32 || bytes[12] != 0x20 || bytes[13] != 2) fail(4);

    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(L"D:(A;;GA;;;WD)", SDDL_REVISION_1, &sd, &sd_size) || !sd) fail(5);
    if (sd_size != 48) fail(6);
    bytes = (unsigned char *)sd;
    if (bytes[0] != 1 || bytes[2] != 4 || bytes[3] != 0x80) fail(7);
    if (*(DWORD *)(bytes + 16) != 20) fail(8);
    if (*(WORD *)(bytes + 20) != 2 || *(WORD *)(bytes + 22) != 28 || *(WORD *)(bytes + 24) != 1) fail(9);
    if (bytes[28] != 0 || bytes[29] != 0 || *(WORD *)(bytes + 30) != 20) fail(10);
    if (bytes[32] != 0 || bytes[33] != 0 || bytes[34] != 0 || bytes[35] != 0x10) fail(11);
    if (bytes[36] != 1 || bytes[37] != 1 || bytes[43] != 1 || bytes[44] != 0 || bytes[45] != 0 || bytes[46] != 0 || bytes[47] != 0) fail(12);
    if (LocalFree(sd) != NULL) fail(13);

    sd = NULL;
    sd_size = 0;
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(L"O:BAG:SYD:AI(D;;GA;;;AU)(A;OICI;FRFW;;;BU)", SDDL_REVISION_1, &sd, &sd_size) || !sd) fail(14);
    bytes = (unsigned char *)sd;
    if (bytes[0] != 1 || bytes[2] != 4 || bytes[3] != 0x84) fail(15);
    if (*(DWORD *)(bytes + 4) == 0 || *(DWORD *)(bytes + 8) == 0 || *(DWORD *)(bytes + 16) != 20) fail(16);
    if (LocalFree(sd) != NULL) fail(17);

    sd = NULL;
    sd_size = 0;
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorA("D:(A;;GA;;;WD)", SDDL_REVISION_1, &sd, &sd_size) || !sd) fail(18);
    if (LocalFree(sd) != NULL) fail(19);
    ExitProcess(0);
}
