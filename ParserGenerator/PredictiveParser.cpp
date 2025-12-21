#ifndef PREDICTIVE_PARSER_H
#define PREDICTIVE_PARSER_H

#include <iostream>
#include <vector>
#include <map>
#include <set>
#include <string>
#include <sstream>
#include "../model/GrammarSymbol.cpp"

/**
 * @brief Implements a predictive parser with FIRST and FOLLOW set computation
 *
 * This class computes FIRST and FOLLOW sets for context-free grammars,
 * which are essential for constructing LL(1) parsing tables.
 */
class PredictiveParser
{
private:
    static constexpr const char *EPSILON_SYMBOL = "\\L";
    static constexpr const char *END_MARKER = "$";

    std::map<GrammarSymbol, std::vector<std::vector<GrammarSymbol>>> productions_;
    std::set<GrammarSymbol> nonTerminals_;

    // FIRST and FOLLOW sets for each non-terminal
    std::map<GrammarSymbol, std::set<GrammarSymbol>> firstSets_;
    std::map<GrammarSymbol, std::set<GrammarSymbol>> followSets_;

public:
    /**
     * @brief Constructs a predictive parser with the given grammar
     * @param productions Map of non-terminals to their production rules
     * @param nonTerminals Set of all non-terminal symbols in the grammar
     */
    PredictiveParser(std::map<GrammarSymbol, std::vector<std::vector<GrammarSymbol>>> productions,
                     std::set<GrammarSymbol> nonTerminals)
        : productions_(std::move(productions)),
          nonTerminals_(std::move(nonTerminals)) {}

    void computeFirstSets()
    {
        for (const auto &[lhs, _] : productions_)
            computeFirst(lhs);
    }

    void computeFollowSets(const std::string &startSymbol)
    {
        initializeFollowSets(startSymbol);
        iterativelyComputeFollowSets();
    }

    void printFirstAndFollowSets() const
    {
        printFirstSets();
        printFollowSets();
    }

    std::map<std::string, std::set<std::string>> getFirstSets() const
    {
        return convertGrammarSymbolSetsToStrings(firstSets_);
    }

    std::map<std::string, std::set<std::string>> getFollowSets() const
    {
        return convertGrammarSymbolSetsToStrings(followSets_);
    }

private:
    void initializeFollowSets(const std::string &startSymbol)
    {
        for (const auto &nonTerminal : nonTerminals_)
            followSets_[nonTerminal] = {};

        // Add $ (end-of-input marker) to FOLLOW set of start symbol
        GrammarSymbol startGrammarSymbol(GrammarSymbol::NON_TERMINAL, startSymbol);
        followSets_[startGrammarSymbol].insert(GrammarSymbol(GrammarSymbol::TERMINAL, END_MARKER));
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

    /**
     * @brief Processes a single production rule to update FOLLOW sets
     * @param lhs Left-hand side non-terminal
     * @param rhs Right-hand side GrammarSymbol sequence
     * @return True if any FOLLOW set was modified
     */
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

    /**
     * @brief Computes what should be added to FOLLOW set for a symbol at position i
     * @param lhs Left-hand side of the production
     * @param rhs Right-hand side of the production
     * @param position Position of the symbol in the production
     * @return Set of GrammarSymbols to add to FOLLOW set
     */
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
                return followToAdd; // Terminal stops the chain
            }

            const auto &firstNext = firstSets_.at(next);
            addWithoutEpsilon(followToAdd, firstNext);

            if (!containsEpsilon(firstNext))
                return followToAdd; // Non-nullable symbol stops the chain
        }

        // If we reached the end or all following symbols are nullable,
        // add FOLLOW(lhs) to FOLLOW(current)
        if (isEndOfProduction(rhs, position) || areAllNullable(rhs, position + 1))
        {
            const auto &followLhs = followSets_.at(lhs);
            followToAdd.insert(followLhs.begin(), followLhs.end());
        }

        return followToAdd;
    }

    bool addToFollowSet(const GrammarSymbol &symbol, const std::set<GrammarSymbol> &grammarSymbolsToAdd)
    {
        size_t beforeSize = followSets_[symbol].size();
        followSets_[symbol].insert(grammarSymbolsToAdd.begin(), grammarSymbolsToAdd.end());
        return followSets_[symbol].size() > beforeSize;
    }

    /**
     * @brief Recursively computes the FIRST set for a given symbol
     * @param symbol The symbol to compute FIRST set for
     * @return The FIRST set for the symbol
     *
     * Uses memoization to avoid recomputation
     */
    std::set<GrammarSymbol> computeFirst(const GrammarSymbol &symbol)
    {
        // Return cached result if already computed
        if (!firstSets_[symbol].empty())
            return firstSets_[symbol];

        std::set<GrammarSymbol> first;

        if (symbol.type == GrammarSymbol::TERMINAL)
        {
            // FIRST(terminal) = {terminal}
            first.insert(symbol);
        }
        else if (symbol.type == GrammarSymbol::EPSILON)
        {
            // FIRST(ε) = {ε}
            first.insert(symbol);
        }
        else if (symbol.type == GrammarSymbol::NON_TERMINAL)
        {
            // FIRST(non-terminal) = union of FIRST sets of its productions
            first = computeFirstForNonTerminal(symbol);
        }

        firstSets_[symbol] = first;
        return first;
    }

    std::set<GrammarSymbol> computeFirstForNonTerminal(const GrammarSymbol &nonTerminal)
    {
        std::set<GrammarSymbol> first;

        for (const auto &production : productions_[nonTerminal])
        {
            bool productionIsNullable = true;
            size_t epsilonCount = 0;

            for (const auto &symbol : production)
            {
                // Avoid infinite recursion for left-recursive productions
                if (symbol.value == nonTerminal.value)
                    break;

                auto firstSymbol = computeFirst(symbol);

                if (containsEpsilon(firstSymbol))
                {
                    // Remove epsilon before adding
                    firstSymbol.erase(GrammarSymbol(GrammarSymbol::EPSILON, EPSILON_SYMBOL));
                    epsilonCount++;
                }
                else
                {
                    // Non-nullable GrammarSymbol found
                    first.insert(firstSymbol.begin(), firstSymbol.end());
                    productionIsNullable = false;
                    break;
                }

                first.insert(firstSymbol.begin(), firstSymbol.end());
            }

            // If all symbols in production are nullable, add epsilon
            if (productionIsNullable && epsilonCount == production.size())
                first.insert(GrammarSymbol(GrammarSymbol::EPSILON, EPSILON_SYMBOL));
        }

        return first;
    }

    bool containsEpsilon(const std::set<GrammarSymbol> &firstSet) const
    {
        return firstSet.find(GrammarSymbol(GrammarSymbol::EPSILON, EPSILON_SYMBOL)) != firstSet.end();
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
