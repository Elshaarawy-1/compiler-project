#ifndef POSTFIX_CONVERTER_H
#define POSTFIX_CONVERTER_H

#include <string>
#include <vector>
#include <stack>
#include <algorithm>
#include <stdexcept>

class PostfixConverter
{
private:
    std::vector<char> operators_;

    bool isOperator(char c) const
    {
        return std::find(operators_.begin(), operators_.end(), c) != operators_.end();
    }

    /**
     * @brief Compares the precedence of two operators
     * @param op1 First operator
     * @param op2 Second operator
     * @return 1 if op1 has lower precedence, -1 if higher, 0 if equal
     */
    int comparePrecedence(char op1, char op2) const
    {
        auto it1 = std::find(operators_.begin(), operators_.end(), op1);
        auto it2 = std::find(operators_.begin(), operators_.end(), op2);

        if (it1 == operators_.end() || it2 == operators_.end())
            throw std::invalid_argument("Invalid operator provided for comparison");

        int precedence1 = std::distance(operators_.begin(), it1);
        int precedence2 = std::distance(operators_.begin(), it2);

        if (precedence1 > precedence2)
            return 1; // op1 has lower precedence
        else if (precedence1 < precedence2)
            return -1; // op1 has higher precedence
        return 0;      // Equal precedence
    }

    void addSpaceIfNeeded(std::string &postfix) const
    {
        if (!postfix.empty() && postfix.back() != ' ')
            postfix += ' ';
    }

public:
    /**
     * @brief Constructs the converter with predefined operator precedence
     *
     * Operator precedence (lowest to highest):
     * - Parentheses: ), (
     * - Union: |
     * - Concatenation: %
     * - Positive Closure: +
     * - Kleene Closure: *
     * - Subtraction: -
     */
    PostfixConverter()
    {
        operators_ = {')', '(', '|', '%', '+', '*', '-'};
    }

    /**
     * @brief Converts an infix expression to postfix notation
     * @param infix The infix expression string
     * @return The postfix expression string
     *
     * This method implements the Shunting Yard algorithm to convert infix
     * expressions to postfix. It handles:
     * - Escaped characters (prefixed with backslash)
     * - Parentheses for grouping
     * - Operator precedence
     * - Proper spacing between tokens
     */
    std::string convert(const std::string &infix)
    {
        std::string postfix;
        std::stack<char> operatorStack;

        for (size_t i = 0; i < infix.length(); ++i)
        {
            char currentChar = infix[i];

            // Handle escaped characters
            if (currentChar == '\\')
            {
                postfix += currentChar;
                if (i + 1 < infix.length())
                    postfix += infix[++i];

                continue;
            }

            // Handle opening parenthesis
            if (currentChar == '(')
            {
                operatorStack.push(currentChar);
                continue;
            }

            // Handle operators (including closing parenthesis)
            if (isOperator(currentChar))
            {
                addSpaceIfNeeded(postfix);

                // Pop operators with lower or equal precedence
                while (!operatorStack.empty() &&
                       isOperator(operatorStack.top()) &&
                       comparePrecedence(operatorStack.top(), currentChar) >= 0)
                {

                    char topOp = operatorStack.top();
                    operatorStack.pop();

                    // Stop at matching parenthesis
                    if (topOp == '(' && currentChar == ')')
                        break;

                    postfix += topOp;
                    postfix += ' ';
                }

                // Push operator if it's not a closing parenthesis
                if (currentChar != ')')
                    operatorStack.push(currentChar);
            }
            else
            {
                // Handle operands
                postfix += currentChar;
            }
        }

        // Pop remaining operators from stack
        while (!operatorStack.empty())
        {
            addSpaceIfNeeded(postfix);
            postfix += operatorStack.top();
            operatorStack.pop();
        }

        return postfix;
    }
};

#endif // POSTFIX_CONVERTER_H