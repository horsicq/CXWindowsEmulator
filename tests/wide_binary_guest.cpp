#include <fcntl.h>
#include <io.h>
#include <iomanip>
#include <iostream>

int main()
{
    if (_setmode(_fileno(stdout), _O_BINARY) < 0) return 1;
    std::wcout << L"W\n" << std::setw(4) << std::setfill(L'.') << 17 << L'x' << L'\u00e9' << std::flush;
    return std::wcout ? 0 : 2;
}
