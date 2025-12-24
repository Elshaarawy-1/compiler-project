#ifndef LEXICAL_ANALYZER_H
#define LEXICAL_ANALYZER_H

#include "DFA.cpp"
#include "model/Token.cpp"
#include "model/SymbolTable.cpp"
#include <fstream>
#include <vector>
#include <functional>

/**
 * @brief Lexical Analyzer that tokenizes input programs
 * 
 * This class can operate in two modes:
 * 1. Batch mode: analyze() tokenizes entire file at once
 * 2. On-demand mode: getNextToken() returns tokens one at a time (for parser integration)
 */
class LexicalAnalyzer {

private:
    DFA minimalDfa_;
    SymbolTable symbolTable_;
    std::string inputBuffer_;
    int currentPos_;
    int lineNumber_;
    std::vector<Token> tokens_;
    bool endOfInput_;

public:
    LexicalAnalyzer(const DFA& dfa) 
        : minimalDfa_(dfa), currentPos_(0), lineNumber_(1), endOfInput_(false) {}

    /**
     * @brief Loads input from a file for tokenization
     * @param inputFile Path to the input file
     */
    void loadInput(const std::string& inputFile) {
        std::ifstream file(inputFile);
        if (!file) {
            throw std::runtime_error("Cannot open input file: " + inputFile);
        }
        inputBuffer_ = std::string((std::istreambuf_iterator<char>(file)),
                                   std::istreambuf_iterator<char>());
        currentPos_ = 0;
        lineNumber_ = 1;
        endOfInput_ = false;
        tokens_.clear();
    }

    /**
     * @brief Loads input from a string for tokenization
     * @param input The input string to tokenize
     */
    void loadInputString(const std::string& input) {
        inputBuffer_ = input;
        currentPos_ = 0;
        lineNumber_ = 1;
        endOfInput_ = false;
        tokens_.clear();
    }

    /**
     * @brief Gets the next token from the input (on-demand mode)
     * @return The next token, or a token with type "$" at end of input
     * 
     * This method is designed for integration with the parser.
     * It returns tokens one at a time as requested.
     */
    Token getNextToken() {
        skipWhitespace();
        
        if (currentPos_ >= inputBuffer_.length()) {
            endOfInput_ = true;
            return Token("$", "$", lineNumber_);
        }
        
        Token token = scanNextToken();
        
        if (token.getType() == "ERROR") {
            handleError(token);
            // Continue scanning - return the error token and let caller decide
        } else {
            // If it's an identifier, add to symbol table
            if (token.getType() == "id") {
                symbolTable_.insert(token);
            }
        }
        
        return token;
    }

    /**
     * @brief Checks if end of input has been reached
     */
    bool isEndOfInput() const {
        return endOfInput_;
    }

    /**
     * @brief Creates a token provider function for use with ParserEngine
     * @return A function that returns the next token when called
     */
    std::function<Token()> createTokenProvider() {
        return [this]() -> Token {
            return this->getNextToken();
        };
    }

    /**
     * @brief Analyzes the entire input file (batch mode)
     * @param inputFile Path to the input file
     */
    void analyze(const std::string& inputFile) {
        loadInput(inputFile);
        
        while (currentPos_ < inputBuffer_.length()) {
            skipWhitespace();
            
            if (currentPos_ >= inputBuffer_.length()) break;
            
            Token token = scanNextToken();
            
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

    /**
     * @brief Resets the analyzer to the beginning of the input
     */
    void reset() {
        currentPos_ = 0;
        lineNumber_ = 1;
        endOfInput_ = false;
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

    /**
     * @brief Scans and returns the next token without error handling
     */
    Token scanNextToken() {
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
                lastAcceptingType = lexeme; // Use the keyword itself as the type
            }
            
            return Token(lastAcceptingType, lexeme, lineNumber_);
        }
        
        return Token("ERROR", std::string(1, inputBuffer_[currentPos_++]), lineNumber_);
    }

    void handleError(const Token& errorToken) {
        std::cerr << "Lexical Error at line " << lineNumber_ 
                  << ": Unexpected character '" << errorToken.getLexeme() << "'\n";
        // Continue scanning (panic mode recovery)
    }

    std::string extractTokenType(const std::string& stateName) {
        size_t i = 0;
        while (i < stateName.length() && isdigit(stateName[i])) {
            i++;
        }
        if (i < stateName.length() && stateName[i] == ' ') {
            i++;
        }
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
            out << token.getType() << "\n";
        }
    }

    const std::vector<Token>& getTokens() const {
        return tokens_;
    }
    
    void printSymbolTable() {
        symbolTable_.print();
    }

    const SymbolTable& getSymbolTable() const {
        return symbolTable_;
    }

    int getCurrentLine() const {
        return lineNumber_;
    }
};

#endif