#ifndef LL1_PARSER_H
#define LL1_PARSER_H

#include <iostream>
#include <vector>
#include <map>
#include <stack>
#include <string>
#include <memory>
#include <utility>

#include "../LexicalAnalyzerGenerator/LexicalAnalyzer.cpp"

/**
 * @brief Implements an LL(1) predictive parser with error recovery
 *
 * This parser uses a parsing table to perform top-down predictive parsing.
 * It includes panic-mode error recovery using synchronization tokens and
 * generates both derivation steps and detailed parsing output.
 */
class LL1Parser
{
private:
    static constexpr const char *EPSILON_SYMBOL = "\\L";
    static constexpr const char *SYNC_SYMBOL = "sync";
    static constexpr const char *END_MARKER = "$";

    std::shared_ptr<LexicalAnalyzer> lexicalAnalyzer_;
    std::map<std::string, std::map<std::string, std::vector<std::string>>> parseTable_;
    std::string startSymbol_;

public:
    LL1Parser(std::shared_ptr<LexicalAnalyzer> lexicalAnalyzer,
              const std::map<std::string, std::map<std::string, std::vector<std::string>>> &parsingTable,
              const std::string &startSymbol)
        : lexicalAnalyzer_(lexicalAnalyzer),
          parseTable_(parsingTable),
          startSymbol_(startSymbol) {}

    /**
     * @brief Parses the input token stream
     * @return Pair of (derivation steps, parse output with success/error messages)
     *
     * The parser uses a stack-based predictive parsing algorithm:
     * 1. Initialize stack with $ and start symbol
     * 2. Match terminals and expand non-terminals using parsing table
     * 3. Handle errors using panic-mode recovery
     * 4. Generate leftmost derivation steps
     */
    std::pair<std::vector<std::string>, std::vector<std::pair<bool, std::string>>> parse()
    {
        std::vector<std::pair<bool, std::string>> parseOutput;
        std::vector<std::string> derivationSteps;

        std::stack<std::string> parseStack = initializeParseStack();
        std::string currentToken = fetchNextToken();

        derivationSteps.push_back(stackToString(parseStack));

        while (!isParsingComplete(parseStack))
        {
            std::cout << "Current Token: " << currentToken << "\n";
            std::string topSymbol = parseStack.top();

            if (isTerminal(topSymbol))
                processTerminal(topSymbol, currentToken, parseStack, parseOutput);
            else
                processNonTerminal(topSymbol, currentToken, parseStack, parseOutput);

            derivationSteps.push_back(buildDerivationStep(parseStack));
        }

        finalizeParsing(parseStack, currentToken, parseOutput);
        return {derivationSteps, parseOutput};
    }

    void printParseResults(const std::vector<std::string> &derivationSteps,
                           const std::vector<std::pair<bool, std::string>> &parseOutput) const
    {
        printDerivationSteps(derivationSteps);
        printParseOutput(parseOutput);
    }

private:
    std::string fetchNextToken()
    {
        Token token = lexicalAnalyzer_->getNextToken();
        std::cout << "Type: " << token.getType() << ", Lexeme: " << token.getLexeme() << "\n";

        return token.getType();
    }

    void processTerminal(const std::string &terminalSymbol,
                         std::string &currentToken,
                         std::stack<std::string> &parseStack,
                         std::vector<std::pair<bool, std::string>> &parseOutput)
    {
        if (terminalSymbol == currentToken)
        {
            // Match successful
            currentToken = fetchNextToken();
        }
        else
        {
            // Mismatch: insert missing terminal (error recovery)
            std::string errorMsg = "Error: Expected '" + terminalSymbol +
                                   "' but found '" + currentToken +
                                   "'. Inserting '" + terminalSymbol + "'.";
            parseOutput.emplace_back(false, errorMsg);
        }
        parseStack.pop();
    }

    void processNonTerminal(const std::string &nonTerminal,
                            std::string &currentToken,
                            std::stack<std::string> &parseStack,
                            std::vector<std::pair<bool, std::string>> &parseOutput)
    {
        if (isTableEntryEmpty(nonTerminal, currentToken))
            handleEmptyTableEntry(nonTerminal, currentToken, parseOutput);
        else
            expandNonTerminal(nonTerminal, currentToken, parseStack, parseOutput);
    }

    void expandNonTerminal(const std::string &nonTerminal,
                           const std::string &currentToken,
                           std::stack<std::string> &parseStack,
                           std::vector<std::pair<bool, std::string>> &parseOutput)
    {
        parseStack.pop();
        const std::vector<std::string> &production = parseTable_[nonTerminal][currentToken];

        if (isSyncEntry(production))
        {
            // Synchronization point: pop non-terminal without expansion
            std::string errorMsg = "Error: Sync point reached for '" + nonTerminal +
                                   "'. Skipping non-terminal.";
            parseOutput.emplace_back(false, errorMsg);
        }
        else
        {
            // Valid production: record and expand
            std::string productionStr = nonTerminal + " -> " + productionToString(production);
            parseOutput.emplace_back(true, productionStr);
            pushProduction(production, parseStack);
        }
    }

    void handleEmptyTableEntry(const std::string &nonTerminal,
                               std::string &currentToken,
                               std::vector<std::pair<bool, std::string>> &parseOutput)
    {
        std::string errorMsg = "Error: No parsing rule for '" + nonTerminal +
                               "' with token '" + currentToken +
                               "'. Skipping token.";
        parseOutput.emplace_back(false, errorMsg);
        currentToken = fetchNextToken();
    }

    void pushProduction(const std::vector<std::string> &production,
                        std::stack<std::string> &parseStack)
    {
        if (isEpsilonProduction(production))
            return; // Epsilon productions don't add anything to stack

        // Push in reverse order for left-to-right processing
        for (auto it = production.rbegin(); it != production.rend(); ++it)
            parseStack.push(*it);
    }

    void finalizeParsing(const std::stack<std::string> &parseStack,
                         const std::string &currentToken,
                         std::vector<std::pair<bool, std::string>> &parseOutput)
    {
        if (parseStack.top() == END_MARKER && currentToken == END_MARKER)
            parseOutput.emplace_back(true, "Parsing succeeded! Input is syntactically valid.");
        else
            parseOutput.emplace_back(false, "Parsing failed. Input contains syntax errors.");
    }

    std::stack<std::string> initializeParseStack() const
    {
        std::stack<std::string> parseStack;
        parseStack.push(END_MARKER);
        parseStack.push(startSymbol_);
        return parseStack;
    }

    bool isParsingComplete(const std::stack<std::string> &parseStack) const
    {
        return parseStack.size() <= 1;
    }

    bool isTableEntryEmpty(const std::string &nonTerminal, const std::string &token) const
    {
        auto it = parseTable_.find(nonTerminal);
        if (it == parseTable_.end())
            return true;
        return it->second.find(token) == it->second.end();
    }

    bool isTerminal(const std::string &symbol) const
    {
        return parseTable_.find(symbol) == parseTable_.end();
    }

    bool isEpsilonProduction(const std::vector<std::string> &production) const
    {
        return production.size() == 1 && production[0] == EPSILON_SYMBOL;
    }

    bool isSyncEntry(const std::vector<std::string> &production) const
    {
        return production.size() == 1 && production[0] == SYNC_SYMBOL;
    }

    std::string productionToString(const std::vector<std::string> &production) const
    {
        std::string result;
        for (const auto &symbol : production)
        {
            if (!result.empty())
                result += " ";
            result += symbol;
        }
        return result;
    }

    std::string stackToString(std::stack<std::string> parseStack) const
    {
        std::string result;
        std::stack<std::string> tempStack;

        // Reverse stack to get bottom-to-top order
        while (!parseStack.empty())
        {
            tempStack.push(parseStack.top());
            parseStack.pop();
        }

        // Build string
        while (!tempStack.empty())
        {
            if (!result.empty())
                result += " ";
            result += tempStack.top();
            tempStack.pop();
        }

        return result;
    }

    std::string buildDerivationStep(const std::stack<std::string> &parseStack) const
    {
        return stackToString(parseStack);
    }

    void printDerivationSteps(const std::vector<std::string> &derivationSteps) const
    {
        std::cout << "\nLeftmost Derivation:\n";
        std::cout << std::string(80, '=') << "\n";

        for (size_t i = 0; i < derivationSteps.size(); ++i)
            std::cout << "Step " << i << ": " << derivationSteps[i] << "\n";
        std::cout << std::string(80, '=') << "\n";
    }

    void printParseOutput(const std::vector<std::pair<bool, std::string>> &parseOutput) const
    {
        std::cout << "\nParsing Output:\n";
        std::cout << std::string(80, '=') << "\n";

        for (const auto &[success, message] : parseOutput)
        {
            std::string prefix = success ? "[OK]  " : "[ERR] ";
            std::cout << prefix << message << "\n";
        }
        std::cout << std::string(80, '=') << "\n";
    }
};

#endif // LL1_PARSER_H