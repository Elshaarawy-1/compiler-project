#ifndef GRAMMAR_SYMBOL_H
#define GRAMMAR_SYMBOL_H

#include <string>

struct GrammarSymbol
{
    enum Type
    {
        TERMINAL,     // Terminal symbols (e.g., 'if', 'while')
        NON_TERMINAL, // Non-terminal symbols (e.g., EXPR, STMT)
        EPSILON       // Empty string (ε or \L)
    };

    Type type;
    std::string value;

    GrammarSymbol(Type type, const std::string &value) : type(type), value(value) {}

    bool operator<(const GrammarSymbol &other) const
    {
        return value < other.value;
    }

    std::string toString() const
    {
        switch (type)
        {
        case TERMINAL:
            return "'" + value + "'";
        case NON_TERMINAL:
            return value;
        case EPSILON:
            return "\\L";
        default:
            return "";
        }
    }
};

#endif // GRAMMAR_SYMBOL_H
