#ifndef DFA_SERIALIZER_H
#define DFA_SERIALIZER_H

#include "DFA.cpp"
#include <fstream>
#include <sstream>
#include <functional>
#include <filesystem>
#include <vector>
#include <unordered_map>

/**
 * @class DFASerializer
 * @brief Serializes and deserializes DFA to/from binary files for caching
 * 
 * This class provides functionality to save a minimal DFA to a binary file
 * and load it back, significantly speeding up subsequent runs when using
 * the same lexical rules. It uses a hash of the rules file to detect changes.
 */
class DFASerializer
{
private:
    static constexpr uint32_t MAGIC_NUMBER = 0x44464143; // "DFAC" in hex
    static constexpr uint32_t VERSION = 1;

public:
    /**
     * @brief Computes a hash of the lexical rules file content
     * @param filename Path to the lexical rules file
     * @return Hash value as a string
     */
    static std::string computeFileHash(const std::string& filename)
    {
        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open())
            return "";

        std::stringstream buffer;
        buffer << file.rdbuf();
        std::string content = buffer.str();
        
        // Use std::hash for simplicity (could use SHA256 for production)
        std::hash<std::string> hasher;
        size_t hashValue = hasher(content);
        
        return std::to_string(hashValue);
    }

    /**
     * @brief Gets the cache file path for a given rules file
     * @param rulesFile Path to the lexical rules file
     * @return Path to the cache file
     */
    static std::string getCacheFilePath(const std::string& rulesFile)
    {
        std::filesystem::path rulesPath(rulesFile);
        std::string cacheName = rulesPath.stem().string() + ".dfa.cache";
        return (rulesPath.parent_path() / cacheName).string();
    }

    /**
     * @brief Checks if a valid cache exists for the given rules file
     * @param rulesFile Path to the lexical rules file
     * @return true if valid cache exists, false otherwise
     */
    static bool hasCachedDFA(const std::string& rulesFile)
    {
        std::string cacheFile = getCacheFilePath(rulesFile);
        
        if (!std::filesystem::exists(cacheFile))
            return false;

        std::ifstream file(cacheFile, std::ios::binary);
        if (!file.is_open())
            return false;

        // Read and verify magic number
        uint32_t magic;
        file.read(reinterpret_cast<char*>(&magic), sizeof(magic));
        if (magic != MAGIC_NUMBER)
            return false;

        // Read and verify version
        uint32_t version;
        file.read(reinterpret_cast<char*>(&version), sizeof(version));
        if (version != VERSION)
            return false;

        // Read and verify hash
        uint32_t hashLen;
        file.read(reinterpret_cast<char*>(&hashLen), sizeof(hashLen));
        std::string storedHash(hashLen, '\0');
        file.read(&storedHash[0], hashLen);

        std::string currentHash = computeFileHash(rulesFile);
        
        return storedHash == currentHash;
    }

    /**
     * @brief Saves a DFA to a cache file
     * @param dfa The DFA to save
     * @param rulesFile Path to the lexical rules file (used for hash)
     * @param tokenPriorities Token priority map to save alongside DFA
     * @return true if save was successful
     */
    static bool saveDFA(const DFA& dfa, const std::string& rulesFile,
                        const std::unordered_map<std::string, int>& tokenPriorities)
    {
        std::string cacheFile = getCacheFilePath(rulesFile);
        std::ofstream file(cacheFile, std::ios::binary);
        
        if (!file.is_open())
            return false;

        // Write magic number and version
        file.write(reinterpret_cast<const char*>(&MAGIC_NUMBER), sizeof(MAGIC_NUMBER));
        file.write(reinterpret_cast<const char*>(&VERSION), sizeof(VERSION));

        // Write hash of rules file
        std::string hash = computeFileHash(rulesFile);
        uint32_t hashLen = static_cast<uint32_t>(hash.length());
        file.write(reinterpret_cast<const char*>(&hashLen), sizeof(hashLen));
        file.write(hash.c_str(), hashLen);

        // Collect all states via BFS
        std::vector<std::shared_ptr<State>> states;
        std::unordered_map<std::shared_ptr<State>, uint32_t> stateToId;
        
        collectStates(dfa, states, stateToId);

        // Write number of states
        uint32_t numStates = static_cast<uint32_t>(states.size());
        file.write(reinterpret_cast<const char*>(&numStates), sizeof(numStates));

        // Write each state
        for (const auto& state : states)
        {
            writeState(file, state, stateToId);
        }

        // Write start state ID
        auto startStates = dfa.getStartStates();
        uint32_t startStateId = startStates.empty() ? 0 : stateToId[*startStates.begin()];
        file.write(reinterpret_cast<const char*>(&startStateId), sizeof(startStateId));

        // Write end state IDs
        auto endStates = dfa.getEndStates();
        uint32_t numEndStates = static_cast<uint32_t>(endStates.size());
        file.write(reinterpret_cast<const char*>(&numEndStates), sizeof(numEndStates));
        for (const auto& endState : endStates)
        {
            uint32_t endStateId = stateToId[endState];
            file.write(reinterpret_cast<const char*>(&endStateId), sizeof(endStateId));
        }

        // Write token priorities
        uint32_t numPriorities = static_cast<uint32_t>(tokenPriorities.size());
        file.write(reinterpret_cast<const char*>(&numPriorities), sizeof(numPriorities));
        for (const auto& [token, priority] : tokenPriorities)
        {
            uint32_t tokenLen = static_cast<uint32_t>(token.length());
            file.write(reinterpret_cast<const char*>(&tokenLen), sizeof(tokenLen));
            file.write(token.c_str(), tokenLen);
            file.write(reinterpret_cast<const char*>(&priority), sizeof(priority));
        }

        file.close();
        return true;
    }

    /**
     * @brief Loads a DFA from a cache file
     * @param rulesFile Path to the lexical rules file
     * @param tokenPriorities Output parameter for token priorities
     * @return The loaded DFA
     */
    static DFA loadDFA(const std::string& rulesFile,
                       std::unordered_map<std::string, int>& tokenPriorities)
    {
        std::string cacheFile = getCacheFilePath(rulesFile);
        std::ifstream file(cacheFile, std::ios::binary);
        
        if (!file.is_open())
            throw std::runtime_error("Cannot open cache file: " + cacheFile);

        // Skip magic number, version, and hash (already verified)
        uint32_t magic, version, hashLen;
        file.read(reinterpret_cast<char*>(&magic), sizeof(magic));
        file.read(reinterpret_cast<char*>(&version), sizeof(version));
        file.read(reinterpret_cast<char*>(&hashLen), sizeof(hashLen));
        file.seekg(hashLen, std::ios::cur);

        // Read number of states
        uint32_t numStates;
        file.read(reinterpret_cast<char*>(&numStates), sizeof(numStates));

        // Create all states first
        std::vector<std::shared_ptr<State>> states(numStates);
        for (uint32_t i = 0; i < numStates; ++i)
        {
            states[i] = std::make_shared<State>();
        }

        // Read each state's data
        for (uint32_t i = 0; i < numStates; ++i)
        {
            readState(file, states, i);
        }

        // Read start state
        uint32_t startStateId;
        file.read(reinterpret_cast<char*>(&startStateId), sizeof(startStateId));

        // Read end states
        uint32_t numEndStates;
        file.read(reinterpret_cast<char*>(&numEndStates), sizeof(numEndStates));
        std::vector<uint32_t> endStateIds(numEndStates);
        for (uint32_t i = 0; i < numEndStates; ++i)
        {
            file.read(reinterpret_cast<char*>(&endStateIds[i]), sizeof(endStateIds[i]));
        }

        // Read token priorities
        uint32_t numPriorities;
        file.read(reinterpret_cast<char*>(&numPriorities), sizeof(numPriorities));
        tokenPriorities.clear();
        for (uint32_t i = 0; i < numPriorities; ++i)
        {
            uint32_t tokenLen;
            file.read(reinterpret_cast<char*>(&tokenLen), sizeof(tokenLen));
            std::string token(tokenLen, '\0');
            file.read(&token[0], tokenLen);
            int priority;
            file.read(reinterpret_cast<char*>(&priority), sizeof(priority));
            tokenPriorities[token] = priority;
        }

        // Build DFA
        DFA dfa;
        dfa.addStartState(states[startStateId]);
        for (uint32_t endId : endStateIds)
        {
            dfa.addEndState(states[endId]);
        }

        file.close();
        return dfa;
    }

private:
    static void collectStates(const DFA& dfa,
                              std::vector<std::shared_ptr<State>>& states,
                              std::unordered_map<std::shared_ptr<State>, uint32_t>& stateToId)
    {
        std::queue<std::shared_ptr<State>> queue;
        
        for (const auto& startState : dfa.getStartStates())
        {
            if (stateToId.find(startState) == stateToId.end())
            {
                stateToId[startState] = static_cast<uint32_t>(states.size());
                states.push_back(startState);
                queue.push(startState);
            }
        }

        while (!queue.empty())
        {
            auto current = queue.front();
            queue.pop();

            for (const auto& [input, nextStates] : current->getTransitions())
            {
                for (const auto& nextState : nextStates)
                {
                    if (stateToId.find(nextState) == stateToId.end())
                    {
                        stateToId[nextState] = static_cast<uint32_t>(states.size());
                        states.push_back(nextState);
                        queue.push(nextState);
                    }
                }
            }
        }
    }

    static void writeState(std::ofstream& file,
                           const std::shared_ptr<State>& state,
                           const std::unordered_map<std::shared_ptr<State>, uint32_t>& stateToId)
    {
        // Write accepting status
        bool isAccepting = state->isAcceptingState();
        file.write(reinterpret_cast<const char*>(&isAccepting), sizeof(isAccepting));

        // Write state name
        std::string name = state->getName();
        uint32_t nameLen = static_cast<uint32_t>(name.length());
        file.write(reinterpret_cast<const char*>(&nameLen), sizeof(nameLen));
        file.write(name.c_str(), nameLen);

        // Write transitions
        auto transitions = state->getTransitions();
        uint32_t numTransitions = static_cast<uint32_t>(transitions.size());
        file.write(reinterpret_cast<const char*>(&numTransitions), sizeof(numTransitions));

        for (const auto& [input, nextStates] : transitions)
        {
            file.write(reinterpret_cast<const char*>(&input), sizeof(input));
            
            // For DFA, there should be only one next state per input
            uint32_t nextStateId = stateToId.at(*nextStates.begin());
            file.write(reinterpret_cast<const char*>(&nextStateId), sizeof(nextStateId));
        }
    }

    static void readState(std::ifstream& file,
                          std::vector<std::shared_ptr<State>>& states,
                          uint32_t stateIndex)
    {
        auto& state = states[stateIndex];

        // Read accepting status
        bool isAccepting;
        file.read(reinterpret_cast<char*>(&isAccepting), sizeof(isAccepting));
        if (isAccepting)
            state->makeAccepted();

        // Read state name
        uint32_t nameLen;
        file.read(reinterpret_cast<char*>(&nameLen), sizeof(nameLen));
        std::string name(nameLen, '\0');
        file.read(&name[0], nameLen);
        state->setName(name);

        // Read transitions
        uint32_t numTransitions;
        file.read(reinterpret_cast<char*>(&numTransitions), sizeof(numTransitions));

        for (uint32_t i = 0; i < numTransitions; ++i)
        {
            char input;
            file.read(reinterpret_cast<char*>(&input), sizeof(input));
            
            uint32_t nextStateId;
            file.read(reinterpret_cast<char*>(&nextStateId), sizeof(nextStateId));
            
            state->addTransition(input, states[nextStateId]);
        }
    }
};

#endif // DFA_SERIALIZER_H
