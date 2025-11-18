#ifndef NFA_TO_DFA_CONVERTER_H
#define NFA_TO_DFA_CONVERTER_H

#include "NFA.cpp"
#include "DFA.cpp"
#include <vector>
#include <unordered_set>
#include <algorithm>

class NfaToDfaConverter
{
private:
    NFA nfa_;
    DFA dfa_;
    DFA minimalDfa_;
    std::unordered_set<std::shared_ptr<State>> startState_;
    std::vector<std::shared_ptr<State>> states_;

public:
    NfaToDfaConverter(const NFA input_nfa) : nfa_(input_nfa)
    {
        convertNfaToDfa();
    }

    DFA getDfa()
    {
        return dfa_;
    }
    
    DFA getMinimalDfa()
    {
        minimizeDfa();
        return minimalDfa_;
    }


private:
    void convertNfaToDfa()
    {
        getStartState();
        
        std::unordered_set<char> inputs = getAllInputs();
        
        createDfa(inputs);      
    }

    void getStartState()
    {
        auto startStates = nfa_.getStartStates();
        for(auto state : startStates)
        {
            auto epClosure = state->getEpsilonClosure();
            startState_.insert(epClosure.begin(), epClosure.end());
        }
    }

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
                else
                {
                    std::string newStateName = getStateName(std::find(visited.begin(), visited.end(), epsilonAddedStates) - visited.begin(), epsilonAddedStates);
                    newDfaState = findStateByName(newStateName);
                }
                currentDfaState->addTransition(input, newDfaState);
            }
        }
    }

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

    bool isAccepting(std::unordered_set<std::shared_ptr<State>> s)
    {
        bool accepting = false;
        for (auto state : s)
        {
            accepting |= state->isAcceptingState();
        }
        return accepting;
    }
    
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

    void minimizeDfa()
    {
        minimalDfa_ = dfa_;
    }
};

#endif // NFA_TO_DFA_CONVERTER_H