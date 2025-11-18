#include <iostream>
#include "LexicalAnalyzerGenerator/NFA.cpp"
#include "LexicalAnalyzerGenerator/DFA.cpp"
#include "LexicalAnalyzerGenerator/NfaToDfaConverter.cpp"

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

    std::cout << "NFA structure:" << std::endl;
    nfa1.print();
    
    NfaToDfaConverter converter(nfa1);
    auto dfa = converter.getDfa();
    std::cout << "DFA Conversion: " << std::endl;
    std::cout << "DFA States: " << dfa.getStateCount() << std::endl;
    // Expected: 3

    std::cout << "DFA structure:" << std::endl;
    dfa.print();

    auto minimalDfa = converter.getMinimalDfa();
    std::cout << "Minimal DFA: " << std::endl;
    std::cout << "Minimal DFA States: " << minimalDfa.getStateCount() << std::endl;
    // Expected: 3
    
    std::cout << "Minimal DFA structure:" << std::endl;
    minimalDfa.print();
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

    std::cout << "NFA structure:" << std::endl;
    nfa1.print();

    NfaToDfaConverter converter(nfa1);
    auto dfa = converter.getDfa();

    std::cout << "DFA Conversion: " << std::endl;
    std::cout << "DFA States: " << dfa.getStateCount() << std::endl;
    // Expected: 3

    std::cout << "DFA structure:" << std::endl;
    dfa.print();

    auto minimalDfa = converter.getMinimalDfa();
    std::cout << "Minimal DFA: " << std::endl;
    std::cout << "Minimal DFA States: " << minimalDfa.getStateCount() << std::endl;
    // Expected: 2
    
    std::cout << "Minimal DFA structure:" << std::endl;
    minimalDfa.print();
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

    NfaToDfaConverter converter(nfa);
    auto dfa = converter.getDfa();

    std::cout << "DFA Conversion: " << std::endl;
    std::cout << "DFA States: " << dfa.getStateCount() << std::endl;
    // Expected: 1

    std::cout << "DFA structure:" << std::endl;
    dfa.print();

    auto minimalDfa = converter.getMinimalDfa();
    std::cout << "Minimal DFA: " << std::endl;
    std::cout << "Minimal DFA States: " << minimalDfa.getStateCount() << std::endl;
    // Expected: 1
    
    std::cout << "Minimal DFA structure:" << std::endl;
    minimalDfa.print();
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

    NfaToDfaConverter converter(nfa);
    auto dfa = converter.getDfa();

    std::cout << "DFA Conversion: " << std::endl;
    std::cout << "DFA States: " << dfa.getStateCount() << std::endl;
    // Expected: 2

    std::cout << "DFA structure:" << std::endl;
    dfa.print();

    auto minimalDfa = converter.getMinimalDfa();
    std::cout << "Minimal DFA: " << std::endl;
    std::cout << "Minimal DFA States: " << minimalDfa.getStateCount() << std::endl;
    // Expected: 1
    
    std::cout << "Minimal DFA structure:" << std::endl;
    minimalDfa.print();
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

    std::cout << "NFA structure:" << std::endl;
    nfa_a.print();

    NfaToDfaConverter converter(nfa_a);
    auto dfa = converter.getDfa();

    std::cout << "DFA Conversion: " << std::endl;
    std::cout << "DFA States: " << dfa.getStateCount() << std::endl;
    // Expected: 2
    
    std::cout << "DFA structure:" << std::endl;
    dfa.print();

    auto minimalDfa = converter.getMinimalDfa();
    std::cout << "Minimal DFA: " << std::endl;
    std::cout << "Minimal DFA States: " << minimalDfa.getStateCount() << std::endl;
    // Expected: 2
    
    std::cout << "Minimal DFA structure:" << std::endl;
    minimalDfa.print();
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