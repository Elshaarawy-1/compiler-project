#ifndef PARSING_TABLE_H
#define PARSING_TABLE_H

#include <iostream>
#include <vector>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <stdexcept>
#include <algorithm>

/**
 * @brief Generates LL(1) parsing tables from grammar productions
 *
 * This class constructs a predictive parsing table using FIRST and FOLLOW sets.
 * The parsing table maps (non-terminal, terminal) pairs to production rules,
 * enabling top-down predictive parsing.
 */
class ParsingTable
{
private:
    static constexpr const char *EPSILON_SYMBOL = "\\L";
    static constexpr const char *SYNC_ENTRY = "sync";

    // Main parsing table: M[non-terminal][terminal] = production
    std::map<std::string, std::map<std::string, std::vector<std::string>>> parsingTable_;

    // Working state for current non-terminal being processed
    std::string currentNonTerminal_;
    std::vector<std::vector<std::string>> currentProductions_;
    std::map<std::string, std::vector<std::string>> currentTableEntries_;

    // FIRST and FOLLOW sets from parser
    std::map<std::string, std::set<std::string>> firstSets_;
    std::map<std::string, std::set<std::string>> followSets_;

public:
    std::map<std::string, std::map<std::string, std::vector<std::string>>>
    generateParsingTable(const std::unordered_map<std::string, std::vector<std::vector<std::string>>> &productionRules,
                         const std::map<std::string, std::set<std::string>> &firstSets,
                         const std::map<std::string, std::set<std::string>> &followSets)
    {
        firstSets_ = firstSets;
        followSets_ = followSets;

        for (const auto &[nonTerminal, productions] : productionRules)
            processNonTerminal(nonTerminal, productions);

        return parsingTable_;
    }

    void printParsingTable() const
    {
        std::cout << "\nLL(1) Parsing Table:\n";
        std::cout << std::string(80, '=') << "\n";

        for (const auto &[nonTerminal, entries] : parsingTable_)
        {
            std::cout << "\n"
                      << nonTerminal << ":\n";
            for (const auto &[terminal, production] : entries)
            {
                std::cout << "  [" << terminal << "] -> ";
                for (size_t i = 0; i < production.size(); ++i)
                {
                    if (i > 0)
                        std::cout << " ";
                    std::cout << production[i];
                }
                std::cout << "\n";
            }
        }
        std::cout << std::string(80, '=') << "\n";
    }

private:
    void processNonTerminal(const std::string &nonTerminal,
                            const std::vector<std::vector<std::string>> &productions)
    {
        currentNonTerminal_ = nonTerminal;
        currentProductions_ = productions;
        currentTableEntries_.clear();

        // Process each production rule
        for (const auto &production : currentProductions_)
            processProduction(production);

        // Add synchronization entries for error recovery
        addSynchronizationEntries();

        // Store completed entries in main parsing table
        parsingTable_[currentNonTerminal_] = currentTableEntries_;
    }

    void processProduction(const std::vector<std::string> &production)
    {
        std::set<std::string> firstSet = computeFirstSetForSequence(production);

        for (const std::string &terminal : firstSet)
            addTableEntry(terminal, production);
    }

    void addTableEntry(const std::string &terminal,
                       const std::vector<std::string> &production)
    {
        if (terminal != EPSILON_SYMBOL)
            addFirstBasedEntry(terminal, production);
        else
            addFollowBasedEntries(production);
    }

    std::set<std::string> computeFirstSetForSequence(const std::vector<std::string> &sequence) const
    {
        std::set<std::string> result;

        for (const std::string &symbol : sequence)
        {
            if (isTerminal(symbol))
            {
                result.insert(extractTerminalValue(symbol));
                break;
            }
            else if (symbol == EPSILON_SYMBOL)
            {
                result.insert(EPSILON_SYMBOL);
                break;
            }
            else
            {
                // Non-terminal: add its FIRST set
                const auto &symbolFirstSet = firstSets_.at(symbol);
                result.insert(symbolFirstSet.begin(), symbolFirstSet.end());

                // If symbol is not nullable, stop here
                if (!containsEpsilon(symbolFirstSet))
                    break;

                // Symbol is nullable, remove epsilon and continue
                result.erase(EPSILON_SYMBOL);
            }
        }

        return result;
    }

    void addFirstBasedEntry(const std::string &terminal,
                            const std::vector<std::string> &production)
    {
        if (entryExists(terminal))
            throwLL1ConflictError(terminal, production);
        currentTableEntries_[terminal] = production;
    }

    void addFollowBasedEntries(const std::vector<std::string> &production)
    {
        const auto &followSet = followSets_.at(currentNonTerminal_);

        for (const auto &followSymbol : followSet)
        {
            if (entryExists(followSymbol))
                throwLL1ConflictError(followSymbol, production);
            currentTableEntries_[followSymbol] = production;
        }
    }

    void addSynchronizationEntries()
    {
        if (containsEpsilon(firstSets_.at(currentNonTerminal_)))
            return; // Non-terminal can derive epsilon, no sync needed

        const auto &followSet = followSets_.at(currentNonTerminal_);
        for (const auto &followSymbol : followSet)
            if (!entryExists(followSymbol))
                currentTableEntries_[followSymbol] = {SYNC_ENTRY};
    }

    bool isTerminal(const std::string &symbol) const
    {
        return symbol.size() >= 3 && symbol.front() == '\'' && symbol.back() == '\'';
    }

    std::string extractTerminalValue(const std::string &terminal) const
    {
        return terminal.substr(1, terminal.size() - 2);
    }

    bool containsEpsilon(const std::set<std::string> &firstSet) const
    {
        return firstSet.find(EPSILON_SYMBOL) != firstSet.end();
    }

    bool entryExists(const std::string &terminal) const
    {
        return currentTableEntries_.find(terminal) != currentTableEntries_.end();
    }

    void throwLL1ConflictError(const std::string &terminal,
                               const std::vector<std::string> &production) const
    {
        std::string errorMsg = "Grammar is not LL(1): Conflict detected\n";
        errorMsg += "  Non-terminal: " + currentNonTerminal_ + "\n";
        errorMsg += "  Terminal: " + terminal + "\n";
        errorMsg += "  Existing entry: ";

        const auto &existingProd = currentTableEntries_.at(terminal);
        for (const auto &symbol : existingProd)
            errorMsg += symbol + " ";

        errorMsg += "\n  New production: ";
        for (const auto &symbol : production)
            errorMsg += symbol + " ";

        throw std::runtime_error(errorMsg);
    }
};

#endif // PARSING_TABLE_H