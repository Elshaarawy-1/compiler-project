#include <iostream>
#include <chrono>

#include "LexicalAnalyzerGenerator/NFA.cpp"
#include "LexicalAnalyzerGenerator/DFA.cpp"
#include "LexicalAnalyzerGenerator/NfaToDfaConverter.cpp"
#include "LexicalAnalyzerGenerator/LexicalAnalyzer.cpp"
#include "LexicalAnalyzerGenerator/LexicalParser.cpp"

int main() {
    LexicalParser parser;

    auto start = std::chrono::high_resolution_clock::now();
    NFA nfa = parser.parseRegexFile("lexical_rules.txt");
    auto end = std::chrono::high_resolution_clock::now();
    std::cout << "[TIME] NFA Construction: "
              << std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()
              << " ms\n";

    start = std::chrono::high_resolution_clock::now();
    DFA minimalDfa = parser.generateDfa(nfa);
    end = std::chrono::high_resolution_clock::now();
    std::cout << "[TIME] DFA Generation + Minimization: "
              << std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()
              << " ms\n";

    LexicalAnalyzer analyzer(minimalDfa);

    start = std::chrono::high_resolution_clock::now();
    analyzer.analyze("test_program.txt");
    end = std::chrono::high_resolution_clock::now();
    std::cout << "[TIME] Lexical Analysis: "
              << std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()
              << " ms\n";

    start = std::chrono::high_resolution_clock::now();
    analyzer.printTokens("output_tokens.txt");
    analyzer.printSymbolTable();
    end = std::chrono::high_resolution_clock::now();
    std::cout << "[TIME] Output (Tokens + Symbol Table): "
              << std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()
              << " ms\n";

    return 0;
}
