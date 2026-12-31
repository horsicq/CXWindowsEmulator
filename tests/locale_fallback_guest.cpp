#include <iostream>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>

int main(int argc, char **argv)
{
    if (argc != 3) return 1;
    std::string text;
    try {
        std::ostringstream stream;
        stream.imbue(std::locale(argv[1]));
        stream << 1234567;
        text = stream.str();
    } catch (const std::runtime_error &) {
        text = "caught";
    }
    std::cout << text << std::endl;
    if (text != argv[2]) return 2;

    // A failed construction must not leave the next stream without its facets.
    std::ostringstream next;
    next.imbue(std::locale("de-DE"));
    next << 1234567;
    return next.str() == "1.234.567" ? 0 : 3;
}
