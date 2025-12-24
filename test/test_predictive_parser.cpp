// filepath: /media/ahmed/Data/College/Term_7/Compilers/Assignments/Project/phase2/Code/compiler-project/test/test_predictive_parser.cpp
#include <iostream>
#include <cassert>
#include "../ParserGenerator/GrammarParser.cpp"
#include "../ParserGenerator/PredictiveParser.cpp"

/**
 * @brief Tests for FIRST/FOLLOW sets and parsing table construction
 */

void testSimpleGrammar()
{
    std::cout << "=== Test 1: Simple Grammar (E -> T E', E' -> + T E' | ε) ===" << std::endl;

    // Create a simple expression grammar manually
    std::map<GrammarSymbol, std::vector<std::vector<GrammarSymbol>>> productions;
    std::set<GrammarSymbol> nonTerminals;

    GrammarSymbol E = GrammarSymbol::nonTerminal("E");
    GrammarSymbol E_prime = GrammarSymbol::nonTerminal("E_1");
    GrammarSymbol T = GrammarSymbol::nonTerminal("T");
    GrammarSymbol T_prime = GrammarSymbol::nonTerminal("T_1");
    GrammarSymbol F = GrammarSymbol::nonTerminal("F");

    GrammarSymbol plus = GrammarSymbol::terminal("+");
    GrammarSymbol mult = GrammarSymbol::terminal("*");
    GrammarSymbol lparen = GrammarSymbol::terminal("(");
    GrammarSymbol rparen = GrammarSymbol::terminal(")");
    GrammarSymbol id = GrammarSymbol::terminal("id");
    GrammarSymbol eps = GrammarSymbol::epsilon();

    nonTerminals = {E, E_prime, T, T_prime, F};

    // E -> T E'
    productions[E] = {{T, E_prime}};
    // E' -> + T E' | ε
    productions[E_prime] = {{plus, T, E_prime}, {eps}};
    // T -> F T'
    productions[T] = {{F, T_prime}};
    // T' -> * F T' | ε
    productions[T_prime] = {{mult, F, T_prime}, {eps}};
    // F -> ( E ) | id
    productions[F] = {{lparen, E, rparen}, {id}};

    PredictiveParser parser(productions, nonTerminals);
    parser.computeFirstSets();
    parser.computeFollowSets("E");

    std::cout << "\nFIRST and FOLLOW Sets:" << std::endl;
    parser.printFirstAndFollowSets();

    // Build parsing table
    bool isLL1 = parser.buildParsingTable();
    std::cout << "\nGrammar is LL(1): " << (isLL1 ? "YES" : "NO") << std::endl;

    parser.printParsingTable();

    // Verify some FIRST sets
    auto firstSets = parser.getFirstSets();
    assert(firstSets["E"].count("(") > 0);
    assert(firstSets["E"].count("id") > 0);
    assert(firstSets["E_1"].count("+") > 0);
    assert(firstSets["E_1"].count("\\L") > 0);

    std::cout << "\n✓ Test 1 passed!" << std::endl;
}

void testGrammarFromFile()
{
    std::cout << "\n=== Test 2: Grammar from File ===" << std::endl;

    GrammarParser grammarParser;
    
    try
    {
        grammarParser.preprocess("../input/java_cfg_org.txt");

        std::string startSymbol = grammarParser.getStartSymbol();
        auto productions = grammarParser.getPreprocessedProductions();
        auto [processed, nonTerminals] = grammarParser.convertProductionsToTokens(productions);

        std::cout << "Start symbol: " << startSymbol << std::endl;
        std::cout << "Number of non-terminals: " << nonTerminals.size() << std::endl;
        std::cout << "Number of productions: " << processed.size() << std::endl;

        PredictiveParser parser(processed, nonTerminals);
        parser.computeFirstSets();
        parser.computeFollowSets(startSymbol);

        parser.printFirstAndFollowSets();

        bool isLL1 = parser.buildParsingTable();
        std::cout << "\nGrammar is LL(1): " << (isLL1 ? "YES" : "NO") << std::endl;

        if (!isLL1)
        {
            std::cout << "Conflicts detected:" << std::endl;
            for (const auto &conflict : parser.getConflicts())
            {
                std::cout << "  " << conflict << std::endl;
            }
        }

        std::cout << "\n✓ Test 2 completed!" << std::endl;
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
    }
}

void testLL1Conflict()
{
    std::cout << "\n=== Test 3: Non-LL(1) Grammar Detection ===" << std::endl;

    // Create an ambiguous grammar: S -> if E then S | if E then S else S | a
    std::map<GrammarSymbol, std::vector<std::vector<GrammarSymbol>>> productions;
    std::set<GrammarSymbol> nonTerminals;

    GrammarSymbol S = GrammarSymbol::nonTerminal("S");
    GrammarSymbol E = GrammarSymbol::nonTerminal("E");

    GrammarSymbol if_kw = GrammarSymbol::terminal("if");
    GrammarSymbol then_kw = GrammarSymbol::terminal("then");
    GrammarSymbol else_kw = GrammarSymbol::terminal("else");
    GrammarSymbol a = GrammarSymbol::terminal("a");
    GrammarSymbol b = GrammarSymbol::terminal("b");

    nonTerminals = {S, E};

    // S -> if E then S | if E then S else S | a
    productions[S] = {
        {if_kw, E, then_kw, S},
        {if_kw, E, then_kw, S, else_kw, S},
        {a}};
    // E -> b
    productions[E] = {{b}};

    PredictiveParser parser(productions, nonTerminals);
    parser.computeFirstSets();
    parser.computeFollowSets("S");

    bool isLL1 = parser.buildParsingTable();

    std::cout << "Grammar is LL(1): " << (isLL1 ? "YES" : "NO") << std::endl;
    assert(!isLL1); // This grammar should have conflicts

    std::cout << "Conflicts found:" << std::endl;
    for (const auto &conflict : parser.getConflicts())
    {
        std::cout << "  " << conflict << std::endl;
    }

    std::cout << "\n✓ Test 3 passed! (Conflicts correctly detected)" << std::endl;
}

void testTableEntry()
{
    std::cout << "\n=== Test 4: Table Entry Lookup ===" << std::endl;

    std::map<GrammarSymbol, std::vector<std::vector<GrammarSymbol>>> productions;
    std::set<GrammarSymbol> nonTerminals;

    GrammarSymbol S = GrammarSymbol::nonTerminal("S");
    GrammarSymbol a = GrammarSymbol::terminal("a");
    GrammarSymbol b = GrammarSymbol::terminal("b");

    nonTerminals = {S};
    productions[S] = {{a}, {b}};

    PredictiveParser parser(productions, nonTerminals);
    parser.computeFirstSets();
    parser.computeFollowSets("S");
    parser.buildParsingTable();

    // Check table entries
    auto entryA = parser.getTableEntry(S, a);
    auto entryB = parser.getTableEntry(S, b);
    auto entryC = parser.getTableEntry(S, GrammarSymbol::terminal("c"));

    assert(!entryA.isError);
    assert(!entryB.isError);
    assert(entryC.isError);

    std::cout << "Entry for M[S, 'a']: " << entryA.toString() << std::endl;
    std::cout << "Entry for M[S, 'b']: " << entryB.toString() << std::endl;
    std::cout << "Entry for M[S, 'c']: " << (entryC.isError ? "error" : entryC.toString()) << std::endl;

    std::cout << "\n✓ Test 4 passed!" << std::endl;
}

int main()
{
    std::cout << "========================================" << std::endl;
    std::cout << "  Predictive Parser Tests" << std::endl;
    std::cout << "========================================" << std::endl;

    testSimpleGrammar();
    testGrammarFromFile();
    testLL1Conflict();
    testTableEntry();

    std::cout << "\n========================================" << std::endl;
    std::cout << "  All tests completed!" << std::endl;
    std::cout << "========================================" << std::endl;

    return 0;
}
