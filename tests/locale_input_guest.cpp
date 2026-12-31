#include <clocale>
#include <locale>
#include <sstream>

int main() {
    std::istringstream de("1.234,5 -1.234.567,25e+1;"), us("1,234.5 12345.25");
    de.imbue(std::locale("de-DE"));
    us.imbue(std::locale("en-US"));
    double a = 0, b = 0;
    de >> a;
    us >> b;
    if (!de || !us || a != 1234.5 || b != 1234.5) return 1;
    de >> a;
    us >> b;
    if (!de || !us || a != -12345672.5 || b != 12345.25 || de.peek() != ';') return 2;

    std::wistringstream utf8(L"2,345.5 3,456");
    utf8.imbue(std::locale(".UTF8"));
    float f = 0;
    int i = 0;
    utf8 >> f >> i;
    if (!utf8 || f != 2345.5f || i != 3456) return 3;

    std::istringstream bad("1.23,5");
    bad.imbue(std::locale("de-DE"));
    bad >> a;
    if (!bad.fail()) return 4;

    std::ostringstream existing;
    const std::locale saved = std::locale::global(std::locale("de-DE"));
    if (std::localeconv()->decimal_point[0] != ',') return 5;
    std::istringstream inherited("1.234,5");
    existing << 1.5;
    if (existing.str() != "1.5") return 6;
    existing.str("");
    existing.imbue(std::locale());
    existing << 1.5;
    if (existing.str() != "1,5") return 7;

    const std::locale german = std::locale::global(saved);
    if (std::localeconv()->decimal_point[0] != '.') return 8;
    inherited >> a;
    if (!inherited || a != 1234.5) return 9;
    std::ostringstream restored;
    restored << 1234.5;
    if (restored.str() != "1234.5") return 10;
    restored.imbue(german);
    restored.str("");
    restored << 1234.5;
    if (restored.str() != "1.234,5") return 11;
    return 0;
}
