#include <iostream>
#include "LexicalAnalyzerGenerator/NFA.cpp"

void testConcatenation()
{
    std::cout << "=== Testing Concatenation (%) ===" << std::endl;

    NFA nfa1;
    char a = 'a';
    nfa1.createFromLiteral(a);

    NFA nfa2;
    char b = 'b';
    nfa2.createFromLiteral(b);

    nfa1 % nfa2; // Concatenate: ab

    std::cout << "States after concatenation: " << nfa1.getStateCount() << std::endl;
    // Expected: 4 (2 from each NFA)

    std::cout << "NFA structure:" << std::endl;
    nfa1.print();
}

void testAlternation()
{
    std::cout << "\n=== Testing Alternation (|) ===" << std::endl;

    NFA nfa1;
    char a = 'a';
    nfa1.createFromLiteral(a);

    NFA nfa2;
    char b = 'b';
    nfa2.createFromLiteral(b);

    nfa1 | nfa2; // Union: a|b

    std::cout << "States after union: " << nfa1.getStateCount() << std::endl;
    // Expected: 4

    std::cout << "Start states: " << nfa1.getStartStates().size() << std::endl;
    // Expected: 2

    std::cout << "NFA structure:" << std::endl;
    nfa1.print();
}

void testKleeneClosure()
{
    std::cout << "\n=== Testing Kleene Closure (*) ===" << std::endl;

    NFA nfa;
    char a = 'a';
    nfa.createFromLiteral(a);

    *nfa; // a*

    std::cout << "NFA structure:" << std::endl;
    nfa.print();
}

void testPositiveClosure()
{
    std::cout << "\n=== Testing Positive Closure (+) ===" << std::endl;

    NFA nfa;
    char a = 'a';
    nfa.createFromLiteral(a);

    +nfa; // a+

    std::cout << "NFA structure:" << std::endl;
    nfa.print();
}

void testComplexExpression()
{
    std::cout << "\n=== Testing Complex Expression: (a|b)*c ===" << std::endl;

    // Create a|b
    NFA nfa_a;
    char a = 'a';
    nfa_a.createFromLiteral(a);

    NFA nfa_b;
    char b = 'b';
    nfa_b.createFromLiteral(b);

    nfa_a | nfa_b; // a|b

    // Apply Kleene star
    *nfa_a; // (a|b)*

    // Create c
    NFA nfa_c;
    char c = 'c';
    nfa_c.createFromLiteral(c);

    // Concatenate
    nfa_a % nfa_c; // (a|b)*c

    std::cout << "Final states: " << nfa_a.getStateCount() << std::endl;
    std::cout << "NFA structure:" << std::endl;
    nfa_a.print();
}

int main()
{
    testConcatenation();
    testAlternation();
    testKleeneClosure();
    testPositiveClosure();
    testComplexExpression();
    return 0;
}