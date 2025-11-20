#include <iostream>

#include "LexicalAnalyzerGenerator/NFA.cpp"
#include "LexicalAnalyzerGenerator/DFA.cpp"
#include "LexicalAnalyzerGenerator/NfaToDfaConverter.cpp"
#include "LexicalAnalyzerGenerator/LexicalAnalyzer.cpp"
#include "LexicalAnalyzerGenerator/LexicalParser.cpp"

int main() {
    // 1. Build NFA from lexical rules (you already have this)
    LexicalParser parser;

    NFA nfa = parser.parseRegexFile("lexical_rules.txt");
    
    // 2. Convert to minimal DFA (you already have this)
    NfaToDfaConverter converter(nfa);
    DFA minimalDfa = converter.getMinimalDfa();
    
    // 3. Create lexical analyzer
    LexicalAnalyzer analyzer(minimalDfa);
    
    // 4. Analyze test program
    analyzer.analyze("test_program.txt");
    
    // 5. Output results
    analyzer.printTokens("output_tokens.txt");
    analyzer.printSymbolTable();
    
    return 0;
}