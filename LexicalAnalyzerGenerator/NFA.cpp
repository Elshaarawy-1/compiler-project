#ifndef NFA_H
#define NFA_H

#include "FiniteAutomaton.cpp"
#include <memory>
#include <set>
#include <string>

/**
 * @class NFA
 * @brief Represents a Nondeterministic Finite Automaton with regex operations
 *
 * This class provides a high-level interface for building and manipulating NFAs.
 * It supports standard regular expression operations through operator overloading:
 * - Alternation (|)
 * - Kleene closure (*)
 * - Positive closure (+)
 * - Concatenation (%)
 */
class NFA
{
private:
    FiniteAutomaton automaton_;

public:
    NFA() = default;

    explicit NFA(const FiniteAutomaton &automaton)
        : automaton_(automaton) {}

    NFA &createFromLiteral(char literal)
    {
        automaton_.createLiteralAutomaton(literal);
        return *this;
    }

    NFA &createFromString(const std::string &word)
    {
        automaton_.createStringAutomaton(word);
        return *this;
    }

    void print() const
    {
        automaton_.printAutomaton();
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

    /**
     * @brief Applies positive closure (one or more repetitions) to the NFA
     * @return Reference to this modified NFA
     *
     * Operator: A+ = AA*
     * Adds epsilon transitions from all end states back to all start states,
     * allowing the pattern to repeat one or more times.
     */
    NFA &operator+()
    {
        auto endStates = getEndStates();
        auto startStates = getStartStates();

        for (auto &endState : endStates)
            for (auto &startState : startStates)
                endState->addEpsilonTransition(startState);

        return *this;
    }

    /**
     * @brief Applies Kleene closure (zero or more repetitions) to the NFA
     * @return Reference to this modified NFA
     *
     * Operator: A*
     * Creates bidirectional epsilon transitions between start and end states,
     * allowing the pattern to repeat zero or more times.
     */
    NFA &operator*()
    {
        auto endStates = getEndStates();
        auto startStates = getStartStates();

        for (auto &endState : endStates)
        {
            for (auto &startState : startStates)
            {
                startState->addEpsilonTransition(endState);
                endState->addEpsilonTransition(startState);
            }
        }

        return *this;
    }

    /**
     * @brief Applies alternation (union) operation between two NFAs
     * @param other The NFA to combine with (right operand)
     * @return Reference to this modified NFA
     *
     * Operator: A | B
     * Combines both NFAs by merging their start and end states.
     * The resulting NFA accepts input accepted by either A or B.
     */
    NFA &operator|(NFA &other)
    {
        // Add all start states from other NFA
        for (auto startState : other.getStartStates())
            this->addStartState(startState);
        other.clearStartStates();

        // Add all end states from other NFA
        for (auto endState : other.getEndStates())
            this->addEndState(endState);
        other.clearEndStates();

        return *this;
    }

    /**
     * @brief Applies concatenation operation between two NFAs
     * @param other The NFA to concatenate with (right operand)
     * @return Reference to this modified NFA
     *
     * Operator: A % B (represents AB)
     * Connects the end states of this NFA to the start states of the other NFA
     * via epsilon transitions. The resulting NFA accepts input that is accepted
     * by A followed by input accepted by B.
     */
    NFA &operator%(NFA &other)
    {
        auto thisEndStates = this->getEndStates();
        auto otherStartStates = other.getStartStates();

        // Connect this NFA's end states to other NFA's start states
        for (auto &endState : thisEndStates)
            for (auto &startState : otherStartStates)
                endState->addEpsilonTransition(startState);

        // Update start and end states
        other.clearStartStates();
        this->clearEndStates();

        for (auto endState : other.getEndStates())
            this->addEndState(endState);

        return *this;
    }
};

#endif // NFA_H