#ifndef DFA_H
#define DFA_H

#include "FiniteAutomaton.cpp"
#include <memory>
#include <set>
#include <string>

/**
 * @class DFA
 * @brief Represents a Deterministic Finite Automaton with regex operations
 *
 * This class provides a high-level interface for DFAs.
 */
class DFA
{
private:
    FiniteAutomaton automaton_;

public:
    DFA() = default;

    explicit DFA(const FiniteAutomaton &automaton)
        : automaton_(automaton) {}

    DFA &createFromLiteral(char literal)
    {
        automaton_.createLiteralAutomaton(literal);
        return *this;
    }

    DFA &createFromString(const std::string &word)
    {
        automaton_.createStringAutomaton(word);
        return *this;
    }

    void print(const std::string& filename = "automaton_output.txt") const
    {
        automaton_.printAutomaton(filename);
    }
    
    int getStateCount() const
    {
        return automaton_.getStateCount();
    }

    void addStartState(const std::shared_ptr<State> &state)
    {
        automaton_.addStartState(state);
    }

    void addEndState(const std::shared_ptr<State> &state)
    {
        automaton_.addEndState(state);
    }

    std::set<std::shared_ptr<State>> getStartStates() const
    {
        return automaton_.getStartStates();
    }

    std::set<std::shared_ptr<State>> getEndStates() const
    {
        return automaton_.getEndStates();
    }

    void clearStartStates()
    {
        automaton_.clearStartStates();
    }

    void clearEndStates()
    {
        automaton_.clearEndStates();
    }
};

#endif // DFA_H