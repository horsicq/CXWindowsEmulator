#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <fcntl.h>
#include <io.h>
#include <wchar.h>

int main(int argc, char **argv)
{
    const char *input = "ab\r\r\ncd\re\nf\r", *expected = "ab\r\ncd\re\nf\r";
    size_t i;
    int wide = argc > 1 && argv[1][0] == 'w';
    if (argc > 2 && argv[2][0] == 's') input = expected = "\r";
    if (argc > 2 && argv[2][0] == 'b') {
        input = "012345678901234567890123456789\r\r\ny";
        expected = "012345678901234567890123456789\r\ny";
    }
    if (argc > 1 && argv[1][0] == 'e') {
        if (_setmode(_fileno(stdout), _O_BINARY) < 0) return 2;
        return fputs(input, stdout) == EOF;
    }
    for (i = 0; expected[i]; ++i) {
        int ch = wide ? (int)getwchar() : getchar();
        if (ch != expected[i]) {
            fprintf(stderr, "byte %u expected %02x got %x\n", (unsigned)i, expected[i], ch);
            return 1;
        }
    }
    return wide ? getwchar() != WEOF : getchar() != EOF;
}
