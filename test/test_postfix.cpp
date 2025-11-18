#include <iostream>
#include <cassert>
#include "LexicalAnalyzerGenerator/PostfixConverter.cpp"

void testBasicOperators()
{
    PostfixConverter converter;

    // Test concatenation
    std::string input1 = "a%b";
    std::string result1 = converter.convert(input1);
    std::cout << "Input: " << input1 << " -> Output: " << result1 << std::endl;
    // Expected: "a b %"

    // Test alternation
    std::string input2 = "a|b";
    std::string result2 = converter.convert(input2);
    std::cout << "Input: " << input2 << " -> Output: " << result2 << std::endl;
    // Expected: "a b |"

    // Test Kleene star
    std::string input3 = "a*";
    std::string result3 = converter.convert(input3);
    std::cout << "Input: " << input3 << " -> Output: " << result3 << std::endl;
    // Expected: "a *"

    // Test positive closure
    std::string input4 = "a+";
    std::string result4 = converter.convert(input4);
    std::cout << "Input: " << input4 << " -> Output: " << result4 << std::endl;
    // Expected: "a +"
}

void testComplexExpressions()
{
    PostfixConverter converter;

    // Test: (a|b)*c
    std::string input1 = "(a|b)*%c";
    std::string result1 = converter.convert(input1);
    std::cout << "Input: " << input1 << " -> Output: " << result1 << std::endl;
    // Expected: "a b | * c %"

    // Test: a|b*c
    std::string input2 = "a|b*%c";
    std::string result2 = converter.convert(input2);
    std::cout << "Input: " << input2 << " -> Output: " << result2 << std::endl;
    // Expected: "a b * c % |"
}

void testEscapedCharacters()
{
    PostfixConverter converter;

    // Test escaped characters
    std::string input1 = "\\(|\\)";
    std::string result1 = converter.convert(input1);
    std::cout << "Input: " << input1 << " -> Output: " << result1 << std::endl;
    // Expected: "\\( \\) |"
}

int main()
{
    std::cout << "=== Testing PostfixConverter ===" << std::endl;
    testBasicOperators();
    std::cout << std::endl;
    testComplexExpressions();
    std::cout << std::endl;
    testEscapedCharacters();
    return 0;
}