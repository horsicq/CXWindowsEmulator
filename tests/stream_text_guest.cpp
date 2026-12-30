/* Copyright (c) 2026 hors<horsicq@gmail.com> */
#include <fcntl.h>
#include <io.h>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <string>

static void write_lines(std::ostream &out)
{
    out << "a\n" << std::string("s\n") << 12 << '\n' << std::setw(3) << 7 << std::endl;
    out.put('\n');
    out.write("w\n", 2);
    out.rdbuf()->sputc('\n');
    out << std::setfill('\n') << std::setw(2) << 5 << std::setfill(' ') << std::flush;
}

int main(int argc, char **argv)
{
    /* The error streams use the same text when an argument is given. */
    const int error = argc > 1;
    std::ostream &out = error ? std::cerr : std::cout;
    std::FILE *file = error ? stderr : stdout;
    write_lines(out);
    std::fputs("c\n", file);
    if (error) std::clog << "l\n" << std::flush;
    (error ? std::wcerr : std::wcout) << L"x\n" << std::flush;
    std::fflush(file);
    if (_setmode(_fileno(file), _O_BINARY) != _O_TEXT) return 1;
    write_lines(out);
    if (_setmode(_fileno(file), _O_TEXT) != _O_BINARY) return 2;
    out << "t\n" << std::flush;
    return out ? 0 : 3;
}
