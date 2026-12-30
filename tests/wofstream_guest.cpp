#include <fstream>
#include <iostream>
int main() {
    { std::wofstream o("w1622_test.txt"); o << L"abc " << 42; }
    std::wifstream i("w1622_test.txt");
    std::wstring s;
    int n = 0;
    i >> s >> n;
    std::cout << s.size() << " " << n << "\n";
    return (s == L"abc" && n == 42) ? 0 : 1;
}

