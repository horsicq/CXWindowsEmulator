/* The code section allows execution only. Windows runs such a program and reads
 * the section as well. */
#include <windows.h>

int main(void)
{
    MEMORY_BASIC_INFORMATION info;
    volatile const unsigned char *code = (const unsigned char *)(ULONG_PTR)main;
    if (!VirtualQuery((const void *)code, &info, sizeof(info)) || info.Protect != PAGE_EXECUTE) return 1;
    return code[0] == 0 && code[1] == 0;
}
