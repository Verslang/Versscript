#pragma once
#include "token.h"
#include <string>
#include <vector>
#include <functional>
#include <unordered_set>

namespace versscript {

class Lexer {
public:
    Lexer(const std::string& source, const std::string& filename = "<stdin>");

    std::vector<Token> tokenize();
    void setCommentMode(const std::string& mode);

private:
    std::string source_;
    std::string filename_;
    size_t pos_;
    int line_;
    int column_;
    std::string commentPrefix_;
    std::string blockCommentStart_;
    std::string blockCommentEnd_;

    char current() const;
    char peek(int offset = 1) const;
    char advance();
    bool isAtEnd() const;
    void skipWhitespace();
    void skipComment();
    bool matchComment();
    
    Token makeToken(TokenType type, const std::string& value);
    Token readString(char quote);
    Token readNumber();
    Token readIdentifierOrKeyword();
    Token readOperator();
    Token readSettingsBlock();
};

} // namespace versscript
