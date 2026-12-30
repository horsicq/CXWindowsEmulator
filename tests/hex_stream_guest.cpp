#include <sstream>
#include <string>

static bool check(const std::string &text, double expected)
{
    std::istringstream input(text + "!");
    double value = -1;
    input >> value;
    return !input.fail() && value == expected && input.peek() == '!';
}

int main()
{
    if (!check("0x1.8p+3", 12)) return 1;
    if (!check("-0X1.EP-1", -0.9375)) return 2;
    if (!check("+0xCp0", 12)) return 3;
    if (!check("0x1e", 30)) return 4;
    if (!check("1.2e+1", 12)) return 5;
    if (!check("0x." + std::string(600, '0') + "8p2404", 8)) return 6;
    if (!check("0xC" + std::string(600, '0') + "p-2400", 12)) return 7;
    std::istringstream invalid("0x1p-");
    double value = -1;
    invalid >> value;
    if (!invalid.fail()) return 8;
    std::istringstream single("0x1.8p+3");
    float f = -1;
    single >> f;
    return single.fail() || f != 12 ? 9 : 0;
}
