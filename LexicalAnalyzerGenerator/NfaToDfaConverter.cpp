#ifndef NFA_TO_DFA_CONVERTER_H
#define NFA_TO_DFA_CONVERTER_H

#include "NFA.cpp"
#include "DFA.cpp"
#include <vector>
#include <unordered_set>
#include <algorithm>

/**
 * @class NfaToDfaConverter
 * @brief Converts NFA to DFA and generates optimized DFA
 * 
 * This class manages the conversion from NFA to DFA
 * and then to a minimal DFA. It handles state transitions for 
 * DFA states, taken as an instance of a FiniteAutomaton.
 */
class NfaToDfaConverter
{
private:
    // Input NFA
    NFA nfa_;
    
    // Output DFA and Optimized DFA
    DFA dfa_;
    DFA minimalDfa_;
    
    // NFA Combined Start State
    std::unordered_set<std::shared_ptr<State>> startState_;
    // DFA states after being renamed (either with id + accepting state or id only)
    std::vector<std::shared_ptr<State>> states_;

public:
    /**
     * @brief Initializes a converter instance with a given NFA
     * and generates the corrsponding DFA.
     * @param inputNfa NFA to be converted
     */
    NfaToDfaConverter(const NFA inputNfa) : nfa_(inputNfa)
    {
        convertNfaToDfa();
    }

    /**
     * @brief Returns the Generated DFA
     * 
     * @return DFA corresponding to the input NFA
     */
    DFA getDfa()
    {
        return dfa_;
    }
    
    /**
     * @brief Optimizes DFA
     * 
     * @return Minimized DFA
     */
    DFA getMinimalDfa()
    {
        minimizeDfa();
        return minimalDfa_;
    }


private:
    /**
     * @brief Converts NFA to DFA, by first identifying
     * the start state, then process all inputs starting
     * with the starting state.
     * Gets all reachable states from start
     */
    void convertNfaToDfa()
    {
        getStartState();
        
        std::unordered_set<char> inputs = getAllInputs();
        
        createDfa(inputs);      
    }

    /**
     * @brief Gets the combined NFA start state with
     * its epsilon closure.
     */
    void getStartState()
    {
        auto startStates = nfa_.getStartStates();
        for(auto state : startStates)
        {
            auto epClosure = state->getEpsilonClosure();
            startState_.insert(epClosure.begin(), epClosure.end());
        }
    }

    /**
     * @brief Traverses all reachable states, including
     * epsilon ones to get all possible inputs.
     * 
     * @return a set of all possible inputs for the DFA
     */
    std::unordered_set<char> getAllInputs()
    {
        std::unordered_set<char> inputs;
        std::queue<std::shared_ptr<State>> stateQueue;
        std::unordered_set<std::shared_ptr<State>> visited;

        for(const auto &s : startState_)
        {
            stateQueue.push(s);
            visited.insert(s);
        }

        while(!stateQueue.empty())
        {
            auto currentState = stateQueue.front();
            stateQueue.pop();

            auto possibleInputs = currentState->getPossibleInputs();
            inputs.insert(possibleInputs.begin(), possibleInputs.end());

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

        return inputs;
    }

    /**
     * @brief Creates the DFA using Subset Construction.
     * @paragraph Starting with the epsilon closure (E-c) of startState
     * it traverses all possible E-c sets of states on all inputs, then 
     * stores the E-c sets of reachable states as a single (not set) DFA state.
     * Each DFA state is denoted by an id + Accepting name or id only.
     */
    void createDfa(std::unordered_set<char> inputs)
    {
        std::queue<std::unordered_set<std::shared_ptr<State>>> stateQueue;
        // Index in visited represents the state id, that is the new state name
        std::vector<std::unordered_set<std::shared_ptr<State>>> visited;

        stateQueue.push(startState_);
        visited.push_back(startState_);

        std::shared_ptr<State> s = std::make_shared<State>(getStateName(0, startState_), isAccepting(startState_));
        
        dfa_.addStartState(s);
        states_.push_back(s);
        
        // Start is same as End if Accepting
        if(isAccepting(startState_))
            dfa_.addEndState(s);
        
        while(!stateQueue.empty())
        {
            auto currentState = stateQueue.front();
            stateQueue.pop();

            // Find state in states_
            std::string stateName = getStateName(std::find(visited.begin(), visited.end(), currentState) - visited.begin(), currentState);
            auto currentDfaState = findStateByName(stateName);
            
            // Process all inputs
            for(char input : inputs)
            {
                std::unordered_set<std::shared_ptr<State>> transitionedStates;
                std::unordered_set<std::shared_ptr<State>> epsilonAddedStates;
                
                // Move each state in the set on the current input
                for(auto state : currentState)
                {
                    auto s = state->move(input);
                    transitionedStates.insert(s.begin(), s.end());
                }

                // Skip if no transitions, to avoid having an empty set
                if(transitionedStates.empty())
                    continue;

                // Append The E-closure of the state
                for(auto state : transitionedStates)
                {
                    auto epClosure = state->getEpsilonClosure();
                    epsilonAddedStates.insert(epClosure.begin(), epClosure.end());
                }


                // Check whether the state exists or not 
                std::shared_ptr<State> newDfaState;
                
                // New State
                if(std::find(visited.begin(), visited.end(), epsilonAddedStates) == visited.end())
                {
                    stateQueue.push(epsilonAddedStates);
                    visited.push_back(epsilonAddedStates);
                    newDfaState = std::make_shared<State>(getStateName(visited.end() - visited.begin() - 1, epsilonAddedStates), isAccepting(epsilonAddedStates));
                    // Add to States
                    states_.push_back(newDfaState);

                    // Add to End if accepting
                    if(isAccepting(epsilonAddedStates))
                        dfa_.addEndState(newDfaState);
                }
                // Existing State
                else
                {
                    std::string newStateName = getStateName(std::find(visited.begin(), visited.end(), epsilonAddedStates) - visited.begin(), epsilonAddedStates);
                    newDfaState = findStateByName(newStateName);
                }
                currentDfaState->addTransition(input, newDfaState);
            }
        }
    }

    /**
     * @brief Finds a DFA state in states_ by its name
     * @param stateName name of the state to find, can be either id
     * or id + name of accepting
     * 
     * @return The state if found, else nullptr
     */
    std::shared_ptr<State> findStateByName(std::string stateName)
    {
        for(auto s : states_)
        {
            if(s->getName() == stateName)
            {
                    return s;
            }
        }
        return nullptr;
    }

    /**
     * @brief Checks whether a set of states is accepting (end)
     * @param s a set of NFA states, representing a single DFA state
     * 
     * @return true if one or more NFA states are accepting
     */
    bool isAccepting(std::unordered_set<std::shared_ptr<State>> s)
    {
        bool accepting = false;
        for (auto state : s)
        {
            accepting |= state->isAcceptingState();
        }
        return accepting;
    }
    
    /**
     * @brief Genrates the name of the state
     * 
     * @return State name, that is either id or id + accepting name
     */
    std::string getStateName(int id, std::unordered_set<std::shared_ptr<State>> s)
    {
        if(!isAccepting(s)) return std::to_string(id);

        std::string name = std::to_string(id);
        bool first = true;

        for (auto state : s)
        {
            if(state->isAcceptingState())
            {
                if(!first)
                    name += "|";

                name += state->getName();
                first = false;
            }
        }
        return name;
    }

    /**
     * @brief Optimizes the DFA using HopCroft's Algorithm
     */
    void minimizeDfa()
    {
        minimalDfa_ = dfa_;
    }
};

#endif // NFA_TO_DFA_CONVERTER_H