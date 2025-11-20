#include <iostream>
#include <chrono>

#include "LexicalAnalyzerGenerator/NFA.cpp"
#include "LexicalAnalyzerGenerator/DFA.cpp"
#include "LexicalAnalyzerGenerator/NfaToDfaConverter.cpp"
#include "LexicalAnalyzerGenerator/LexicalAnalyzer.cpp"
#include "LexicalAnalyzerGenerator/LexicalParser.cpp"

// Helper macro for timing
#define START_TIMER start = std::chrono::high_resolution_clock::now();
#define END_TIMER(stage_name) \
    { \
        auto end = std::chrono::high_resolution_clock::now(); \
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count(); \
        std::cout << "[TIME] " << stage_name << ": " << duration << " ms\n"; \
    }

int main() {
    std::chrono::high_resolution_clock::time_point start;
    LexicalParser parser;

    START_TIMER
    NFA nfa = parser.parseRegexFile("lexical_rules.txt");
    END_TIMER("NFA Construction (Parsing Regex File)")

    START_TIMER
    DFA minimalDfa = parser.generateDfa(nfa);
    END_TIMER("DFA Generation + Minimization")
    minimalDfa.print();

    START_TIMER
    LexicalAnalyzer analyzer(minimalDfa);
    analyzer.analyze("test_program.txt");
    END_TIMER("Lexical Analysis (Tokenizing Program)")

    START_TIMER
    analyzer.printTokens("output_tokens.txt");
    analyzer.printSymbolTable();
    END_TIMER("Output (Tokens + Symbol Table)")

    return 0;
}
