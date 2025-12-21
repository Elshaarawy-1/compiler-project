#include <iostream>
#include <chrono>

#include "LexicalAnalyzerGenerator/NFA.cpp"
#include "LexicalAnalyzerGenerator/DFA.cpp"
#include "LexicalAnalyzerGenerator/NfaToDfaConverter.cpp"
#include "LexicalAnalyzerGenerator/LexicalAnalyzer.cpp"
#include "LexicalAnalyzerGenerator/LexicalParser.cpp"

#include "ParserGenerator/GrammarParser.cpp"
#include "ParserGenerator/PredictiveParser.cpp"

using namespace std;

// Helper macro for timing
#define START_TIMER start = std::chrono::high_resolution_clock::now();
#define END_TIMER(stage_name)                                                                       \
    {                                                                                               \
        auto end = std::chrono::high_resolution_clock::now();                                       \
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count(); \
        std::cout << "[TIME] " << stage_name << ": " << duration << " ms\n";                        \
    }

int main()
{
    // std::chrono::high_resolution_clock::time_point start;
    // LexicalParser parser;

    // START_TIMER
    // NFA nfa = parser.parseRegexFile("lexical_rules.txt");
    // END_TIMER("NFA Construction (Parsing Regex File)")

    // START_TIMER
    // DFA minimalDfa = parser.generateDfa(nfa);
    // END_TIMER("DFA Generation + Minimization")
    // minimalDfa.print();

    // START_TIMER
    // LexicalAnalyzer analyzer(minimalDfa);
    // analyzer.analyze("test_program.txt");
    // END_TIMER("Lexical Analysis (Tokenizing Program)")

    // START_TIMER
    // analyzer.printTokens("output_tokens.txt");
    // analyzer.printSymbolTable();
    // END_TIMER("Output (Tokens + Symbol Table)")

    GrammarParser grammarParser;
    grammarParser.preprocess("./input/java_cfg_org.txt");

    string start = grammarParser.getStartSymbol();
    unordered_map<string, vector<string>> productions = grammarParser.getPreprocessedProductions();

    std::cout << "\nOSOS's Productions:\n";
    std::cout << "-----------------\n";
    for (const auto &[lhs, rhsOptions] : productions)
    {
        for (const auto &rhs : rhsOptions)
        {
            std::cout << lhs << " = ";
            for (size_t i = 0; i < rhs.size(); ++i)
            {
                std::cout << rhs[i];
                if (i < rhs.size() - 1)
                    std::cout << " ";
            }
            std::cout << "\n";
        }
    }

    vector<string> non_terminals;
    for (auto const &x : productions)
    {
        non_terminals.push_back(x.first);
    }

    auto [processed, nonTerminals] = grammarParser.convertProductionsToTokens(productions);

    std::cout << "\n\nNon-terminals: ";
    for (const auto &nonTerm : nonTerminals)
    {
        std::cout << nonTerm.toString() << " ";
    }
    std::cout << "\n";

    std::cout << "\nParsed Productions:\n";
    std::cout << "-----------------\n";
    for (const auto &[lhs, rhsOptions] : processed)
    {
        for (const auto &rhs : rhsOptions)
        {
            std::cout << lhs.toString() << " = ";
            for (size_t i = 0; i < rhs.size(); ++i)
            {
                std::cout << rhs[i].toString();
                if (i < rhs.size() - 1)
                    std::cout << " ";
            }
            std::cout << "\n";
        }
    }

    PredictiveParser firstFollowConstructor = PredictiveParser(processed, nonTerminals);
    firstFollowConstructor.computeFirstSets();
    firstFollowConstructor.computeFollowSets(start);

    auto f = firstFollowConstructor.getFirstSets();
    auto f2 = firstFollowConstructor.getFollowSets();

    firstFollowConstructor.printFirstAndFollowSets();

    return 0;
}
