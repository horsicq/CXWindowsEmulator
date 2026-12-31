#include <locale>
#include <sstream>

static int check_pair(const char *first_name, const char *second_name,
                      const char *first_text, const char *second_text) {
    std::ostringstream second;
    const std::locale saved(first_name);
    {
        std::ostringstream first;
        first.imbue(saved);
        second.imbue(std::locale(second_name));
        first << 1234567 << ' ' << 1.5;
        second << 1234567 << ' ' << 1.5;
        if (first.str() != first_text || second.str() != second_text) return 1;
    }
    second.str("");
    second << 1234567 << ' ' << 1.5;
    if (second.str() != second_text) return 2;

    second.imbue(saved);
    second.str("");
    second << 1234567 << ' ' << 1.5;
    if (second.str() != first_text) return 3;
    return 0;
}

int main() {
    int result = check_pair("de-DE", "en-US", "1.234.567 1,5", "1,234,567 1.5");
    if (result) return result;
    result = check_pair("en-US", "de-DE", "1,234,567 1.5", "1.234.567 1,5");
    if (result) return result + 3;

    std::wostringstream us;
    {
        std::wostringstream de;
        de.imbue(std::locale("de-DE"));
        us.imbue(std::locale("en-US"));
        de << 1234567 << L' ' << 1.5;
        if (de.str() != L"1.234.567 1,5") return 7;
    }
    us << 1234567 << L' ' << 1.5;
    if (us.str() != L"1,234,567 1.5") return 8;
    return 0;
}
