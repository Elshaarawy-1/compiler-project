#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include <unordered_map>
#include <string>
#include "Token.cpp"
#include <iostream>


class SymbolTable {
private:
    std::unordered_map<std::string, Token> table_;
    
public:
    void insert(const Token& token) {
        if (table_.find(token.getLexeme()) == table_.end()) {
            table_[token.getLexeme()] = token;
        }
    }
    
    bool contains(const std::string& lexeme) const {
        return table_.find(lexeme) != table_.end();
    }
    
    Token lookup(const std::string& lexeme) const {
        return table_.at(lexeme);
    }
    
    void print() const {
        std::cout << "\n=== Symbol Table ===\n";
        for (const auto& [lexeme, token] : table_) {
            std::cout << lexeme << " (line " << token.getLine() << ")\n";
        }
    }
};

#endif