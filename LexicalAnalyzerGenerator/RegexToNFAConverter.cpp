#ifndef REGEX_TO_NFA_CONVERTER_H
#define REGEX_TO_NFA_CONVERTER_H

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <stack>
#include <sstream>
#include <memory>
#include "NFA.cpp"

/**
 * @class RegexToNfaConverter
 * @brief Converts regular expressions in postfix notation to NFAs
 *
 * This class handles the conversion of regular expressions and definitions
 * to Non-deterministic Finite Automata. It supports standard regex operations
 * including concatenation, alternation, Kleene closure, and positive closure.
 * It also handles keywords, punctuations, and regular definitions.
 */
class RegexToNfaConverter
{
private:
    // Maps for storing postfix expressions and definitions
    std::unordered_map<std::string, std::string> postfixExpressionsMap_;
    std::unordered_map<std::string, std::string> postfixDefinitionsMap_;
    std::vector<std::string> orderedDefinitions_;

    // Maps for storing converted NFAs
    std::unordered_map<std::string, NFA> expressionToNfaMap_;
    std::unordered_map<std::string, NFA> definitionToNfaMap_;

    // Special token handling
    std::string keywordsPostfix_;
    std::string punctuationsPostfix_;
    NFA keywordsNfa_;
    NFA punctuationsNfa_;
    NFA completeNfa_;

    // Stack for NFA construction during conversion
    std::stack<NFA> nfaStack_;

    // Supported NFA operations
    const std::unordered_set<std::string> supportedOperations_ = {
        "+", // Positive closure
        "*", // Kleene closure
        "|", // Alternation (union)
        "%"  // Concatenation
    };

public:
    /**
     * @brief Constructs converter and initiates conversion process
     * @param postfixExpressions Map of expression names to postfix notation
     * @param postfixDefinitions Map of definition names to postfix notation
     * @param orderedDefinitions Vector of definition names in order of dependency
     * @param keywords Postfix representation of keywords
     * @param punctuations Postfix representation of punctuations
     */
    RegexToNfaConverter(const std::unordered_map<std::string, std::string> &postfixExpressions,
                        const std::unordered_map<std::string, std::string> &postfixDefinitions,
                        const std::vector<std::string> &orderedDefinitions,
                        const std::string &keywords,
                        const std::string &punctuations)
        : postfixExpressionsMap_(postfixExpressions),
          postfixDefinitionsMap_(postfixDefinitions),
          orderedDefinitions_(orderedDefinitions),
          keywordsPostfix_(keywords),
          punctuationsPostfix_(punctuations)
    {

        convertExpressionsToNfas();
    }

    NFA getCompleteNfa() const
    {
        return completeNfa_;
    }

private:
    /**
     * @brief Main conversion method that orchestrates the entire process
     *
     * This method:
     * 1. Expands definitions recursively
     * 2. Converts all postfix expressions to NFAs
     * 3. Converts keywords and punctuations to NFAs
     * 4. Combines all NFAs using union operation
     */
    void convertExpressionsToNfas()
    {
        // Expand all regular definitions
        expandDefinitions();

        // Convert postfix expressions to NFAs
        convertPostfixExpressionsToNfas();

        // Convert keywords and punctuations to NFAs
        convertKeywordsAndPunctuationsToNfas();

        // Combine all NFAs into a single complete NFA
        clearStack();

        for (auto &entry : expressionToNfaMap_)
            nfaStack_.push(entry.second);

        nfaStack_.push(keywordsNfa_);
        nfaStack_.push(punctuationsNfa_);

        completeNfa_ = combineNfasUsingUnion();
    }

    /**
     * @brief Expands all regular definitions by replacing references with their values
     *
     * Recursively replaces definition references in other definitions until
     * all definitions are fully expanded.
     */
    void expandDefinitions()
    {
        for (auto &entry : postfixDefinitionsMap_)
        {
            std::vector<std::string> tokens = tokenize(entry.second);

            for (const std::string &token : tokens)
            {
                if (isRegularDefinition(token))
                {
                    size_t position = entry.second.find(token);
                    if (position != std::string::npos)
                    {
                        entry.second.replace(position, token.size(),
                                             postfixDefinitionsMap_[token]);
                    }
                }
            }
        }
    }

    /**
     * @brief Converts all postfix expressions to their corresponding NFAs
     */
    void convertPostfixExpressionsToNfas()
    {
        for (const auto &entry : postfixExpressionsMap_)
        {
            NFA nfa = convertPostfixToNfa(entry.second);
            expressionToNfaMap_[entry.first] = nfa;
            nameEndStates(nfa, entry.first);
        }
    }

    /**
     * @brief Names and marks end states as accepting for a given NFA
     * @param nfa The NFA whose end states to name
     * @param name The name to assign to end states
     */
    static void nameEndStates(const NFA &nfa, const std::string &name)
    {
        std::set<std::shared_ptr<State>> endStates = nfa.getEndStates();
        for (auto &endState : endStates)
        {
            endState->setName(name);
            endState->makeAccepted();
        }
    }

    /**
     * @brief Converts a postfix expression to an NFA
     * @param postfixExpression The postfix expression string
     * @return The constructed NFA
     *
     * Uses a stack-based approach to build the NFA by processing
     * tokens from left to right.
     */
    NFA convertPostfixToNfa(const std::string &postfixExpression)
    {
        clearStack();

        for (const std::string &token : tokenize(postfixExpression))
        {
            if (isOperator(token))
                performOperation(token);
            else
                addTokenToStack(token);
        }

        // The remaining NFA is the final result
        return nfaStack_.top();
    }

    /**
     * @brief Tokenizes a string by whitespace
     * @param str The string to tokenize
     * @return Vector of tokens
     */
    static std::vector<std::string> tokenize(const std::string &str)
    {
        std::istringstream stream(str);
        std::vector<std::string> tokens;
        std::string token;

        while (stream >> token)
            tokens.push_back(token);

        return tokens;
    }

    bool isOperator(const std::string &token) const
    {
        return supportedOperations_.find(token) != supportedOperations_.end();
    }

    /**
     * @brief Performs an NFA operation based on the operator
     * @param op The operator string ("+", "*", "|", or "%")
     */
    void performOperation(const std::string &op)
    {
        if (op == "*" || op == "+")
            performUnaryOperation(op);
        else if (op == "|" || op == "%")
            performBinaryOperation(op);
    }

    /**
     * @brief Performs a unary operation (Kleene or positive closure)
     * @param op The operator ("*" or "+")
     */
    void performUnaryOperation(const std::string &op)
    {
        if (!nfaStack_.empty())
        {
            NFA nfa = nfaStack_.top();
            nfaStack_.pop();

            NFA result = (op == "*") ? *nfa : +nfa;
            nfaStack_.push(result);
        }
    }

    /**
     * @brief Performs a binary operation (union or concatenation)
     * @param op The operator ("|" or "%")
     */
    void performBinaryOperation(const std::string &op)
    {
        if (nfaStack_.size() >= 2)
        {
            NFA rightNfa = nfaStack_.top();
            nfaStack_.pop();
            NFA leftNfa = nfaStack_.top();
            nfaStack_.pop();

            NFA result = (op == "|") ? leftNfa | rightNfa : leftNfa % rightNfa;
            nfaStack_.push(result);
        }
    }

    NFA convertDefinitionToNfa(const std::string &postfixDefinition)
    {
        for (const std::string &token : tokenize(postfixDefinition))
        {
            if (isOperator(token))
                performOperation(token);
            else
                addTokenToStack(token);
        }
        return nfaStack_.top();
    }

    void addTokenToStack(std::string token)
    {
        // Handle lambda (empty string) transition
        if (token == "\\L")
        {
            NFA lambdaNfa = createLambdaNfa();
            nfaStack_.push(lambdaNfa);
            return;
        }

        // Remove escape characters
        removeEscapeCharacters(token);

        // Check if token is a regular definition
        if (isRegularDefinition(token))
        {
            NFA nfa = convertDefinitionToNfa(postfixDefinitionsMap_[token]);
            nfaStack_.push(nfa);
        }
        else
        {
            // Create NFA from literal or string
            NFA nfa;
            if (token.size() == 1)
                nfa.createFromLiteral(token[0]);
            else
                nfa.createFromString(token);
            nfaStack_.push(nfa);
        }
    }

    NFA createLambdaNfa() const
    {
        NFA lambdaNfa;
        auto startState = std::make_shared<State>();
        auto endState = std::make_shared<State>();

        startState->addEpsilonTransition(endState);
        lambdaNfa.addStartState(startState);
        lambdaNfa.addEndState(endState);

        return lambdaNfa;
    }

    bool isRegularDefinition(const std::string &token) const
    {
        return postfixDefinitionsMap_.find(token) != postfixDefinitionsMap_.end();
    }

    void convertKeywordsAndPunctuationsToNfas()
    {
        keywordsNfa_ = convertTokenSequenceToNfa(keywordsPostfix_);
        punctuationsNfa_ = convertTokenSequenceToNfa(punctuationsPostfix_);
    }

    NFA convertTokenSequenceToNfa(const std::string &postfix)
    {
        std::vector<std::string> tokens = tokenize(postfix);

        clearStack();

        for (std::string token : tokens)
        {
            removeEscapeCharacters(token);
            addTokenToStack(token);
            nameEndStates(nfaStack_.top(), token);
        }

        return combineNfasUsingUnion();
    }

    NFA combineNfasUsingUnion()
    {
        while (nfaStack_.size() > 1)
            performOperation("|");

        NFA result = nfaStack_.top();
        nfaStack_.pop();

        return result;
    }

    void removeEscapeCharacters(std::string &token) const
    {
        std::string result;

        for (size_t i = 0; i < token.size(); ++i)
        {
            // If we find a backslash and it's not at the end
            if (token[i] == '\\' && i + 1 < token.size())
            {
                // Handle double backslash case
                if (token[i + 1] == '\\')
                {
                    result += '\\'; // Add single backslash
                    ++i;            // Skip the second backslash
                }
                else
                {
                    // Keep the escaped character without the backslash
                    result += token[i + 1];
                    ++i; // Skip the escaped character
                }
            }
            else
            {
                // Keep non-backslash characters as they are
                result += token[i];
            }
        }

        token = result;
    }

    void clearStack()
    {
        nfaStack_ = std::stack<NFA>();
    }
};

#endif // REGEX_TO_NFA_CONVERTER_H