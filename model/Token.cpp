#ifndef TOKEN_H
#define TOKEN_H

#include <string>

class Token {
private:
    std::string type_;
    std::string lexeme_;
    int lineNumber_;

public:
    Token() : type_(""), lexeme_(""), lineNumber_(0) {}  

    Token(std::string type, std::string lexeme, int line) 
        : type_(type), lexeme_(lexeme), lineNumber_(line) {}
    
    std::string getType() const { return type_; }
    std::string getLexeme() const { return lexeme_; }
    int getLine() const { return lineNumber_; }
    
    std::string toString() const {
        return type_ + " : " + lexeme_;
    }
};

#endif
