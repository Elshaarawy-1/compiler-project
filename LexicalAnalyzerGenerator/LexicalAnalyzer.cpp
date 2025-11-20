#ifndef LEXICAL_ANALYZER_H
#define LEXICAL_ANALYZER_H

#include "DFA.cpp"
#include "model/Token.cpp"
#include "model/SymbolTable.cpp"
#include <fstream>
#include <vector>


class LexicalAnalyzer {

private:
    DFA minimalDfa_;
    SymbolTable symbolTable_;
    std::string inputBuffer_;
    int currentPos_;
    int lineNumber_;
    std::vector<Token> tokens_;

public:
    LexicalAnalyzer(const DFA& dfa) 
        : minimalDfa_(dfa), currentPos_(0), lineNumber_(1) {}

    void analyze(const std::string& inputFile) {
        loadInput(inputFile);
        
        while (currentPos_ < inputBuffer_.length()) {
            skipWhitespace();
            
            if (currentPos_ >= inputBuffer_.length()) break;
            
            Token token = getNextToken();
            
            if (token.getType() == "ERROR") {
                handleError(token);
            } else {
                tokens_.push_back(token);
                
                // If it's an identifier, add to symbol table
                if (token.getType() == "id") {
                    symbolTable_.insert(token);
                }
            }
        }
    }

    void loadInput(const std::string& filename) {
        std::ifstream file(filename);
        if (!file) {
            throw std::runtime_error("Cannot open input file");
        }
        inputBuffer_ = std::string((std::istreambuf_iterator<char>(file)),
                                   std::istreambuf_iterator<char>());
    }

    void skipWhitespace() {
        while (currentPos_ < inputBuffer_.length() && 
               isspace(inputBuffer_[currentPos_])) {
            if (inputBuffer_[currentPos_] == '\n') {
                lineNumber_++;
            }
            currentPos_++;
        }
    }

    Token getNextToken() {
        std::string lexeme = "";
        auto startStates = minimalDfa_.getStartStates();
        if (startStates.empty()) {
            throw std::runtime_error("DFA has no start state");
        }
        
        std::shared_ptr<State> currentState = *startStates.begin();
        std::shared_ptr<State> lastAcceptingState = nullptr;
        int lastAcceptingPos = currentPos_;
        std::string lastAcceptingType = "";
        
        int pos = currentPos_;
        while (pos < inputBuffer_.length()) {
            char ch = inputBuffer_[pos];
            
            auto nextStates = currentState->move(ch);
            
            if (nextStates.empty()) {
                break;
            }
            
            currentState = *nextStates.begin();
            lexeme += ch;
            pos++;
            
            if (currentState->isAcceptingState()) {
                lastAcceptingState = currentState;
                lastAcceptingPos = pos;
                lastAcceptingType = extractTokenType(currentState->getName());
            }
        }
        
        if (lastAcceptingState != nullptr) {
            lexeme = inputBuffer_.substr(currentPos_, lastAcceptingPos - currentPos_);
            currentPos_ = lastAcceptingPos;
            
            if (lastAcceptingType == "id" && isKeyword(lexeme)) {
                lastAcceptingType = "keyword";
            }
            
            return Token(lastAcceptingType, lexeme, lineNumber_);
        }
        
        return Token("ERROR", std::string(1, inputBuffer_[currentPos_++]), lineNumber_);
    }

    void handleError(const Token& errorToken) {
        std::cerr << "Error at line " << lineNumber_ 
                  << ": Unexpected character '" << errorToken.getLexeme() << "'\n";
        // Continue scanning (panic mode recovery)
    }

    std::string extractTokenType(const std::string& stateName) {
        size_t i = 0;
        while (i < stateName.length() && isdigit(stateName[i])) {
            i++;
        }
        i++;
        return stateName.substr(i);
    }

    bool isKeyword(const std::string& lexeme) {
        static std::unordered_set<std::string> keywords = {
            "int", "float", "boolean", "if", "else", "while"
        };
        return keywords.find(lexeme) != keywords.end();
    }

    void printTokens(const std::string& outputFile) {
        std::ofstream out(outputFile);
        for (const auto& token : tokens_) {
            // out << token.toString() << "\n";
            out << token.getType() << "\n";
        }
    }
    
    void printSymbolTable() {
        symbolTable_.print();
    }

};

#endif