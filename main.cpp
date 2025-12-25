#include <iostream>
#include <chrono>

#include "LexicalAnalyzerGenerator/NFA.cpp"
#include "LexicalAnalyzerGenerator/DFA.cpp"
#include "LexicalAnalyzerGenerator/NfaToDfaConverter.cpp"
#include "LexicalAnalyzerGenerator/LexicalAnalyzer.cpp"
#include "LexicalAnalyzerGenerator/LexicalParser.cpp"

#include "ParserGenerator/GrammarParser.cpp"
// #include "ParserGenerator/PredictiveParser.cpp"
#include "ParserGenerator/ParserEngine.cpp"
#include "ParserGenerator/ParsingTable.cpp"
#include "ParserGenerator/LL1Parser.cpp"

using namespace std;

// Helper macro for timing
#define START_TIMER start = std::chrono::high_resolution_clock::now();
#define END_TIMER(stage_name)                                                                       \
    {                                                                                               \
        auto end = std::chrono::high_resolution_clock::now();                                       \
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count(); \
        std::cout << "[TIME] " << stage_name << ": " << duration << " ms\n";                        \
    }

unordered_map<string, vector<vector<string>>> processRHS(const unordered_map<string, vector<string>> &productions)
{
    unordered_map<string, vector<vector<string>>> processedRules;

    // Helper lambda to remove single quotes from terminal strings
    auto removeQuotes = [](const string &token) -> string
    {
        if (token.size() >= 3 && token.front() == '\'' && token.back() == '\'')
        {
            return token.substr(1, token.size() - 2); // Remove the quotes
        }
        return token; // Return as is if no quotes
    };

    // Process each production rule
    for (const auto &[nonTerminal, rhsList] : productions)
    {
        vector<vector<string>> processedRHS;

        for (const auto &rhs : rhsList)
        {
            vector<string> rhsTokens;
            istringstream iss(rhs);
            string token;

            // Split RHS into tokens and remove quotes from terminal tokens
            while (iss >> token)
            {
                rhsTokens.push_back(removeQuotes(token)); // Add the processed token
            }

            processedRHS.push_back(rhsTokens); // Add the processed RHS to the list
        }

        processedRules[nonTerminal] = processedRHS; // Store processed RHS for the current non-terminal
    }

    return processedRules;
}

int main(int argc, char *argv[])
{
    std::chrono::high_resolution_clock::time_point start;

    // Default file paths
    std::string lexicalRulesFile = "lexical_rules.txt";
    std::string grammarFile = "./input/java_cfg_org.txt";
    std::string programFile = "test_program.txt";
    std::string outputFile = "output_derivation.txt";
    bool forceRegenerate = false;  // Flag to force DFA regeneration (default: use cache)

    // Parse command line arguments
    // Check for --force-regenerate flag first (can appear anywhere)
    for (int i = 1; i < argc; ++i)
    {
        if (std::string(argv[i]) == "--force-regenerate" || std::string(argv[i]) == "-f")
        {
            forceRegenerate = true;
        }
    }

    // Parse positional arguments (skip flags)
    std::vector<std::string> positionalArgs;
    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg != "--force-regenerate" && arg != "-f")
        {
            positionalArgs.push_back(arg);
        }
    }

    if (positionalArgs.size() >= 1)
        lexicalRulesFile = positionalArgs[0];
    if (positionalArgs.size() >= 2)
        grammarFile = positionalArgs[1];
    if (positionalArgs.size() >= 3)
        programFile = positionalArgs[2];
    if (positionalArgs.size() >= 4)
        outputFile = positionalArgs[3];

    std::cout << "========================================\n";
    std::cout << "  Compiler Project - Phase 2\n";
    std::cout << "========================================\n\n";

    std::cout << "Configuration:\n";
    std::cout << "  Lexical Rules: " << lexicalRulesFile << "\n";
    std::cout << "  Grammar File:  " << grammarFile << "\n";
    std::cout << "  Program File:  " << programFile << "\n";
    std::cout << "  Output File:   " << outputFile << "\n";
    std::cout << "  Force Regen:   " << (forceRegenerate ? "yes" : "no (using cache if available)") << "\n\n";

    try
    {
        // ============================================
        // Phase 1: Lexical Analysis Setup (with caching)
        // ============================================
        std::cout << "--- Phase 1: Lexical Analyzer Generation ---\n";

        START_TIMER
        LexicalParser lexicalParser;
        
        // Use cached DFA if available, otherwise generate and cache
        DFA minimalDfa = lexicalParser.generateDFAWithCache(lexicalRulesFile, forceRegenerate);
        END_TIMER("DFA Generation (with cache)")

        std::cout << "DFA States: " << minimalDfa.getStateCount() << "\n\n";

        GrammarParser grammarParser;
        grammarParser.preprocess(grammarFile);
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

        ParsingTable parser;
        // construct production rules
        unordered_map<string, vector<vector<string>>> productionRules = processRHS(productions);

        map<string, map<string, vector<string>>> parsingTable =
            parser.generateParsingTable(productionRules, firstFollowConstructor.getFirstSets(), firstFollowConstructor.getFollowSets());

        cout << "Parsing Table:" << endl;
        for (const auto &nonTerminalEntry : parsingTable)
        {
            string nonTerminal = nonTerminalEntry.first;
            cout << "Non-Terminal: " << nonTerminal << endl;
            for (const auto &terminalEntry : nonTerminalEntry.second)
            {
                string terminal = terminalEntry.first;
                vector<string> production = terminalEntry.second;
                cout << "  Terminal: " << terminal << " -> ";
                for (const string &symbol : production)
                {
                    cout << symbol << " ";
                }
                cout << endl;
            }
            cout << endl;
        }

        LexicalAnalyzer lexicalAnalyzer(minimalDfa);
        lexicalAnalyzer.loadInput(programFile);
        cout << "\nLexical Analysis Completed.\n";

        std::shared_ptr<LexicalAnalyzer> lexicalParser_ = std::make_shared<LexicalAnalyzer>(lexicalAnalyzer);

        LL1Parser ll1parser = LL1Parser(lexicalParser_, parsingTable, start);

        cout << "\n LL1 Parsing Completed.\n";
        auto [derivations, output] = ll1parser.parse();
        cout << "Derivations:" << endl;
        for (const string &derivation : derivations)
        {
            cout << derivation << endl;
        }
        cout << "\nOutput:" << endl;
        for (const auto &out : output)
        {
            cout << out.second << endl;
        }
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "\n*** ERROR: " << e.what() << " ***\n";
        return 1;
    }
}
