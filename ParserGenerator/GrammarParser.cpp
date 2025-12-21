#ifndef GRAMMAR_PARSER_H
#define GRAMMAR_PARSER_H

#include <iostream>
#include <vector>
#include <map>
#include <set>
#include <string>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <algorithm>
#include <queue>
#include <stdexcept>
#include <cctype>

#include "utils/StringUtils.cpp"
#include "../model/GrammarSymbol.cpp"

/**
 * @brief Parses and preprocesses context-free grammar files
 *
 * This class handles:
 * - Reading grammar rules from files
 * - Eliminating left recursion
 * - Eliminating left factoring
 * - Converting string productions to token-based representations
 */
class GrammarParser
{
private:
    static constexpr const char *DELIMITER = "=";
    static constexpr const char *EPSILON_SYMBOL = "\\L";

    std::unordered_map<std::string, std::vector<std::string>> nonTerminalRules_;
    std::string startSymbol_;

public:
    std::string getStartSymbol() const
    {
        return startSymbol_;
    }

    void preprocess(const std::string &filename)
    {
        parseGrammarFile(filename);
        eliminateLeftRecursion(nonTerminalRules_);
        eliminateLeftFactoring(nonTerminalRules_);
    }

    std::unordered_map<std::string, std::vector<std::string>> getPreprocessedProductions() const
    {
        return nonTerminalRules_;
    }

    /**
     * @brief Converts string-based productions to token-based representations
     * @param productions Map of non-terminal strings to production strings
     * @return Pair of (token-based productions, set of all non-terminals)
     */
    std::pair<std::map<GrammarSymbol, std::vector<std::vector<GrammarSymbol>>>, std::set<GrammarSymbol>>
    convertProductionsToTokens(const std::unordered_map<std::string, std::vector<std::string>> &productions)
    {
        std::map<GrammarSymbol, std::vector<std::vector<GrammarSymbol>>> processedProductions;
        std::set<GrammarSymbol> nonTerminals;

        for (const auto &[lhs, rhsList] : productions)
        {
            GrammarSymbol lhsToken = createGrammarSymbol(lhs);
            nonTerminals.insert(lhsToken);

            std::vector<std::vector<GrammarSymbol>> rhsTokens;
            for (const std::string &rhs : rhsList)
            {
                std::vector<GrammarSymbol> tokenSequence = parseGrammarSymbolSequence(rhs, nonTerminals);
                rhsTokens.push_back(tokenSequence);
            }

            processedProductions[lhsToken] = rhsTokens;
        }

        return {processedProductions, nonTerminals};
    }

private:
    /**
     * @brief Parses the grammar file and builds the production rules
     * @param filename Path to the grammar file
     */
    void parseGrammarFile(const std::string &filename)
    {
        std::ifstream inputStream(filename);
        if (!inputStream)
            throw std::runtime_error("Failed to open grammar file: " + filename);

        std::string currentLine, nextLine;
        bool isFirstRule = true;

        if (!std::getline(inputStream, currentLine))
            return;

        while (std::getline(inputStream, nextLine))
        {
            // Handle multi-line productions
            if (nextLine.find(DELIMITER) == std::string::npos)
            {
                currentLine += ' ' + nextLine;
                continue;
            }

            processProductionRule(currentLine, isFirstRule);
            currentLine = nextLine;
        }

        processProductionRule(currentLine, isFirstRule);
    }

    /**
     * @brief Processes a single production rule
     * @param line The production rule line
     * @param isFirstRule Whether this is the first rule (sets start symbol)
     */
    void processProductionRule(std::string &line, bool &isFirstRule)
    {
        size_t delimiterPos = line.find(DELIMITER);

        if (delimiterPos == std::string::npos)
            throw std::runtime_error("Invalid production rule format: " + line);

        std::string nonTerminal = trim(line.substr(0, delimiterPos));
        std::string rhs = line.substr(delimiterPos + std::string(DELIMITER).length());

        StringUtils utils;
        std::vector<std::string> productions = utils.split(rhs, "|");

        trimAll(productions);
        expandInlineProductions(productions);

        nonTerminalRules_[nonTerminal] = productions;

        if (isFirstRule)
        {
            startSymbol_ = nonTerminal;
            isFirstRule = false;
        }
    }

    /**
     * @brief Expands productions that reference previously defined non-terminals
     * @param productions Vector of production strings to expand
     */
    void expandInlineProductions(std::vector<std::string> &productions)
    {
        for (size_t i = 0; i < productions.size(); ++i)
        {
            std::string firstToken = getFirstToken(productions[i]);
            std::string rest = productions[i].substr(
                std::min(productions[i].length(), firstToken.length() + 1));

            // Replace first token with its productions if it's a defined non-terminal
            while (nonTerminalRules_.count(firstToken))
            {
                const std::vector<std::string> &tokenProds = nonTerminalRules_[firstToken];
                productions[i] = tokenProds[0] + (rest.empty() ? "" : " " + rest);

                // Add alternative productions
                for (size_t j = 1; j < tokenProds.size(); ++j)
                    productions.push_back(tokenProds[j] + (rest.empty() ? "" : " " + rest));

                firstToken = getFirstToken(productions[i]);
                rest = productions[i].substr(
                    std::min(productions[i].length(), firstToken.length() + 1));
            }
        }
    }

    void eliminateLeftRecursion(std::unordered_map<std::string, std::vector<std::string>> &rules)
    {
        std::unordered_map<std::string, std::vector<std::string>> newRules;

        for (const auto &[nonTerminal, productions] : rules)
        {
            std::vector<std::string> recursiveProds, nonRecursiveProds;

            // Classify productions as recursive or non-recursive
            for (const std::string &prod : productions)
            {
                std::string firstToken = getFirstToken(prod);

                if (firstToken == nonTerminal)
                {
                    // Left-recursive: A -> Aα becomes A' -> αA'
                    std::string alpha = prod.substr(nonTerminal.length() + 1);
                    recursiveProds.push_back(alpha);
                }
                else
                {
                    // Non-recursive: A -> β becomes A -> βA'
                    nonRecursiveProds.push_back(prod + " " + nonTerminal + "_1");
                }
            }

            if (recursiveProds.empty())
            {
                // No left recursion found
                newRules[nonTerminal] = productions;
            }
            else
            {
                // Transform to eliminate left recursion
                newRules[nonTerminal] = nonRecursiveProds;

                for (std::string &recProd : recursiveProds)
                    recProd += " " + nonTerminal + "_1";
                recursiveProds.push_back(EPSILON_SYMBOL);

                newRules[nonTerminal + "_1"] = recursiveProds;
            }
        }

        rules = std::move(newRules);
    }

    void eliminateLeftFactoring(std::unordered_map<std::string, std::vector<std::string>> &rules)
    {
        std::queue<std::pair<std::string, std::vector<std::string>>> processingQueue;

        for (const auto &rule : rules)
            processingQueue.push(rule);

        while (!processingQueue.empty())
        {
            auto [nonTerminal, productions] = processingQueue.front();
            processingQueue.pop();

            // Group productions by their first token
            std::unordered_map<std::string, std::vector<std::string>> prefixGroups;
            for (const std::string &prod : productions)
            {
                std::string firstToken = getFirstToken(prod);
                std::string rest = prod.substr(
                    std::min(prod.length(), firstToken.length() + 1));
                prefixGroups[firstToken].push_back(rest);
            }

            // Rebuild productions with factoring eliminated
            productions.clear();
            for (auto &[prefix, suffixes] : prefixGroups)
            {
                if (suffixes.size() > 1)
                {
                    // Multiple productions share the same prefix
                    std::string newNonTerminal = nonTerminal + '_' + prefix;
                    productions.push_back(prefix + ' ' + newNonTerminal);
                    processingQueue.emplace(newNonTerminal, suffixes);
                }
                else
                {
                    // Single production with this prefix
                    std::string prod = prefix;
                    if (!suffixes[0].empty())
                        prod += ' ' + suffixes[0];
                    productions.push_back(prod);
                }
            }

            // Replace empty productions with epsilon
            for (std::string &prod : productions)
                if (prod.empty())
                    prod = EPSILON_SYMBOL;

            rules[nonTerminal] = productions;
        }
    }

    GrammarSymbol createGrammarSymbol(const std::string &value) const
    {
        if (value == EPSILON_SYMBOL)
            return GrammarSymbol(GrammarSymbol::EPSILON, value);
        else if (value.size() >= 3 && value.front() == '\'' && value.back() == '\'')
        {
            // Terminal: enclosed in single quotes
            return GrammarSymbol(GrammarSymbol::TERMINAL, value.substr(1, value.size() - 2));
        }
        else if (isNonTerminal(value))
        {
            // Non-terminal: uppercase letters, digits, and underscores
            return GrammarSymbol(GrammarSymbol::NON_TERMINAL, value);
        }
        else
            throw std::runtime_error("Invalid token format: " + value);
    }

    std::vector<GrammarSymbol> parseGrammarSymbolSequence(const std::string &rhs, std::set<GrammarSymbol> &nonTerminals)
    {
        std::vector<GrammarSymbol> tokenSequence;
        std::istringstream iss(rhs);
        std::string tokenStr;

        while (iss >> tokenStr)
        {
            GrammarSymbol token = createGrammarSymbol(tokenStr);
            tokenSequence.push_back(token);

            if (token.type == GrammarSymbol::NON_TERMINAL)
                nonTerminals.insert(token);
        }

        return tokenSequence;
    }

    bool isNonTerminal(const std::string &value) const
    {
        return std::all_of(value.begin(), value.end(), [](char c)
                           { return std::isdigit(c) || std::isupper(c) || c == '_'; });
    }

    std::string getFirstToken(const std::string &str) const
    {
        size_t spacePos = str.find(' ');
        return (spacePos == std::string::npos) ? str : str.substr(0, spacePos);
    }

    std::string trim(const std::string &str) const
    {
        size_t start = str.find_first_not_of(" \t\n\r");
        if (start == std::string::npos)
            return "";

        size_t end = str.find_last_not_of(" \t\n\r");
        return str.substr(start, end - start + 1);
    }
    void trimAll(std::vector<std::string> &strings) const
    {
        for (std::string &str : strings)
            str = trim(str);
    }
};

#endif // GRAMMAR_PARSER_H