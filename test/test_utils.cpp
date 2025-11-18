#include <iostream>
#include <cassert>
#include "utils/StringUtils.cpp"

void testSplit()
{
    std::cout << "=== Testing StringUtils::split ===" << std::endl;

    auto result1 = StringUtils::split("a::b::c", "::");
    std::cout << "Split 'a::b::c' by '::': ";
    for (const auto &s : result1)
        std::cout << s << " ";
    std::cout << std::endl;
    // Expected: a b c

    auto result2 = StringUtils::split("hello world test", " ");
    std::cout << "Split 'hello world test' by ' ': ";
    for (const auto &s : result2)
        std::cout << s << " ";
    std::cout << std::endl;
    // Expected: hello world test
}

int main()
{
    testSplit();
    return 0;
}