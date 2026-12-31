#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <io.h>
#include <wchar.h>
#include <windows.h>

int main(int argc, char **argv)
{
    const char *input = "ab\r\r\ncd\re\nf\r", *expected = "ab\r\ncd\re\nf\r";
    size_t i;
    int wide = argc > 1 && argv[1][0] == 'w';
    char block[336], translated[335];
    if (argc > 1 && (argv[1][0] == 'f' || argv[1][0] == 'p' || argv[1][0] == 'd' || argv[1][0] == 'c')) {
        HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
        DWORD m, type = argv[1][0] == 'f' ? FILE_TYPE_DISK : argv[1][0] == 'p' ? FILE_TYPE_PIPE : FILE_TYPE_CHAR;
        if (GetFileType(h) != type) return 6;
        if (!!GetConsoleMode(h, &m) != (argv[1][0] == 'c')) return 7;
        if (_isatty(0) != (type == FILE_TYPE_CHAR ? 64 : 0)) return 8;
        return 0;
    }
    if (argc > 2 && argv[2][0] == 'e') {
        input = "one\r\n\x1a";
        expected = "one\n";
    }
    if (argc > 2 && argv[2][0] == 'r') {
        /* File lookahead backs up one byte inside a full queue of CRs. */
        memset(block, 'x', 30);
        memset(block + 30, '\r', 35);
        memcpy(block + 65, "\ny", 3);
        memcpy(translated, block, 64);
        memcpy(translated + 64, "\ny", 3);
        input = block;
        expected = translated;
    }
    if (argc > 2 && argv[2][0] == 'l') {
        /* Repeated CR lookahead leaves the final CRLF at a queue boundary. */
        static const int cr[] = {31,59,61,92,122,152,182,212,242,272,300,302,331,333};
        memset(block, 'x', sizeof(block) - 1);
        block[335] = 0;
        for (i = 0; i < sizeof(cr) / sizeof(cr[0]); ++i) block[cr[i]] = '\r';
        block[332] = '\n';
        memcpy(translated, block, 331);
        memcpy(translated + 331, block + 332, 4);
        input = block;
        expected = translated;
    }
    if (argc > 2 && argv[2][0] == 'z') {
        static const unsigned char bytes[] = {0, 0x61, 0, 0x62, 13, 0, 10, 13, 10, 0};
        static const unsigned char text[] = {0, 0x61, 0, 0x62, 13, 0, 10, 10, 0};
        if (argv[1][0] == 'e') {
            if (_setmode(_fileno(stdout), _O_BINARY) < 0) return 2;
            return fwrite(bytes, 1, sizeof(bytes), stdout) != sizeof(bytes);
        }
        if (argv[1][0] == 'r') {
            unsigned char data[64];
            DWORD n;
            if (!ReadFile(GetStdHandle(STD_INPUT_HANDLE), data, sizeof(data), &n, NULL)) return 3;
            return n != sizeof(bytes) || memcmp(data, bytes, sizeof(bytes));
        }
        int binary = argv[1][0] == 'b';
        if (binary && _setmode(_fileno(stdin), _O_BINARY) < 0) return 4;
        for (i = 0; i < (binary ? sizeof(bytes) : sizeof(text)); ++i)
            if (getchar() != (binary ? bytes[i] : text[i])) return 5;
        return getchar() != EOF;
    }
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
