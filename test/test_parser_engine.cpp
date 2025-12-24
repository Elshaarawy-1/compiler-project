// filepath: /media/ahmed/Data/College/Term_7/Compilers/Assignments/Project/phase2/Code/compiler-project/test/test_parser_engine.cpp
#include <iostream>
#include <cassert>
#include <vector>
#include <queue>
#include "../ParserGenerator/GrammarParser.cpp"
#include "../ParserGenerator/PredictiveParser.cpp"
#include "../ParserGenerator/ParserEngine.cpp"

/**
 * @brief Tests for the Parser Engine with error recovery
 */

// Helper class to provide tokens from a vector
class MockTokenProvider
{
private:
    std::queue<Token> tokens_;

public:
    void addToken(const std::string &type, const std::string &lexeme, int line = 1)
    {
        tokens_.push(Token(type, lexeme, line));
    }

    void addEndMarker()
    {
        tokens_.push(Token("$", "$", 1));
    }

    Token getNextToken()
    {
        if (tokens_.empty())
        {
            return Token("$", "$", 1);
        }
        Token token = tokens_.front();
        tokens_.pop();
        return token;
    }

    std::function<Token()> createProvider()
    {
        return [this]() -> Token
        {
            return this->getNextToken();
        };
    }
};

void testSimpleExpressionParsing()
{
    std::cout << "=== Test 1: Simple Expression Parsing ===" << std::endl;

    // Create grammar: E -> T E', E' -> + T E' | ε, T -> F T', T' -> * F T' | ε, F -> id | ( E )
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

    productions[E] = {{T, E_prime}};
    productions[E_prime] = {{plus, T, E_prime}, {eps}};
    productions[T] = {{F, T_prime}};
    productions[T_prime] = {{mult, F, T_prime}, {eps}};
    productions[F] = {{lparen, E, rparen}, {id}};

    PredictiveParser predictiveParser(productions, nonTerminals);
    predictiveParser.computeFirstSets();
    predictiveParser.computeFollowSets("E");
    predictiveParser.buildParsingTable();

    // Parse: id + id * id
    MockTokenProvider tokenProvider;
    tokenProvider.addToken("id", "x");
    tokenProvider.addToken("+", "+");
    tokenProvider.addToken("id", "y");
    tokenProvider.addToken("*", "*");
    tokenProvider.addToken("id", "z");
    tokenProvider.addEndMarker();

    ParserEngine engine(predictiveParser);
    auto result = engine.parse(tokenProvider.createProvider());

    std::cout << "Parsing 'id + id * id':" << std::endl;
    std::cout << "Success: " << (result.success ? "YES" : "NO") << std::endl;

    std::cout << "\nLeftmost Derivation:" << std::endl;
    for (const auto &step : result.derivation)
    {
        std::cout << "  " << step << std::endl;
    }

    assert(result.success);
    assert(result.errors.empty());

    std::cout << "\n✓ Test 1 passed!" << std::endl;
}

void testParenthesizedExpression()
{
    std::cout << "\n=== Test 2: Parenthesized Expression ===" << std::endl;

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

    productions[E] = {{T, E_prime}};
    productions[E_prime] = {{plus, T, E_prime}, {eps}};
    productions[T] = {{F, T_prime}};
    productions[T_prime] = {{mult, F, T_prime}, {eps}};
    productions[F] = {{lparen, E, rparen}, {id}};

    PredictiveParser predictiveParser(productions, nonTerminals);
    predictiveParser.computeFirstSets();
    predictiveParser.computeFollowSets("E");
    predictiveParser.buildParsingTable();

    // Parse: ( id + id ) * id
    MockTokenProvider tokenProvider;
    tokenProvider.addToken("(", "(");
    tokenProvider.addToken("id", "a");
    tokenProvider.addToken("+", "+");
    tokenProvider.addToken("id", "b");
    tokenProvider.addToken(")", ")");
    tokenProvider.addToken("*", "*");
    tokenProvider.addToken("id", "c");
    tokenProvider.addEndMarker();

    ParserEngine engine(predictiveParser);
    auto result = engine.parse(tokenProvider.createProvider());

    std::cout << "Parsing '( id + id ) * id':" << std::endl;
    std::cout << "Success: " << (result.success ? "YES" : "NO") << std::endl;

    assert(result.success);
    std::cout << "\n✓ Test 2 passed!" << std::endl;
}

void testErrorRecovery()
{
    std::cout << "\n=== Test 3: Error Recovery (Panic Mode) ===" << std::endl;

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

    productions[E] = {{T, E_prime}};
    productions[E_prime] = {{plus, T, E_prime}, {eps}};
    productions[T] = {{F, T_prime}};
    productions[T_prime] = {{mult, F, T_prime}, {eps}};
    productions[F] = {{lparen, E, rparen}, {id}};

    PredictiveParser predictiveParser(productions, nonTerminals);
    predictiveParser.computeFirstSets();
    predictiveParser.computeFollowSets("E");
    predictiveParser.buildParsingTable();

    // Parse with error: id + + id (double plus)
    MockTokenProvider tokenProvider;
    tokenProvider.addToken("id", "x");
    tokenProvider.addToken("+", "+");
    tokenProvider.addToken("+", "+"); // Error: unexpected +
    tokenProvider.addToken("id", "y");
    tokenProvider.addEndMarker();

    ParserEngine engine(predictiveParser);
    auto result = engine.parse(tokenProvider.createProvider());

    std::cout << "Parsing 'id + + id' (with error):" << std::endl;
    std::cout << "Success: " << (result.success ? "YES" : "NO") << std::endl;

    std::cout << "\nErrors detected:" << std::endl;
    for (const auto &error : result.errors)
    {
        std::cout << "  " << error << std::endl;
    }

    assert(!result.success);
    assert(!result.errors.empty());

    std::cout << "\n✓ Test 3 passed! (Errors correctly detected and recovered)" << std::endl;
}

void testMissingToken()
{
    std::cout << "\n=== Test 4: Missing Token Recovery ===" << std::endl;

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

    productions[E] = {{T, E_prime}};
    productions[E_prime] = {{plus, T, E_prime}, {eps}};
    productions[T] = {{F, T_prime}};
    productions[T_prime] = {{mult, F, T_prime}, {eps}};
    productions[F] = {{lparen, E, rparen}, {id}};

    PredictiveParser predictiveParser(productions, nonTerminals);
    predictiveParser.computeFirstSets();
    predictiveParser.computeFollowSets("E");
    predictiveParser.buildParsingTable();

    // Parse with missing closing paren: ( id + id
    MockTokenProvider tokenProvider;
    tokenProvider.addToken("(", "(");
    tokenProvider.addToken("id", "a");
    tokenProvider.addToken("+", "+");
    tokenProvider.addToken("id", "b");
    // Missing )
    tokenProvider.addEndMarker();

    ParserEngine engine(predictiveParser);
    auto result = engine.parse(tokenProvider.createProvider());

    std::cout << "Parsing '( id + id' (missing closing paren):" << std::endl;
    std::cout << "Success: " << (result.success ? "YES" : "NO") << std::endl;

    std::cout << "\nErrors detected:" << std::endl;
    for (const auto &error : result.errors)
    {
        std::cout << "  " << error << std::endl;
    }

    assert(!result.success);
    std::cout << "\n✓ Test 4 passed! (Missing token detected)" << std::endl;
}

void testEmptyInput()
{
    std::cout << "\n=== Test 5: Empty Input ===" << std::endl;

    // Grammar that accepts epsilon: S -> a | ε
    std::map<GrammarSymbol, std::vector<std::vector<GrammarSymbol>>> productions;
    std::set<GrammarSymbol> nonTerminals;

    GrammarSymbol S = GrammarSymbol::nonTerminal("S");
    GrammarSymbol a = GrammarSymbol::terminal("a");
    GrammarSymbol eps = GrammarSymbol::epsilon();

    nonTerminals = {S};
    productions[S] = {{a}, {eps}};

    PredictiveParser predictiveParser(productions, nonTerminals);
    predictiveParser.computeFirstSets();
    predictiveParser.computeFollowSets("S");
    predictiveParser.buildParsingTable();

    // Parse empty input
    MockTokenProvider tokenProvider;
    tokenProvider.addEndMarker();

    ParserEngine engine(predictiveParser);
    auto result = engine.parse(tokenProvider.createProvider());

    std::cout << "Parsing empty input:" << std::endl;
    std::cout << "Success: " << (result.success ? "YES" : "NO") << std::endl;

    std::cout << "\nDerivation:" << std::endl;
    for (const auto &step : result.derivation)
    {
        std::cout << "  " << step << std::endl;
    }

    assert(result.success);
    std::cout << "\n✓ Test 5 passed!" << std::endl;
}

int main()
{
    std::cout << "========================================" << std::endl;
    std::cout << "  Parser Engine Tests" << std::endl;
    std::cout << "========================================" << std::endl;

    testSimpleExpressionParsing();
    testParenthesizedExpression();
    testErrorRecovery();
    testMissingToken();
    testEmptyInput();

    std::cout << "\n========================================" << std::endl;
    std::cout << "  All Parser Engine tests completed!" << std::endl;
    std::cout << "========================================" << std::endl;

    return 0;
}
