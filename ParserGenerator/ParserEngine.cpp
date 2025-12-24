#ifndef PARSER_ENGINE_H
#define PARSER_ENGINE_H

#include <iostream>
#include <vector>
#include <stack>
#include <string>
#include <functional>
#include <fstream>
#include <deque>
#include "../model/GrammarSymbol.cpp"
#include "../model/Token.cpp"
#include "PredictiveParser.cpp"

/**
 * @brief Stack-based LL(1) Parser Engine with panic-mode error recovery
 *
 * This class implements a top-down predictive parser that:
 * - Uses a parsing stack and the LL(1) parsing table
 * - Processes tokens from a lexical analyzer on-demand
 * - Implements panic-mode error recovery
 * - Generates the leftmost derivation as sentential forms
 */
class ParserEngine
{
public:
    using TokenProvider = std::function<Token()>;

    struct ParseResult
    {
        bool success;
        std::vector<std::string> derivation;    // Sentential forms (leftmost derivation)
        std::vector<std::string> errors;        // Error messages
        std::vector<std::string> parseActions;  // Detailed parse actions (for debugging)

        ParseResult() : success(true) {}
    };

private:
    const PredictiveParser &predictiveParser_;
    std::stack<GrammarSymbol> parseStack_;
    ParseResult result_;

    // Current sentential form (for output)
    std::deque<GrammarSymbol> sententialForm_;

    // Current token from lexer
    Token currentToken_;
    TokenProvider tokenProvider_;
    bool hasMoreTokens_;

public:
    explicit ParserEngine(const PredictiveParser &predictiveParser)
        : predictiveParser_(predictiveParser), hasMoreTokens_(true) {}

    ParseResult parse(TokenProvider tokenProvider)
    {
        result_ = ParseResult();
        tokenProvider_ = tokenProvider;
        hasMoreTokens_ = true;

        initializeStack();
        advanceToken();

        // Record initial sentential form (start symbol)
        recordSententialForm();

        while (!parseStack_.empty())
        {
            GrammarSymbol top = parseStack_.top();
            GrammarSymbol input = currentInputSymbol();

            logAction("Stack top: " + top.toString() + ", Input: " + input.toString());

            if (top.isTerminal() || top.isEndMarker())
            {
                handleTerminal(top, input);
            }
            else if (top.isEpsilon())
            {
                parseStack_.pop();
                logAction("Pop epsilon");
            }
            else if (top.isNonTerminal())
            {
                handleNonTerminal(top, input);
            }
        }

        if (hasMoreTokens_ && currentToken_.getType() != "$")
        {
            reportError("Unexpected tokens after parsing completed");
            result_.success = false;
        }

        return result_;
    }

    void writeDerivationToFile(const std::string &filename) const
    {
        std::ofstream outFile(filename);
        if (!outFile.is_open())
        {
            std::cerr << "Error: Could not open file " << filename << std::endl;
            return;
        }

        for (const auto &step : result_.derivation)
        {
            outFile << step << "\n";
        }

        outFile.close();
    }

    void printResult() const
    {
        std::cout << "\n=== Parse Result ===\n";
        std::cout << "Status: " << (result_.success ? "SUCCESS" : "FAILED") << "\n";

        if (!result_.errors.empty())
        {
            std::cout << "\nErrors:\n";
            for (const auto &error : result_.errors)
            {
                std::cout << "  " << error << "\n";
            }
        }

        std::cout << "\nLeftmost Derivation (Sentential Forms):\n";
        for (const auto &step : result_.derivation)
        {
            std::cout << step << "\n";
        }
    }

private:
    void initializeStack()
    {
        while (!parseStack_.empty())
            parseStack_.pop();

        sententialForm_.clear();

        parseStack_.push(GrammarSymbol::endMarker());
        parseStack_.push(predictiveParser_.getStartSymbol());

        // Initialize sentential form with start symbol
        sententialForm_.push_back(predictiveParser_.getStartSymbol());
    }

    void advanceToken()
    {
        if (hasMoreTokens_)
        {
            currentToken_ = tokenProvider_();

            if (currentToken_.getType() == "$" || currentToken_.getType().empty())
            {
                hasMoreTokens_ = false;
                currentToken_ = Token("$", "$", currentToken_.getLine());
            }
        }
    }

    GrammarSymbol currentInputSymbol() const
    {
        if (currentToken_.getType() == "$")
        {
            return GrammarSymbol::endMarker();
        }
        return GrammarSymbol::terminal(currentToken_.getType());
    }

    void handleTerminal(const GrammarSymbol &top, const GrammarSymbol &input)
    {
        if (top == input)
        {
            parseStack_.pop();
            
            // Replace terminal in sentential form with the actual lexeme, then record
            replaceFirstTerminalWithLexeme(currentToken_.getLexeme());
            recordSententialForm();
            
            // Now remove the matched terminal from sentential form for next steps
            removeFirstTerminal();
            
            logAction("Match: " + top.toString());
            advanceToken();
        }
        else
        {
            reportError("Expected '" + top.value + "' but found '" + input.value + "'");
            result_.success = false;
            parseStack_.pop();
            
            // Remove from sentential form too
            removeFirstTerminal();
            
            logAction("Error recovery: popped expected terminal " + top.toString());
        }
    }

    void handleNonTerminal(const GrammarSymbol &top, const GrammarSymbol &input)
    {
        auto entry = predictiveParser_.getTableEntry(top, input);

        if (!entry.isError)
        {
            parseStack_.pop();
            pushProductionReversed(entry.rhs);

            // Update sentential form: replace leftmost non-terminal with production RHS
            replaceLeftmostNonTerminal(top, entry.rhs);
            recordSententialForm();

            logAction("Expand: " + top.toString() + " -> " + productionToString(entry.rhs));
        }
        else if (entry.isSync)
        {
            reportError("Sync error at " + top.toString() + " with input " + input.toString());
            result_.success = false;
            parseStack_.pop();
            removeLeftmostNonTerminal(top);
            logAction("Error recovery (sync): popped " + top.toString());
        }
        else
        {
            reportError("No production for " + top.toString() + " with input '" + input.value + "'");
            result_.success = false;
            panicModeRecovery(top);
        }
    }

    void pushProductionReversed(const std::vector<GrammarSymbol> &production)
    {
        if (production.size() == 1 && production[0].isEpsilon())
        {
            return;
        }

        for (auto it = production.rbegin(); it != production.rend(); ++it)
        {
            if (!it->isEpsilon())
            {
                parseStack_.push(*it);
            }
        }
    }

    void replaceLeftmostNonTerminal(const GrammarSymbol &nonTerminal, const std::vector<GrammarSymbol> &replacement)
    {
        for (auto it = sententialForm_.begin(); it != sententialForm_.end(); ++it)
        {
            if (it->isNonTerminal() && it->value == nonTerminal.value)
            {
                it = sententialForm_.erase(it);
                
                // Insert replacement (skip epsilon)
                if (!(replacement.size() == 1 && replacement[0].isEpsilon()))
                {
                    for (const auto &sym : replacement)
                    {
                        if (!sym.isEpsilon())
                        {
                            it = sententialForm_.insert(it, sym);
                            ++it;
                        }
                    }
                }
                return;
            }
        }
    }

    void removeLeftmostNonTerminal(const GrammarSymbol &nonTerminal)
    {
        for (auto it = sententialForm_.begin(); it != sententialForm_.end(); ++it)
        {
            if (it->isNonTerminal() && it->value == nonTerminal.value)
            {
                sententialForm_.erase(it);
                return;
            }
        }
    }

    void replaceFirstTerminalWithLexeme(const std::string &lexeme)
    {
        for (auto it = sententialForm_.begin(); it != sententialForm_.end(); ++it)
        {
            if (it->isTerminal())
            {
                // Replace with lexeme value
                it->value = lexeme;
                return;
            }
        }
    }

    void removeFirstTerminal()
    {
        for (auto it = sententialForm_.begin(); it != sententialForm_.end(); ++it)
        {
            if (it->isTerminal())
            {
                sententialForm_.erase(it);
                return;
            }
        }
    }

    void recordSententialForm()
    {
        std::string form = sententialFormToString();
        if (!form.empty())
        {
            result_.derivation.push_back(form);
        }
    }

    std::string sententialFormToString() const
    {
        std::string result;
        bool first = true;
        for (const auto &sym : sententialForm_)
        {
            if (sym.isEpsilon())
                continue;
            
            if (!first)
                result += " ";
            first = false;
            
            result += sym.value;
        }
        return result;
    }

    void panicModeRecovery(const GrammarSymbol &nonTerminal)
    {
        logAction("Panic mode: skipping input for " + nonTerminal.toString());

        const auto &followSet = predictiveParser_.getFollowSetsRaw().at(nonTerminal);

        while (hasMoreTokens_ || currentToken_.getType() == "$")
        {
            GrammarSymbol input = currentInputSymbol();

            if (followSet.find(input) != followSet.end())
            {
                logAction("Found sync point: " + input.toString());
                parseStack_.pop();
                removeLeftmostNonTerminal(nonTerminal);
                return;
            }

            auto entry = predictiveParser_.getTableEntry(nonTerminal, input);
            if (!entry.isError)
            {
                logAction("Found recovery point: " + input.toString());
                return;
            }

            if (input.isEndMarker())
            {
                parseStack_.pop();
                removeLeftmostNonTerminal(nonTerminal);
                return;
            }

            logAction("Skipping token: " + currentToken_.getType());
            advanceToken();
        }

        parseStack_.pop();
        removeLeftmostNonTerminal(nonTerminal);
    }

    void reportError(const std::string &message)
    {
        std::string errorMsg = "Error at line " + std::to_string(currentToken_.getLine()) +
                               ": " + message;
        result_.errors.push_back(errorMsg);
        std::cerr << errorMsg << std::endl;
    }

    void logAction(const std::string &action)
    {
        result_.parseActions.push_back(action);
    }

    std::string productionToString(const std::vector<GrammarSymbol> &production) const
    {
        if (production.empty())
            return "ε";

        std::string result;
        for (size_t i = 0; i < production.size(); ++i)
        {
            result += production[i].toString();
            if (i < production.size() - 1)
                result += " ";
        }
        return result;
    }
};

#endif // PARSER_ENGINE_H
