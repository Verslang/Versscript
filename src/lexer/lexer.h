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
    // "auto" mode: //, /* */ and § always; '#' anywhere and '-- ' at line start too.
    // The first non-default style seen is reported so the runtime can warn.
    bool autoMode() const { return autoMode_; }
    const std::string& autoCommentStyle() const { return autoStyle_; }
    int autoCommentLine() const { return autoLine_; }

private:
    std::string source_;
    std::string filename_;
    size_t pos_;
    int line_;
    int column_;
    std::string commentPrefix_;
    std::string blockCommentStart_;
    std::string blockCommentEnd_;
    bool autoMode_ = false;
    std::string autoStyle_;
    int autoLine_ = 0;
    bool atLineStart() const;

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
