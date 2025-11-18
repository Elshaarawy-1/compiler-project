#include <iostream>
#include <fstream>
#include "LexicalAnalyzerGenerator/LexicalParser.cpp"

void createTestRegexFile()
{
    std::ofstream file("integration_test.txt");
    file << "{if while}\n";
    file << "[; ,]\n";
    file << "letter = a-z\n";
    file << "digit = 0-9\n";
    file << "id: letter (letter|digit)*\n";
    file << "num: digit+\n";
    file.close();
}

int main()
{
    std::cout << "=== Integration Test ===" << std::endl;

    // Create test file
    createTestRegexFile();

    // Parse and build NFA
    LexicalParser parser;
    NFA nfa = parser.parseRegexFile("integration_test.txt");

    std::cout << "Successfully created NFA!" << std::endl;
    std::cout << "Total states: " << nfa.getStateCount() << std::endl;

    std::cout << "\nNFA Structure:" << std::endl;
    nfa.print();

    DFA dfa = parser.generateDfa(nfa);
    
    std::cout << "Minimal DFA States: " << dfa.getStateCount() << std::endl;

    std::cout << "\nMinimal DFA Structure:" << std::endl;
    dfa.print();

    std::cout << "\nToken Priorities:" << std::endl;
    auto priorities = parser.getTokenPriorities();
    for (const auto &[token, priority] : priorities)
    {
        std::cout << "  " << token << ": priority " << priority << std::endl;
    }

    return 0;
}