#ifndef GRAMMAR_SYMBOL_H
#define GRAMMAR_SYMBOL_H

#include <string>
#include <functional>

struct GrammarSymbol
{
    enum Type
    {
        TERMINAL,     // Terminal symbols (e.g., 'if', 'while')
        NON_TERMINAL, // Non-terminal symbols (e.g., EXPR, STMT)
        EPSILON,      // Empty string (ε or \L)
        END_MARKER    // $ - end of input marker
    };

    Type type;
    std::string value;

    GrammarSymbol() : type(TERMINAL), value("") {}

    GrammarSymbol(Type type, const std::string &value) : type(type), value(value) {}

    bool operator<(const GrammarSymbol &other) const
    {
        if (type != other.type)
            return type < other.type;
        return value < other.value;
    }

    bool operator==(const GrammarSymbol &other) const
    {
        return type == other.type && value == other.value;
    }

    bool operator!=(const GrammarSymbol &other) const
    {
        return !(*this == other);
    }

    bool isTerminal() const { return type == TERMINAL; }
    bool isNonTerminal() const { return type == NON_TERMINAL; }
    bool isEpsilon() const { return type == EPSILON; }
    bool isEndMarker() const { return type == END_MARKER; }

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
        case END_MARKER:
            return "$";
        default:
            return "";
        }
    }

    // Static factory methods for convenience
    static GrammarSymbol terminal(const std::string &value)
    {
        return GrammarSymbol(TERMINAL, value);
    }

    static GrammarSymbol nonTerminal(const std::string &value)
    {
        return GrammarSymbol(NON_TERMINAL, value);
    }

    static GrammarSymbol epsilon()
    {
        return GrammarSymbol(EPSILON, "\\L");
    }

    static GrammarSymbol endMarker()
    {
        return GrammarSymbol(END_MARKER, "$");
    }
};

// Hash function for GrammarSymbol to use in unordered containers
namespace std
{
    template <>
    struct hash<GrammarSymbol>
    {
        size_t operator()(const GrammarSymbol &symbol) const
        {
            return hash<string>()(symbol.value) ^ (hash<int>()(symbol.type) << 1);
        }
    };
}

#endif // GRAMMAR_SYMBOL_H
