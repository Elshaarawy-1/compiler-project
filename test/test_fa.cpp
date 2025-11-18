#include <iostream>
#include "LexicalAnalyzerGenerator/FiniteAutomaton.cpp"

void testLiteralAutomaton()
{
    std::cout << "=== Testing Literal Automaton ===" << std::endl;

    FiniteAutomaton fa;
    char literal = 'a';
    fa.createLiteralAutomaton(literal);

    std::cout << "States: " << fa.getStateCount() << std::endl;
    // Expected: 2 (start and end)

    std::cout << "Start states: " << fa.getStartStates().size() << std::endl;
    // Expected: 1

    std::cout << "End states: " << fa.getEndStates().size() << std::endl;
    // Expected: 1

    std::cout << "Automaton structure:" << std::endl;
    fa.printAutomaton();
}

void testStringAutomaton()
{
    std::cout << "\n=== Testing String Automaton ===" << std::endl;

    FiniteAutomaton fa;
    std::string word = "hello";
    fa.createStringAutomaton(word);

    std::cout << "States: " << fa.getStateCount() << std::endl;
    // Expected: 6 (one for each character + 1)

    std::cout << "Automaton structure:" << std::endl;
    fa.printAutomaton();
}

void testEpsilonClosure()
{
    std::cout << "\n=== Testing Epsilon Closure ===" << std::endl;

    auto state1 = std::make_shared<State>();
    auto state2 = std::make_shared<State>();
    auto state3 = std::make_shared<State>();

    state1->addEpsilonTransition(state2);
    state2->addEpsilonTransition(state3);

    auto closure = state1->getEpsilonClosure();
    std::cout << "Epsilon closure size: " << closure.size() << std::endl;
    // Expected: 3 (state1, state2, state3)
}

int main()
{
    testLiteralAutomaton();
    testStringAutomaton();
    testEpsilonClosure();
    return 0;
}