#ifndef PREDICTIVE_PARSER_H
#define PREDICTIVE_PARSER_H

#include <iostream>
#include <vector>
#include <map>
#include <set>
#include <string>
#include <sstream>
#include <stdexcept>
#include <iomanip>
#include "../model/GrammarSymbol.cpp"

/**
 * @brief Implements a predictive parser with FIRST and FOLLOW set computation
 *        and LL(1) parsing table construction
 *
 * This class computes FIRST and FOLLOW sets for context-free grammars,
 * builds the LL(1) parsing table, and detects conflicts.
 */
class PredictiveParser
{
public:
    // Represents an entry in the parsing table (a production rule)
    struct TableEntry
    {
        GrammarSymbol lhs;
        std::vector<GrammarSymbol> rhs;
        bool isError;
        bool isSync; // For panic-mode error recovery

        TableEntry() : isError(true), isSync(false) {}

        TableEntry(const GrammarSymbol &lhs, const std::vector<GrammarSymbol> &rhs)
            : lhs(lhs), rhs(rhs), isError(false), isSync(false) {}

        static TableEntry error() { return TableEntry(); }

        static TableEntry sync()
        {
            TableEntry entry;
            entry.isSync = true;
            return entry;
        }

        std::string toString() const
        {
            if (isError)
                return isSync ? "sync" : "error";

            std::string result = lhs.toString() + " -> ";
            for (size_t i = 0; i < rhs.size(); ++i)
            {
                result += rhs[i].toString();
                if (i < rhs.size() - 1)
                    result += " ";
            }
            return result;
        }
    };

private:
    static constexpr const char *EPSILON_SYMBOL = "\\L";
    static constexpr const char *END_MARKER = "$";

    std::map<GrammarSymbol, std::vector<std::vector<GrammarSymbol>>> productions_;
    std::set<GrammarSymbol> nonTerminals_;
    std::set<GrammarSymbol> terminals_;
    GrammarSymbol startSymbol_;

    // FIRST and FOLLOW sets for each non-terminal
    std::map<GrammarSymbol, std::set<GrammarSymbol>> firstSets_;
    std::map<GrammarSymbol, std::set<GrammarSymbol>> followSets_;

    // Parsing table: parsingTable_[NonTerminal][Terminal] = TableEntry
    std::map<GrammarSymbol, std::map<GrammarSymbol, TableEntry>> parsingTable_;

    // Track LL(1) conflicts
    std::vector<std::string> conflicts_;

public:
    /**
     * @brief Constructs a predictive parser with the given grammar
     * @param productions Map of non-terminals to their production rules
     * @param nonTerminals Set of all non-terminal symbols in the grammar
     */
    PredictiveParser(std::map<GrammarSymbol, std::vector<std::vector<GrammarSymbol>>> productions,
                     std::set<GrammarSymbol> nonTerminals)
        : productions_(std::move(productions)),
          nonTerminals_(std::move(nonTerminals))
    {
        collectTerminals();
    }

    void computeFirstSets()
    {
        for (const auto &[lhs, _] : productions_)
            computeFirst(lhs);
    }

    void computeFollowSets(const std::string &startSymbol)
    {
        startSymbol_ = GrammarSymbol::nonTerminal(startSymbol);
        initializeFollowSets(startSymbol);
        iterativelyComputeFollowSets();
    }

    /**
     * @brief Builds the LL(1) parsing table
     * @return true if the grammar is LL(1), false if conflicts were detected
     */
    bool buildParsingTable()
    {
        conflicts_.clear();

        // Initialize table with error entries
        for (const auto &nonTerminal : nonTerminals_)
        {
            for (const auto &terminal : terminals_)
                parsingTable_[nonTerminal][terminal] = TableEntry::error();

            // Add end marker column
            parsingTable_[nonTerminal][GrammarSymbol::endMarker()] = TableEntry::error();
        }

        // Fill table based on FIRST and FOLLOW sets
        for (const auto &[lhs, rhsList] : productions_)
        {
            for (const auto &rhs : rhsList)
            {
                std::set<GrammarSymbol> firstOfRhs = computeFirstOfSequence(rhs);

                // For each terminal 'a' in FIRST(rhs), add production to M[lhs, a]
                for (const auto &symbol : firstOfRhs)
                {
                    if (symbol.isTerminal() || symbol.isEndMarker())
                    {
                        addToParsingTable(lhs, symbol, rhs);
                    }
                }

                // If epsilon is in FIRST(rhs), add production to M[lhs, b] for each b in FOLLOW(lhs)
                if (containsEpsilon(firstOfRhs))
                {
                    for (const auto &followSymbol : followSets_[lhs])
                    {
                        addToParsingTable(lhs, followSymbol, rhs);
                    }
                }
            }
        }

        // Add sync entries for panic-mode recovery (FOLLOW set entries that are empty)
        addSyncEntries();

        return conflicts_.empty();
    }

    /**
     * @brief Gets the parsing table entry for a non-terminal and terminal pair
     */
    TableEntry getTableEntry(const GrammarSymbol &nonTerminal, const GrammarSymbol &terminal) const
    {
        auto ntIt = parsingTable_.find(nonTerminal);
        if (ntIt == parsingTable_.end())
            return TableEntry::error();

        auto tIt = ntIt->second.find(terminal);
        if (tIt == ntIt->second.end())
            return TableEntry::error();

        return tIt->second;
    }

    const std::map<GrammarSymbol, std::map<GrammarSymbol, TableEntry>> &getParsingTable() const
    {
        return parsingTable_;
    }

    const std::vector<std::string> &getConflicts() const
    {
        return conflicts_;
    }

    bool isLL1() const
    {
        return conflicts_.empty();
    }

    const std::set<GrammarSymbol> &getTerminals() const
    {
        return terminals_;
    }

    const std::set<GrammarSymbol> &getNonTerminals() const
    {
        return nonTerminals_;
    }

    GrammarSymbol getStartSymbol() const
    {
        return startSymbol_;
    }

    void printFirstAndFollowSets() const
    {
        printFirstSets();
        printFollowSets();
    }

    void printParsingTable() const
    {
        std::cout << "\n=== LL(1) Parsing Table ===\n";
        std::cout << std::string(80, '-') << "\n";

        // Print header
        std::cout << std::setw(20) << "Non-Terminal";
        for (const auto &terminal : terminals_)
            std::cout << std::setw(15) << terminal.toString();
        std::cout << std::setw(15) << "$";
        std::cout << "\n" << std::string(80, '-') << "\n";

        // Print rows
        for (const auto &nonTerminal : nonTerminals_)
        {
            std::cout << std::setw(20) << nonTerminal.toString();

            for (const auto &terminal : terminals_)
            {
                auto entry = getTableEntry(nonTerminal, terminal);
                std::string cellStr = entry.isError ? (entry.isSync ? "sync" : "") : "→" + productionToString(entry.rhs);
                std::cout << std::setw(15) << cellStr.substr(0, 14);
            }

            auto endEntry = getTableEntry(nonTerminal, GrammarSymbol::endMarker());
            std::string endStr = endEntry.isError ? (endEntry.isSync ? "sync" : "") : "→" + productionToString(endEntry.rhs);
            std::cout << std::setw(15) << endStr.substr(0, 14);
            std::cout << "\n";
        }

        if (!conflicts_.empty())
        {
            std::cout << "\n=== LL(1) Conflicts Detected ===\n";
            for (const auto &conflict : conflicts_)
                std::cout << "  " << conflict << "\n";
        }
    }

    std::map<std::string, std::set<std::string>> getFirstSets() const
    {
        return convertGrammarSymbolSetsToStrings(firstSets_);
    }

    std::map<std::string, std::set<std::string>> getFollowSets() const
    {
        return convertGrammarSymbolSetsToStrings(followSets_);
    }

    const std::map<GrammarSymbol, std::set<GrammarSymbol>> &getFirstSetsRaw() const
    {
        return firstSets_;
    }

    const std::map<GrammarSymbol, std::set<GrammarSymbol>> &getFollowSetsRaw() const
    {
        return followSets_;
    }

private:
    void collectTerminals()
    {
        for (const auto &[lhs, rhsList] : productions_)
        {
            for (const auto &rhs : rhsList)
            {
                for (const auto &symbol : rhs)
                {
                    if (symbol.isTerminal())
                        terminals_.insert(symbol);
                }
            }
        }
    }

    void addToParsingTable(const GrammarSymbol &nonTerminal, const GrammarSymbol &terminal,
                           const std::vector<GrammarSymbol> &production)
    {
        auto &entry = parsingTable_[nonTerminal][terminal];

        if (!entry.isError)
        {
            // Conflict detected - cell already has a production
            std::string conflict = "Conflict at M[" + nonTerminal.toString() + ", " +
                                   terminal.toString() + "]: " + entry.toString() +
                                   " vs " + nonTerminal.toString() + " -> " + productionToString(production);
            conflicts_.push_back(conflict);
        }
        else
        {
            entry = TableEntry(nonTerminal, production);
        }
    }

    void addSyncEntries()
    {
        // Add sync entries for follow set symbols where table entry is empty
        for (const auto &nonTerminal : nonTerminals_)
        {
            for (const auto &followSymbol : followSets_[nonTerminal])
            {
                auto &entry = parsingTable_[nonTerminal][followSymbol];
                if (entry.isError && !entry.isSync)
                {
                    entry = TableEntry::sync();
                }
            }
        }
    }

    std::string productionToString(const std::vector<GrammarSymbol> &production) const
    {
        std::string result;
        for (size_t i = 0; i < production.size(); ++i)
        {
            result += production[i].toString();
            if (i < production.size() - 1)
                result += " ";
        }
        return result;
    }

    /**
     * @brief Computes FIRST set for a sequence of symbols
     */
    std::set<GrammarSymbol> computeFirstOfSequence(const std::vector<GrammarSymbol> &sequence) const
    {
        std::set<GrammarSymbol> first;

        if (sequence.empty())
        {
            first.insert(GrammarSymbol::epsilon());
            return first;
        }

        for (const auto &symbol : sequence)
        {
            if (symbol.isTerminal())
            {
                first.insert(symbol);
                return first; // Terminal stops the chain
            }
            else if (symbol.isEpsilon())
            {
                first.insert(symbol);
                return first;
            }
            else if (symbol.isNonTerminal())
            {
                auto it = firstSets_.find(symbol);
                if (it != firstSets_.end())
                {
                    const auto &symbolFirst = it->second;

                    // Add all except epsilon
                    for (const auto &s : symbolFirst)
                    {
                        if (!s.isEpsilon())
                            first.insert(s);
                    }

                    // If epsilon not in FIRST(symbol), stop
                    if (!containsEpsilon(symbolFirst))
                        return first;
                }
                else
                {
                    return first; // Unknown non-terminal, stop
                }
            }
        }

        // All symbols can derive epsilon
        first.insert(GrammarSymbol::epsilon());
        return first;
    }

    void initializeFollowSets(const std::string &startSymbol)
    {
        for (const auto &nonTerminal : nonTerminals_)
            followSets_[nonTerminal] = {};

        // Add $ (end-of-input marker) to FOLLOW set of start symbol
        GrammarSymbol startGrammarSymbol(GrammarSymbol::NON_TERMINAL, startSymbol);
        followSets_[startGrammarSymbol].insert(GrammarSymbol::endMarker());
    }

    void iterativelyComputeFollowSets()
    {
        bool setsChanged;

        do
        {
            setsChanged = false;

            for (const auto &[lhs, rhsOptions] : productions_)
                for (const auto &rhs : rhsOptions)
                    setsChanged |= processProductionForFollow(lhs, rhs);
        } while (setsChanged);
    }

    bool processProductionForFollow(const GrammarSymbol &lhs, const std::vector<GrammarSymbol> &rhs)
    {
        bool changed = false;

        for (size_t i = 0; i < rhs.size(); ++i)
        {
            const GrammarSymbol &current = rhs[i];

            if (current.type != GrammarSymbol::NON_TERMINAL)
                continue;

            std::set<GrammarSymbol> followToAdd = computeFollowForPosition(lhs, rhs, i);
            changed |= addToFollowSet(current, followToAdd);
        }

        return changed;
    }

    std::set<GrammarSymbol> computeFollowForPosition(const GrammarSymbol &lhs,
                                                     const std::vector<GrammarSymbol> &rhs,
                                                     size_t position) const
    {
        std::set<GrammarSymbol> followToAdd;

        // Add FIRST sets of symbols following the current position
        for (size_t j = position + 1; j < rhs.size(); ++j)
        {
            const GrammarSymbol &next = rhs[j];

            if (next.type == GrammarSymbol::TERMINAL)
            {
                followToAdd.insert(next);
                return followToAdd;
            }

            auto it = firstSets_.find(next);
            if (it != firstSets_.end())
            {
                const auto &firstNext = it->second;
                addWithoutEpsilon(followToAdd, firstNext);

                if (!containsEpsilon(firstNext))
                    return followToAdd;
            }
            else
            {
                return followToAdd;
            }
        }

        // If we reached the end or all following symbols are nullable,
        // add FOLLOW(lhs) to FOLLOW(current)
        if (isEndOfProduction(rhs, position) || areAllNullable(rhs, position + 1))
        {
            auto it = followSets_.find(lhs);
            if (it != followSets_.end())
            {
                const auto &followLhs = it->second;
                followToAdd.insert(followLhs.begin(), followLhs.end());
            }
        }

        return followToAdd;
    }

    bool addToFollowSet(const GrammarSymbol &symbol, const std::set<GrammarSymbol> &grammarSymbolsToAdd)
    {
        size_t beforeSize = followSets_[symbol].size();
        followSets_[symbol].insert(grammarSymbolsToAdd.begin(), grammarSymbolsToAdd.end());
        return followSets_[symbol].size() > beforeSize;
    }

    std::set<GrammarSymbol> computeFirst(const GrammarSymbol &symbol)
    {
        if (!firstSets_[symbol].empty())
            return firstSets_[symbol];

        std::set<GrammarSymbol> first;

        if (symbol.type == GrammarSymbol::TERMINAL)
        {
            first.insert(symbol);
        }
        else if (symbol.type == GrammarSymbol::EPSILON)
        {
            first.insert(symbol);
        }
        else if (symbol.type == GrammarSymbol::NON_TERMINAL)
        {
            first = computeFirstForNonTerminal(symbol);
        }

        firstSets_[symbol] = first;
        return first;
    }

    std::set<GrammarSymbol> computeFirstForNonTerminal(const GrammarSymbol &nonTerminal)
    {
        std::set<GrammarSymbol> first;

        auto it = productions_.find(nonTerminal);
        if (it == productions_.end())
            return first;

        for (const auto &production : it->second)
        {
            bool productionIsNullable = true;
            size_t epsilonCount = 0;

            for (const auto &symbol : production)
            {
                if (symbol.value == nonTerminal.value)
                    break;

                auto firstSymbol = computeFirst(symbol);

                if (containsEpsilon(firstSymbol))
                {
                    firstSymbol.erase(GrammarSymbol::epsilon());
                    epsilonCount++;
                }
                else
                {
                    first.insert(firstSymbol.begin(), firstSymbol.end());
                    productionIsNullable = false;
                    break;
                }

                first.insert(firstSymbol.begin(), firstSymbol.end());
            }

            if (productionIsNullable && epsilonCount == production.size())
                first.insert(GrammarSymbol::epsilon());
        }

        return first;
    }

    bool containsEpsilon(const std::set<GrammarSymbol> &firstSet) const
    {
        return firstSet.find(GrammarSymbol::epsilon()) != firstSet.end();
    }

    bool areAllNullable(const std::vector<GrammarSymbol> &rhs, size_t startIndex) const
    {
        for (size_t i = startIndex; i < rhs.size(); ++i)
        {
            auto it = firstSets_.find(rhs[i]);
            if (it == firstSets_.end() || !containsEpsilon(it->second))
                return false;
        }
        return true;
    }

    bool isEndOfProduction(const std::vector<GrammarSymbol> &rhs, size_t position) const
    {
        return position + 1 == rhs.size();
    }

    void addWithoutEpsilon(std::set<GrammarSymbol> &destination,
                           const std::set<GrammarSymbol> &source) const
    {
        for (const auto &symbol : source)
            if (symbol.type != GrammarSymbol::EPSILON)
                destination.insert(symbol);
    }

    void printFirstSets() const
    {
        std::cout << "\nFIRST Sets:\n";
        std::cout << std::string(50, '-') << "\n";

        for (const auto &[nonTerminal, firstSet] : firstSets_)
        {
            std::cout << nonTerminal.toString() << " : { ";
            for (const auto &symbol : firstSet)
                std::cout << symbol.toString() << " ";
            std::cout << "}\n";
        }
    }

    void printFollowSets() const
    {
        std::cout << "\nFOLLOW Sets:\n";
        std::cout << std::string(50, '-') << "\n";

        for (const auto &[nonTerminal, followSet] : followSets_)
        {
            std::cout << nonTerminal.toString() << " : { ";
            for (const auto &symbol : followSet)
                std::cout << symbol.toString() << " ";
            std::cout << "}\n";
        }
    }

    std::map<std::string, std::set<std::string>>
    convertGrammarSymbolSetsToStrings(const std::map<GrammarSymbol, std::set<GrammarSymbol>> &grammarSymbolSets) const
    {
        std::map<std::string, std::set<std::string>> result;

        for (const auto &[nonTerminal, grammarSymbolSet] : grammarSymbolSets)
        {
            std::set<std::string> stringSet;
            for (const auto &symbol : grammarSymbolSet)
                stringSet.insert(symbol.value);
            result[nonTerminal.value] = stringSet;
        }

        return result;
    }
};

#endif // PREDICTIVE_PARSER_H
