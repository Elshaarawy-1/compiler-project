#ifndef FINITE_AUTOMATON_H
#define FINITE_AUTOMATON_H

#include <string>
#include <memory>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <stack>
#include <queue>
#include <vector>
#include <iostream>
#include <fstream>

class State : public std::enable_shared_from_this<State>
{
private:
    bool isAccepted_;
    std::string name_;
    std::unordered_map<char, std::set<std::shared_ptr<State>>> transitions_;
    std::set<std::shared_ptr<State>> epsilonTransitions_;
    std::unordered_set<std::shared_ptr<State>> epsilonClosure_;

    bool calculatedEpsilonClosure_ = false;

public:
    State() : isAccepted_(false) {}

    explicit State(bool isAccepted) : isAccepted_(isAccepted) {}

    State(const std::string &name, bool isAccepted)
        : name_(name), isAccepted_(isAccepted) {}

    void addTransition(char input, const std::shared_ptr<State> &nextState)
    {
        transitions_[input].insert(nextState);
    }

    void addEpsilonTransition(const std::shared_ptr<State> &nextState)
    {
        epsilonTransitions_.insert(nextState);
        calculatedEpsilonClosure_ = false;
    }

    void makeAccepted()
    {
        isAccepted_ = true;
    }

    void makeNonAccepted()
    {
        isAccepted_ = false;
    }

    bool isAcceptingState() const
    {
        return isAccepted_;
    }

    void setName(const std::string &name)
    {
        name_ = name;
    }

    std::string getName() const
    {
        return name_;
    }

    std::set<std::shared_ptr<State>> move(char input) const
    {
        auto it = transitions_.find(input);
        if (it == transitions_.end())
            return {};

        return it->second;
    }

    std::set<std::shared_ptr<State>> getEpsilonTransitions() const
    {
        return epsilonTransitions_;
    }

    std::unordered_set<std::shared_ptr<State>> getEpsilonClosure()
    {
        if (!calculatedEpsilonClosure_)
            calculateEpsilonClosure();
        return shared_from_this()->epsilonClosure_;
    }

    void calculateEpsilonClosure()
    {
        std::unordered_set<std::shared_ptr<State>> closure;
        std::stack<std::shared_ptr<State>> stateStack;

        stateStack.push(shared_from_this());

        while (!stateStack.empty())
        {
            auto currentState = stateStack.top();
            stateStack.pop();

            closure.insert(currentState);

            for (const auto &state : currentState->epsilonTransitions_)
                if (closure.find(state) == closure.end())
                    stateStack.push(state);
        }

        shared_from_this()->epsilonClosure_ = closure;
    }

    std::unordered_map<char, std::set<std::shared_ptr<State>>> getTransitions() const
    {
        return transitions_;
    }

    std::set<char> getPossibleInputs() const
    {
        std::set<char> possibleInputs;
        for (const auto &[character, states] : transitions_)
            possibleInputs.insert(character);
        return possibleInputs;
    }
};

class FiniteAutomaton
{
private:
    std::set<std::shared_ptr<State>> startStates_;
    std::set<std::shared_ptr<State>> endStates_;

public:
    void createLiteralAutomaton(char literal)
    {
        auto start = std::make_shared<State>(false);
        auto end = std::make_shared<State>(false);
        start->addTransition(literal, end);
        startStates_.insert(start);
        endStates_.insert(end);
    }

    void createStringAutomaton(const std::string &word)
    {
        auto previous = std::make_shared<State>(false);
        startStates_.insert(previous);

        for (char c : word)
        {
            auto next = std::make_shared<State>(false);
            previous->addTransition(c, next);
            previous = next;
        }

        previous->setName(word);
        endStates_.insert(previous);
    }

    void addStartState(const std::shared_ptr<State> &state)
    {
        startStates_.insert(state);
    }

    void addEndState(const std::shared_ptr<State> &state)
    {
        endStates_.insert(state);
    }

    std::set<std::shared_ptr<State>> getStartStates() const
    {
        return startStates_;
    }

    std::set<std::shared_ptr<State>> getEndStates() const
    {
        return endStates_;
    }

    void clearStartStates()
    {
        startStates_.clear();
    }

    void clearEndStates()
    {
        endStates_.clear();
    }

    int getStateCount() const
    {
        std::unordered_set<std::shared_ptr<State>> visited;
        std::queue<std::shared_ptr<State>> stateQueue;

        // Initialize with all start states
        for (const auto &startState : startStates_)
        {
            stateQueue.push(startState);
            visited.insert(startState);
        }

        // BFS traversal
        while (!stateQueue.empty())
        {
            auto currentState = stateQueue.front();
            stateQueue.pop();

            // Process epsilon transitions
            for (const auto &epsilonState : currentState->getEpsilonTransitions())
                if (visited.insert(epsilonState).second)
                    stateQueue.push(epsilonState);

            // Process regular transitions
            for (const auto &[symbol, nextStates] : currentState->getTransitions())
                for (const auto &nextState : nextStates)
                    if (visited.insert(nextState).second)
                        stateQueue.push(nextState);
        }

        return static_cast<int>(visited.size());
    }

    void printAutomaton(const std::string& filename = "automaton_output.txt") const
    {
        std::ofstream outFile(filename);
        if (!outFile.is_open())
        {
            std::cerr << "Error: Could not open file " << filename << " for writing" << std::endl;
            return;
        }
    
        std::unordered_map<std::shared_ptr<State>, int> stateIds;
        std::queue<std::shared_ptr<State>> stateQueue;
        std::vector<std::shared_ptr<State>> acceptingStates;
        int idCounter = 0;

        // Assign IDs to start states and enqueue them
        for (const auto &startState : startStates_)
        {
            if (stateIds.find(startState) == stateIds.end())
            {
                stateIds[startState] = idCounter++;
                stateQueue.push(startState);
            }
        }

        // BFS traversal
        while (!stateQueue.empty())
        {
            auto currentState = stateQueue.front();
            stateQueue.pop();

            int currentId = stateIds[currentState];

            // Track accepting states
            if (currentState->isAcceptingState())
                acceptingStates.push_back(currentState);

            // Print epsilon transitions
            for (const auto &epsilonState : currentState->getEpsilonTransitions())
            {
                if (stateIds.find(epsilonState) == stateIds.end())
                {
                    stateIds[epsilonState] = idCounter++;
                    stateQueue.push(epsilonState);
                }
                outFile << currentId << " " << stateIds[epsilonState] << " ep" << std::endl;
            }

            // Print regular transitions
            for (const auto &[input, nextStates] : currentState->getTransitions())
            {
                for (const auto &nextState : nextStates)
                {
                    if (stateIds.find(nextState) == stateIds.end())
                    {
                        stateIds[nextState] = idCounter++;
                        stateQueue.push(nextState);
                    }
                    outFile << currentId << " " << stateIds[nextState] << " " << input << std::endl;
                }
            }
        }

        // Print accepting states
        outFile << "Acceptance states:" << std::endl;
        for (const auto &state : acceptingStates)
            outFile << stateIds[state] << " " << state->getName() << std::endl;
    
        outFile.close();
        std::cout << "Automaton output saved to " << filename << std::endl;
    }
};

#endif // FINITE_AUTOMATON_H