#ifndef NFA_TO_DFA_CONVERTER_H
#define NFA_TO_DFA_CONVERTER_H

#include "NFA.cpp"
#include "DFA.cpp"
#include <vector>
#include <unordered_set>
#include <algorithm>
#include <numeric>
#include "utils/StringUtils.cpp"
#include <map>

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
    std::unordered_map<std::string, int> tokenPriorities_;

    // Output DFA and Optimized DFA
    DFA dfa_;
    DFA minimalDfa_;
    
    // NFA Combined Start State
    std::set<std::shared_ptr<State>> startState_;
    // DFA states after being renamed (either with id + accepting state or id only)
    std::vector<std::shared_ptr<State>> states_;

public:
    /**
     * @brief Initializes a converter instance with a given NFA
     * and generates the corrsponding DFA.
     * @param inputNfa NFA to be converted
     */
    NfaToDfaConverter(const NFA inputNfa, std::unordered_map<std::string, int> tokenPriorities): 
        nfa_(inputNfa),
        tokenPriorities_(tokenPriorities)
    {
        normalizeTokenPriorities();
        convertNfaToDfa();
    }

    NfaToDfaConverter(const NFA inputNfa): nfa_(inputNfa)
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
     * @brief Normalizes token priorities to ensure
     * they are unique and sequential starting from 0.
     */
    void normalizeTokenPriorities()
    {
        std::unordered_map<std::string, int> normalizedPriorities;
        for (auto &[name, pr] : tokenPriorities_) {
            normalizedPriorities[StringUtils::unescape(name)] = pr;
        }

        tokenPriorities_ = normalizedPriorities;

    }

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
        std::queue<std::set<std::shared_ptr<State>>> stateQueue;
        // Index in visited represents the state id, that is the new state name
        std::vector<std::set<std::shared_ptr<State>>> visited;

        stateQueue.push(startState_);
        visited.push_back(startState_);

        std::shared_ptr<State> s = std::make_shared<State>(generateStateName(0, startState_), isAccepting(startState_));
        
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
            std::string stateName = generateStateName(std::find(visited.begin(), visited.end(), currentState) - visited.begin(), currentState);
            auto currentDfaState = findStateByName(states_, stateName);
            
            // Process all inputs
            for(char input : inputs)
            {
                std::set<std::shared_ptr<State>> transitionedStates;
                std::set<std::shared_ptr<State>> epsilonAddedStates;
                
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
                    newDfaState = std::make_shared<State>(generateStateName(visited.end() - visited.begin() - 1, epsilonAddedStates), isAccepting(epsilonAddedStates));
                    // Add to States
                    states_.push_back(newDfaState);

                    // Add to End if accepting
                    if(isAccepting(epsilonAddedStates))
                        dfa_.addEndState(newDfaState);
                }
                // Existing State
                else
                {
                    std::string newStateName = generateStateName(std::find(visited.begin(), visited.end(), epsilonAddedStates) - visited.begin(), epsilonAddedStates);
                    newDfaState = findStateByName(states_, newStateName);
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
    std::shared_ptr<State> findStateByName(std::vector<std::shared_ptr<State>> states, std::string stateName)
    {
        for(auto s : states)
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
    bool isAccepting(std::set<std::shared_ptr<State>> s)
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
    std::string generateStateName(int id, std::set<std::shared_ptr<State>> s)
    {
        if(!isAccepting(s)) return std::to_string(id);

        std::string name;
        
        int max_priority = INT8_MAX;
        for (auto state : s)
        {
            if(state->isAcceptingState() && tokenPriorities_.find(state->getName()) != tokenPriorities_.end())
            {
                int priority = tokenPriorities_[state->getName()];
                if(priority < max_priority)
                {
                    max_priority = priority;
                    name = std::to_string(id) + " " + state->getName();
                }
            }
        }
        return name;
    }

    /**
     * @brief Optimizes the DFA using HopCroft's Algorithm
     * 
     * @paragraph Gets Initial states as sets, then iteritavely
     * split sets based on differnece of input matching to set id.
     * Finally, generates a minimal DFA from the sets. 
     */
    void minimizeDfa()
    {
        std::vector<std::set<std::shared_ptr<State>>> initial = getInitialSplit();
        std::vector<std::set<std::shared_ptr<State>>> prev, current;

        std::unordered_set<char> inputs = getAllInputs();
        
        prev = initial;
        current = splitSets(prev, inputs);

        // Iterate on splitting
        while(prev.size() != current.size())
        {
            prev = current;
            current = splitSets(prev, inputs);
        }

        // If same size, don't create a new DFA
        // std::cout << "Minimized Size: " << current.size() << " DFA Size: " << dfa_.getStateCount() << std::endl;
        if(current.size() == dfa_.getStateCount())
        {
            minimalDfa_ = dfa_;
            return;
        }
        
        // Create Minimal DFA
        minimalDfa_ = createMinimalDfa(current, inputs);
    }

    /**
     * @brief Generates the initial split of states into
     * 2 sets, accepting and non-accepting.
     * 
     * @return vector of sets, having only 2 sets
     */
    std::vector<std::set<std::shared_ptr<State>>> getInitialSplit()
    {
        std::map<std::string, std::set<std::shared_ptr<State>>> sets;
        std::vector<std::set<std::shared_ptr<State>>> cleanedSet;

        for(auto s : states_)
        {
            sets[getAlphaString(s->getName())].insert(s);
        }

        for(auto s : sets){
            if(s.second.empty()) continue;
            cleanedSet.push_back(s.second);
        }

        return cleanedSet;
    }

    std::string getAlphaString(std::string s)
    {
        int i = 0;
        while(s[i] >= '0' && s[i] <= '9' || s[i] == ' ') i +=1;

        return s.substr(i);
    }
    /**
     * @brief Splits each set into a number of sets according to HopCroft Algorithm
     * For each state in a set, generate a string of sets ids for transitions on
     * each input character, then for each state in a set compare these strings
     * if they match, then they are splitted in the same set. 
     * @param sets A vector of sets each to be splitted, up to a minimal
     * @param inputs All possible inputs
     * 
     * @return Vector of splitted sets with size >= previous vectors
     */
    std::vector<std::set<std::shared_ptr<State>>> splitSets(std::vector<std::set<std::shared_ptr<State>>> sets, std::unordered_set<char> inputs)
    {
        std::vector<std::set<std::shared_ptr<State>>> newSets;

        // for(char input: inputs) std::cout << input;
        // std::cout << std::endl;
        
        // std::cout << "Sets Size: " << sets.size() << std::endl; 
        for(auto set_ : sets)
        {
            std::vector<std::string> setTransitions;
            for(auto state : set_)
            {
                std::string stateSetTransition = "";
                for(char input : inputs)
                {
                    auto newState = state->move(input);
                    
                    // Handle phi transition
                    if(newState.empty())
                    {
                        stateSetTransition += "-1";
                        continue;
                    }
                    // Find set id of newState
                    for(int i = 0; i < sets.size(); i++)
                    {
                        const auto searchSet = sets[i]; 
                        if(std::find(searchSet.begin(), searchSet.end(), *newState.begin()) == searchSet.end()) continue;
                        stateSetTransition += std::to_string(i);
                        break;
                    }
                }
                setTransitions.push_back(stateSetTransition);
            }

            // Compare Set Transitions of the set and split accordingly
            std::vector<std::set<std::shared_ptr<State>>> intermediateSets;
            std::vector<bool> added(set_.size(), false);
            int idx = 0;

            while(!std::reduce(added.begin(), added.end(), true, std::logical_and<bool>()) && idx < set_.size())
            {
                // Create a new empty set
                std::set<std::shared_ptr<State>> s;

                while(added[idx]) idx++;

                std::string key = setTransitions[idx];
                // std::cout << "State Index: " << idx << std::endl;
                // std::cout << "State Key: " << key << std::endl;
                auto v_it = std::find(setTransitions.begin(), setTransitions.end(), key);

                // Add all similar states to this set s
                std::set<std::shared_ptr<State>>::iterator set_it;
                while (v_it != setTransitions.end())
                {
                    set_it = set_.begin();
                    int j = v_it - setTransitions.begin();
                    
                    std::advance(set_it, j);
                    
                    s.insert(*set_it);
                    added[j] = true;

                    ++v_it;
                    v_it = std::find(v_it, setTransitions.end(), key);
                }
                // std::cout << "Set Size: " << s.size() << std::endl;
                intermediateSets.push_back(s);
            }
            // std::cout << "Intermediate Sets Size: " << intermediateSets.size() << std::endl; 
            newSets.insert(newSets.end(), intermediateSets.begin(), intermediateSets.end());
        }

        return newSets;
    }

    /**
     * @brief creates a minimal DFA composed of a state per set
     * For each set, gets the transition on each input, then 
     * adds the start and end states for the minimal dfa.
     * @param sets The minimal Sets
     * @param inputs All possible inputs
     * 
     * @return Constructed Minmial DFA
     */
    DFA createMinimalDfa(std::vector<std::set<std::shared_ptr<State>>> sets, std::unordered_set<char> inputs)
    {
        DFA dfa;
        std::vector<std::shared_ptr<State>> minimizedStates;
        std::string startStateName = states_[0]->getName();

        int startStateSetIdx = findStateSetByName(sets, startStateName);

        int set_idx = -1;
        for(auto set_ : sets)
        {
            set_idx += 1;
            
            std::string minimialStateName = generateMinimalStateName(set_idx, set_);
            auto minimalState = findStateByName(minimizedStates, minimialStateName);
            if(!minimalState)
            {
                minimalState = std::make_shared<State>(minimialStateName, isAccepting(set_));
                if(minimalState->isAcceptingState()) dfa.addEndState(minimalState);
                minimizedStates.push_back(minimalState);
            }

            auto state = *set_.begin();
            
            for(char input : inputs)
            {
                auto newState = state->move(input);

                // Handle phi transition
                if(newState.empty())
                {
                    continue;
                }
                // Find set id of newState
                int transitionStateIdx;
                for(int i = 0; i < sets.size(); i++)
                {
                    auto searchSet = sets[i]; 
                    if(std::find(searchSet.begin(), searchSet.end(), *newState.begin()) == searchSet.end()) continue;
                    transitionStateIdx = i;
                    break;
                }
                std::string transitionStateName = generateMinimalStateName(transitionStateIdx, sets[transitionStateIdx]);
                auto transitionState = findStateByName(minimizedStates, transitionStateName);
                if(!transitionState)
                {
                    transitionState = std::make_shared<State>(transitionStateName, isAccepting(sets[transitionStateIdx]));
                    if(transitionState->isAcceptingState()) dfa.addEndState(transitionState);
                    minimizedStates.push_back(transitionState);
                }
                minimalState->addTransition(input, transitionState);
            }
            // for(auto transition : minimalState->getTransitions())
            // {
                // auto e = transition.second;
                // std::cout << transition.first << " " << (*e.begin())->getName() << std::endl;
            // }
        }
        // std::cout << "Minimized States Size: " << minimizedStates.size() << std::endl;
        dfa.addStartState(minimizedStates[startStateSetIdx]);
        return dfa;
    }

    /**
     * @brief Genrates the name of the Minimal state
     * 
     * @return State name, that is either id or id + accepting name
     */
    std::string generateMinimalStateName(int id, std::set<std::shared_ptr<State>> s)
    {
        if(!isAccepting(s)) return std::to_string(id);

        std::string name;

        int max_priority = INT8_MAX;
        for (auto state : s)
        {
            if(state->isAcceptingState())
            {
                std::string stateName = getAlphaString(state->getName());
                int priority = tokenPriorities_[stateName];
                if(priority < max_priority)
                {
                    max_priority = priority;
                    name = std::to_string(id) + " " + stateName;
                }
            }
        }
        return name;
    }

    /**
     * @brief Finds the start state set Id, given its name
     * 
     * @return setId of the start state
     */
    int findStateSetByName(std::vector<std::set<std::shared_ptr<State>>> sets, std::string name)
    {
        for(int i = 0; i < sets.size(); i++)
        {
            auto set_ = sets[i];
            for(auto state : set_)
            {
                if(state->getName() == name) return i;
            }
        }
        return -1;
    }


};

#endif // NFA_TO_DFA_CONVERTER_H