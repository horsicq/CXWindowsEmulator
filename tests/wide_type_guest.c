#include <wctype.h>

int main(void)
{
    /* Classification returns the matching bits, including combined masks. */
    if (iswctype(L'A', _ALPHA) != 0x101 || iswctype(0x0436, _ALPHA) != 0x102 ||
        iswctype(0x4e2d, _ALPHA) != 0x100 || iswctype(0x0436, _DIGIT)) return 1;
    if (iswdigit(0x0660) != _DIGIT || iswspace(0x2003) != _SPACE ||
        !iswalpha(0x4e2d) || iswalpha(0x2003)) return 2;
    if (iswctype(L'\t', _BLANK) || !iswblank(L'\t') || iswblank(0xa0) || !iswspace(0xa0)) return 3;
    if (iswctype(WEOF, 0xffff) || iswctype(0xffff, _ALPHA)) return 4;
    return 0;
}
