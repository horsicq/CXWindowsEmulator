#include <clocale>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <locale>
#include <sstream>

int main() {
    if (!std::setlocale(LC_ALL, "German")) return 1;
    if (!std::setlocale(LC_ALL, "German_Germany.1252")) return 2;
    if (!std::setlocale(LC_ALL, ".UTF8")) return 3;
    if (!std::setlocale(LC_ALL, "de-DE")) return 4;

    struct lconv *lc = std::localeconv();
    if (!lc || lc->decimal_point[0] != ',' || lc->thousands_sep[0] != '.') return 5;

    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.2f", 1.5);
    if (std::strcmp(buf, "1,50") != 0) return 6;

    std::setlocale(LC_ALL, "C");
    std::snprintf(buf, sizeof(buf), "%.2f", 1.5);
    if (std::strcmp(buf, "1.50") != 0) return 7;

    {
        std::ostringstream t;
        t.imbue(std::locale(""));
        t << 1234567;
        if (t.str() != "1,234,567") return 8;
    }
    {
        std::ostringstream t;
        t.imbue(std::locale("de-DE"));
        t << 1234567;
        if (t.str() != "1.234.567") return 9;
    }
    {
        std::ostringstream t;
        t.imbue(std::locale(".UTF8"));
        t << 1234567;
        if (t.str() != "1,234,567") return 10;
    }
    return 0;
}

