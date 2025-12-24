#include <iostream>
#include <chrono>

#include "LexicalAnalyzerGenerator/NFA.cpp"
#include "LexicalAnalyzerGenerator/DFA.cpp"
#include "LexicalAnalyzerGenerator/NfaToDfaConverter.cpp"
#include "LexicalAnalyzerGenerator/LexicalAnalyzer.cpp"
#include "LexicalAnalyzerGenerator/LexicalParser.cpp"

#include "ParserGenerator/GrammarParser.cpp"
#include "ParserGenerator/PredictiveParser.cpp"
#include "ParserGenerator/ParserEngine.cpp"

using namespace std;

// Helper macro for timing
#define START_TIMER start = std::chrono::high_resolution_clock::now();
#define END_TIMER(stage_name)                                                                       \
    {                                                                                               \
        auto end = std::chrono::high_resolution_clock::now();                                       \
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count(); \
        std::cout << "[TIME] " << stage_name << ": " << duration << " ms\n";                        \
    }

int main(int argc, char *argv[])
{
    std::chrono::high_resolution_clock::time_point start;

    // Default file paths
    std::string lexicalRulesFile = "lexical_rules.txt";
    std::string grammarFile = "./input/java_cfg_org.txt";
    std::string programFile = "test_program.txt";
    std::string outputFile = "output_derivation.txt";

    // Parse command line arguments if provided
    if (argc >= 2) lexicalRulesFile = argv[1];
    if (argc >= 3) grammarFile = argv[2];
    if (argc >= 4) programFile = argv[3];
    if (argc >= 5) outputFile = argv[4];

    std::cout << "========================================\n";
    std::cout << "  Compiler Project - Phase 2\n";
    std::cout << "========================================\n\n";

    try
    {
        // ============================================
        // Phase 1: Lexical Analysis Setup
        // ============================================
        std::cout << "--- Phase 1: Lexical Analyzer Generation ---\n";

        START_TIMER
        LexicalParser lexicalParser;
        NFA nfa = lexicalParser.parseRegexFile(lexicalRulesFile);
        END_TIMER("NFA Construction")

        START_TIMER
        DFA minimalDfa = lexicalParser.generateDfa(nfa);
        END_TIMER("DFA Minimization")

        std::cout << "DFA States: " << minimalDfa.getStateCount() << "\n\n";

        // ============================================
        // Phase 2: Parser Generation
        // ============================================
        std::cout << "--- Phase 2: Parser Generation ---\n";

        // Step 1 & 2: Parse grammar and compute FIRST/FOLLOW sets
        START_TIMER
        GrammarParser grammarParser;
        grammarParser.preprocess(grammarFile);
        END_TIMER("Grammar Preprocessing (Left Recursion/Factoring Elimination)")

        std::string startSymbol = grammarParser.getStartSymbol();
        auto productions = grammarParser.getPreprocessedProductions();
        auto [processed, nonTerminals] = grammarParser.convertProductionsToTokens(productions);

        std::cout << "Start Symbol: " << startSymbol << "\n";
        std::cout << "Non-terminals: " << nonTerminals.size() << "\n";

        START_TIMER
        PredictiveParser predictiveParser(processed, nonTerminals);
        predictiveParser.computeFirstSets();
        predictiveParser.computeFollowSets(startSymbol);
        END_TIMER("FIRST/FOLLOW Set Computation")

        // Print FIRST and FOLLOW sets
        predictiveParser.printFirstAndFollowSets();

        // Step 3: Build parsing table
        START_TIMER
        bool isLL1 = predictiveParser.buildParsingTable();
        END_TIMER("Parsing Table Construction")

        if (!isLL1)
        {
            std::cout << "\n*** WARNING: Grammar is NOT LL(1) ***\n";
            std::cout << "Conflicts detected:\n";
            for (const auto &conflict : predictiveParser.getConflicts())
            {
                std::cout << "  " << conflict << "\n";
            }
            std::cout << "\nParser may not work correctly with this grammar.\n";
        }
        else
        {
            std::cout << "\n✓ Grammar is LL(1) - No conflicts detected\n";
        }

        // ============================================
        // Phase 2: Parsing
        // ============================================
        std::cout << "\n--- Parsing Program ---\n";
        std::cout << "Input file: " << programFile << "\n\n";

        // Step 4 & 5: Create lexical analyzer and link with parser
        LexicalAnalyzer lexicalAnalyzer(minimalDfa);
        lexicalAnalyzer.loadInput(programFile);

        // Step 6 & 7: Parse with error recovery and generate derivation
        START_TIMER
        ParserEngine parserEngine(predictiveParser);
        auto result = parserEngine.parse(lexicalAnalyzer.createTokenProvider());
        END_TIMER("Parsing")

        // Print results
        parserEngine.printResult();

        // Write derivation to file
        parserEngine.writeDerivationToFile(outputFile);
        std::cout << "\nDerivation written to: " << outputFile << "\n";

        // Print symbol table
        lexicalAnalyzer.printSymbolTable();

        std::cout << "\n========================================\n";
        std::cout << "  Compilation " << (result.success ? "SUCCESSFUL" : "FAILED") << "\n";
        std::cout << "========================================\n";

        return result.success ? 0 : 1;
    }
    catch (const std::exception &e)
    {
        std::cerr << "\n*** ERROR: " << e.what() << " ***\n";
        return 1;
    }
}
