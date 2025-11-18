#include <iostream>
#include "LexicalAnalyzerGenerator/LexicalParser.cpp"

void testParserBasic()
{
    std::cout << "=== Testing LexicalParser ===" << std::endl;

    LexicalParser parser;
    NFA completeNfa = parser.parseRegexFile("../input/test_regex.txt");

    std::cout << "Total states in complete NFA: "
              << completeNfa.getStateCount() << std::endl;

    std::cout << "\nToken priorities:" << std::endl;
    auto priorities = parser.getTokenPriorities();
    for (const auto &[token, priority] : priorities)
    {
        std::cout << token << ": " << priority << std::endl;
    }

    std::cout << "\nComplete NFA structure:" << std::endl;
    completeNfa.print();

    DFA minimalDfa = parser.generateDfa(completeNfa);

    std::cout << "Minimal DFA States: " << minimalDfa.getStateCount() << std::endl;
    std::cout << "\nComplete Minimal DFA:" << std::endl;
    minimalDfa.print();
}

int main()
{
    try
    {
        testParserBasic();
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}