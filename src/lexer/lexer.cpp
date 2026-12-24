#include "lexer.h"
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <cctype>

namespace versscript {

Lexer::Lexer(const std::string& source, const std::string& filename)
    : source_(source), filename_(filename), pos_(0), line_(1), column_(1),
      commentPrefix_("//"), blockCommentStart_("/*"), blockCommentEnd_("*/") {
    // Skip UTF-8 BOM if present
    if (source_.size() >= 3 &&
        (unsigned char)source_[0] == 0xEF &&
        (unsigned char)source_[1] == 0xBB &&
        (unsigned char)source_[2] == 0xBF) {
        pos_ = 3;
    }
}

void Lexer::setCommentMode(const std::string& mode) {
    // Map language names to comment syntax
    static const std::unordered_map<std::string, std::tuple<std::string, std::string, std::string>> modes = {
        {"python",     {"#",  "\"\"\"", "\"\"\""}},
        {"ruby",       {"#",  "=begin",  "=end"}},
        {"shell",      {"#",  "",        ""}},
        {"bash",       {"#",  "",        ""}},
        {"perl",       {"#",  "=pod",    "=cut"}},
        {"r",          {"#",  "",        ""}},
        {"powershell", {"#",  "<#",      "#>"}},
        {"yaml",       {"#",  "",        ""}},
        {"coffeescript",{"#", "###",     "###"}},
        {"nim",        {"#",  "#[",      "]#"}},
        {"julia",      {"#",  "#=",      "=#"}},
        {"elixir",     {"#",  "",        ""}},
        {"java",       {"//", "/*",      "*/"}},
        {"javascript", {"//", "/*",      "*/"}},
        {"typescript", {"//", "/*",      "*/"}},
        {"c",          {"//", "/*",      "*/"}},
        {"cpp",        {"//", "/*",      "*/"}},
        {"csharp",     {"//", "/*",      "*/"}},
        {"go",         {"//", "/*",      "*/"}},
        {"rust",       {"//", "/*",      "*/"}},
        {"swift",      {"//", "/*",      "*/"}},
        {"kotlin",     {"//", "/*",      "*/"}},
        {"php",        {"//", "/*",      "*/"}},
        {"scala",      {"//", "/*",      "*/"}},
        {"dart",       {"//", "/*",      "*/"}},
        {"haskell",    {"--", "{-",      "-}"}},
        {"lua",        {"--", "--[[",    "]]"}},
        {"sql",        {"--", "/*",      "*/"}},
        {"ada",        {"--", "",        ""}},
        {"vhdl",       {"--", "",        ""}},
        {"erlang",     {"%",  "",        ""}},
        {"latex",      {"%",  "",        ""}},
        {"matlab",     {"%",  "%{",      "%}"}},
        {"fortran",    {"!",  "",        ""}},
        {"lisp",       {";",  "#|",      "|#"}},
        {"scheme",     {";",  "#|",      "|#"}},
        {"clojure",    {";",  "",        ""}},
        {"assembly",   {";",  "",        ""}},
    };

    std::string lower = mode;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    autoMode_ = (lower == "auto");
    if (autoMode_ || lower == "versscript") {
        commentPrefix_ = "//"; blockCommentStart_ = "/*"; blockCommentEnd_ = "*/";
        return;
    }
    if (lower == "hash") lower = "python";

    auto it = modes.find(lower);
    if (it != modes.end()) {
        commentPrefix_ = std::get<0>(it->second);
        blockCommentStart_ = std::get<1>(it->second);
        blockCommentEnd_ = std::get<2>(it->second);
    }
}

char Lexer::current() const {
    if (pos_ >= source_.size()) return '\0';
    return source_[pos_];
}

char Lexer::peek(int offset) const {
    size_t idx = pos_ + offset;
    if (idx >= source_.size()) return '\0';
    return source_[idx];
}

char Lexer::advance() {
    char c = current();
    pos_++;
    if (c == '\n') { line_++; column_ = 1; }
    else { column_++; }
    return c;
}

bool Lexer::isAtEnd() const {
    return pos_ >= source_.size();
}

void Lexer::skipWhitespace() {
    while (!isAtEnd()) {
        char c = current();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance();
        } else if (matchComment()) {
            skipComment();
        } else {
            break;
        }
    }
}

bool Lexer::atLineStart() const {
    size_t i = pos_;
    while (i > 0) {
        char ch = source_[i - 1];
        if (ch == '\n') return true;
        if (ch != ' ' && ch != '\t') return false;
        --i;
    }
    return true;
}

bool Lexer::matchComment() {
    if (autoMode_) {
        char c0 = current();
        if (c0 == '#') {
            bool shebang = (pos_ <= 3 && peek() == '!');
            if (!shebang && autoStyle_.empty()) { autoStyle_ = "#"; autoLine_ = line_; }
            return true;
        }
        if (c0 == '-' && peek() == '-' && (peek(2) == ' ' || peek(2) == '[' || peek(2) == '\n' || peek(2) == '\r') && atLineStart()) {
            if (autoStyle_.empty()) { autoStyle_ = "--"; autoLine_ = line_; }
            return true;
        }
    }
    // Check line comment prefix
    if (!commentPrefix_.empty()) {
        bool match = true;
        for (size_t i = 0; i < commentPrefix_.size(); i++) {
            if (pos_ + i >= source_.size() || source_[pos_ + i] != commentPrefix_[i]) {
                match = false;
                break;
            }
        }
        if (match) return true;
    }
    // Check block comment start
    if (!blockCommentStart_.empty()) {
        for (size_t i = 0; i < blockCommentStart_.size(); i++) {
            if (pos_ + i >= source_.size() || source_[pos_ + i] != blockCommentStart_[i])
                return false;
        }
        return true;
    }
    return false;
}

void Lexer::skipComment() {
    if (autoMode_ && (current() == '#' || (current() == '-' && peek() == '-'))) {
        while (!isAtEnd() && current() != '\n') advance();
        return;
    }
    // Check for block comment first
    if (!blockCommentStart_.empty()) {
        bool isBlock = true;
        for (size_t i = 0; i < blockCommentStart_.size(); i++) {
            if (pos_ + i >= source_.size() || source_[pos_ + i] != blockCommentStart_[i]) {
                isBlock = false;
                break;
            }
        }
        if (isBlock) {
            for (size_t i = 0; i < blockCommentStart_.size(); i++) advance();
            while (!isAtEnd()) {
                bool found = true;
                for (size_t i = 0; i < blockCommentEnd_.size(); i++) {
                    if (pos_ + i >= source_.size() || source_[pos_ + i] != blockCommentEnd_[i]) {
                        found = false;
                        break;
                    }
                }
                if (found) {
                    for (size_t i = 0; i < blockCommentEnd_.size(); i++) advance();
                    return;
                }
                advance();
            }
            return;
        }
    }
    // Line comment
    while (!isAtEnd() && current() != '\n') advance();
}

Token Lexer::makeToken(TokenType type, const std::string& value) {
    return Token(type, value, line_, column_, filename_);
}

Token Lexer::readString(char quote) {
    int startLine = line_, startCol = column_;
    advance(); // skip opening quote
    std::string result;
    while (!isAtEnd() && current() != quote) {
        if (current() == '\\') {
            advance();
            switch (current()) {
                case 'n': result += '\n'; break;
                case 't': result += '\t'; break;
                case 'r': result += '\r'; break;
                case '\\': result += '\\'; break;
                case '\'': result += '\''; break;
                case '"': result += '"'; break;
                case '0': result += '\0'; break;
                default: result += current(); break;
            }
        } else {
            result += current();
        }
        advance();
    }
    if (!isAtEnd()) advance(); // skip closing quote
    return Token(TokenType::STRING, result, startLine, startCol, filename_);
}

Token Lexer::readNumber() {
    int startLine = line_, startCol = column_;
    std::string num;
    bool isFloat = false;

    // Hex
    if (current() == '0' && (peek() == 'x' || peek() == 'X')) {
        num += advance(); num += advance();
        while (!isAtEnd() && (std::isxdigit(current()) || current() == '_')) {
            if (current() != '_') num += current();
            advance();
        }
        return Token(TokenType::INTEGER, num, startLine, startCol, filename_);
    }

    while (!isAtEnd() && (std::isdigit(current()) || current() == '_')) {
        if (current() != '_') num += current();
        advance();
    }
    if (!isAtEnd() && current() == '.' && std::isdigit(peek())) {
        isFloat = true;
        num += advance(); // dot
        while (!isAtEnd() && (std::isdigit(current()) || current() == '_')) {
            if (current() != '_') num += current();
            advance();
        }
    }
    // Scientific notation
    if (!isAtEnd() && (current() == 'e' || current() == 'E')) {
        isFloat = true;
        num += advance();
        if (!isAtEnd() && (current() == '+' || current() == '-')) num += advance();
        while (!isAtEnd() && std::isdigit(current())) {
            num += advance();
        }
    }
    return Token(isFloat ? TokenType::FLOAT : TokenType::INTEGER, num, startLine, startCol, filename_);
}

Token Lexer::readIdentifierOrKeyword() {
    int startLine = line_, startCol = column_;
    std::string id;
    while (!isAtEnd() && (std::isalnum(current()) || current() == '_')) {
        id += advance();
    }
    const auto& kw = getKeywords();
    auto it = kw.find(id);
    if (it != kw.end()) {
        if (it->second == TokenType::KW_TRUE || it->second == TokenType::KW_FALSE)
            return Token(TokenType::BOOLEAN, id, startLine, startCol, filename_);
        return Token(it->second, id, startLine, startCol, filename_);
    }
    return Token(TokenType::IDENTIFIER, id, startLine, startCol, filename_);
}

Token Lexer::readSettingsBlock() {
    int startLine = line_, startCol = column_;
    std::string content;
    advance(); // skip <
    // Read "settings:"
    while (!isAtEnd() && current() != '>') {
        content += advance();
    }
    if (!isAtEnd()) advance(); // skip >

    // Block form:
    //   <settings:>
    //       name = "My Script"
    //       strictMode = true      // comments are fine
    //   </settings:>
    std::string after = content.substr(content.find(':') + 1);
    if (after.find_first_not_of(" \t") == std::string::npos) {
        size_t endPos = source_.find("</settings", pos_);
        if (endPos != std::string::npos) {
            std::string body = source_.substr(pos_, endPos - pos_);
            std::string joined = "settings:";
            std::istringstream lines(body);
            std::string ln;
            bool first = true;
            while (std::getline(lines, ln)) {
                for (const char* cm : {"//", "#", "\xC2\xA7"}) {
                    size_t c = ln.find(cm);
                    if (c != std::string::npos && ln.find('"') > c) ln = ln.substr(0, c);
                }
                size_t a = ln.find_first_not_of(" \t\r");
                if (a == std::string::npos) continue;
                size_t b = ln.find_last_not_of(" \t\r,;");
                ln = ln.substr(a, b - a + 1);
                if (ln.find('=') == std::string::npos && ln.find(':') == std::string::npos) continue;
                if (!first) joined += '\x1F';
                joined += ln;
                first = false;
            }
            // consume the body and the closing tag, keeping line numbers right
            while (pos_ < endPos) advance();
            while (!isAtEnd() && current() != '>') advance();
            if (!isAtEnd()) advance();
            return Token(TokenType::SETTINGS_OPEN, joined, startLine, startCol, filename_);
        }
    }
    return Token(TokenType::SETTINGS_OPEN, content, startLine, startCol, filename_);
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;

    while (!isAtEnd()) {
        skipWhitespace();
        if (isAtEnd()) break;

        int startLine = line_, startCol = column_;
        char c = current();

        // Section sign § (UTF-8: 0xC2 0xA7) - treated as line comment
        if ((unsigned char)c == 0xC2 && pos_ + 1 < source_.size() && (unsigned char)source_[pos_+1] == 0xA7) {
            advance(); advance(); // skip §
            while (!isAtEnd() && current() != '\n') advance(); // skip rest of line
            continue;
        }

        // Settings block <settings: ...>
        if (c == '<' && pos_ + 9 < source_.size() && source_.substr(pos_ + 1, 9) == "settings:") {
            tokens.push_back(readSettingsBlock());
            // Check if this settings block defines comment mode
            const auto& last = tokens.back();
            std::string val = last.value;
            // Support both CommentMode: and commentMode= (case-insensitive key)
            std::string valLower = val;
            std::transform(valLower.begin(), valLower.end(), valLower.begin(), ::tolower);
            size_t cmPos = valLower.find("commentmode:");
            if (cmPos == std::string::npos) cmPos = valLower.find("commentmode=");
            if (cmPos != std::string::npos) {
                size_t start = cmPos + 12;
                size_t end = val.find_first_of(std::string(",> \t\n\r") + '\x1F', start);
                if (end == std::string::npos) end = val.size();
                std::string mode = val.substr(start, end - start);
                // Trim
                mode.erase(0, mode.find_first_not_of(" \t"));
                mode.erase(mode.find_last_not_of(" \t>") + 1);
                setCommentMode(mode);
            }
            continue;
        }

        // Strings  
        if (c == '"' || c == '\'') {
            tokens.push_back(readString(c));
            continue;
        }

        // Numbers
        if (std::isdigit(c)) {
            tokens.push_back(readNumber());
            continue;
        }

        // Identifiers/Keywords
        if (std::isalpha(c) || c == '_') {
            tokens.push_back(readIdentifierOrKeyword());
            continue;
        }

        // Operators and delimiters
        switch (c) {
            case '+':
                advance();
                if (current() == '+') { advance(); tokens.push_back(Token(TokenType::INCREMENT, "++", startLine, startCol, filename_)); }
                else if (current() == '=') { advance(); tokens.push_back(Token(TokenType::PLUS_ASSIGN, "+=", startLine, startCol, filename_)); }
                else { tokens.push_back(Token(TokenType::PLUS, "+", startLine, startCol, filename_)); }
                continue;
            case '-':
                advance();
                if (current() == '-') { advance(); tokens.push_back(Token(TokenType::DECREMENT, "--", startLine, startCol, filename_)); }
                else if (current() == '=') { advance(); tokens.push_back(Token(TokenType::MINUS_ASSIGN, "-=", startLine, startCol, filename_)); }
                else if (current() == '>') { advance(); tokens.push_back(Token(TokenType::ARROW, "->", startLine, startCol, filename_)); }
                else { tokens.push_back(Token(TokenType::MINUS, "-", startLine, startCol, filename_)); }
                continue;
            case '*':
                advance();
                if (current() == '*') { advance(); tokens.push_back(Token(TokenType::POWER, "**", startLine, startCol, filename_)); }
                else if (current() == '=') { advance(); tokens.push_back(Token(TokenType::STAR_ASSIGN, "*=", startLine, startCol, filename_)); }
                else { tokens.push_back(Token(TokenType::STAR, "*", startLine, startCol, filename_)); }
                continue;
            case '/':
                advance();
                if (current() == '=') { advance(); tokens.push_back(Token(TokenType::SLASH_ASSIGN, "/=", startLine, startCol, filename_)); }
                else { tokens.push_back(Token(TokenType::SLASH, "/", startLine, startCol, filename_)); }
                continue;
            case '%':
                advance();
                if (current() == '=') { advance(); tokens.push_back(Token(TokenType::PERCENT_ASSIGN, "%=", startLine, startCol, filename_)); }
                else tokens.push_back(Token(TokenType::PERCENT, "%", startLine, startCol, filename_));
                continue;
            case '=':
                advance();
                if (current() == '=') { advance(); tokens.push_back(Token(TokenType::EQUAL, "==", startLine, startCol, filename_)); }
                else if (current() == '>') { advance(); tokens.push_back(Token(TokenType::FAT_ARROW, "=>", startLine, startCol, filename_)); }
                else { tokens.push_back(Token(TokenType::ASSIGN, "=", startLine, startCol, filename_)); }
                continue;
            case '!':
                advance();
                if (current() == '=') { advance(); tokens.push_back(Token(TokenType::NOT_EQUAL, "!=", startLine, startCol, filename_)); }
                else { tokens.push_back(Token(TokenType::NOT_OP, "!", startLine, startCol, filename_)); }
                continue;
            case '<':
                advance();
                if (current() == '=') { advance(); tokens.push_back(Token(TokenType::LESS_EQUAL, "<=", startLine, startCol, filename_)); }
                else if (current() == '<') { advance(); tokens.push_back(Token(TokenType::LSHIFT, "<<", startLine, startCol, filename_)); }
                else { tokens.push_back(Token(TokenType::LESS, "<", startLine, startCol, filename_)); }
                continue;
            case '>':
                advance();
                if (current() == '=') { advance(); tokens.push_back(Token(TokenType::GREATER_EQUAL, ">=", startLine, startCol, filename_)); }
                else if (current() == '>') { advance(); tokens.push_back(Token(TokenType::RSHIFT, ">>", startLine, startCol, filename_)); }
                else { tokens.push_back(Token(TokenType::GREATER, ">", startLine, startCol, filename_)); }
                continue;
            case '&':
                advance();
                if (current() == '&') { advance(); tokens.push_back(Token(TokenType::AND_OP, "&&", startLine, startCol, filename_)); }
                else { tokens.push_back(Token(TokenType::BITAND, "&", startLine, startCol, filename_)); }
                continue;
            case '|':
                advance();
                if (current() == '|') { advance(); tokens.push_back(Token(TokenType::OR_OP, "||", startLine, startCol, filename_)); }
                else if (current() == '>') { advance(); tokens.push_back(Token(TokenType::PIPE_ARROW, "|>", startLine, startCol, filename_)); }
                else { tokens.push_back(Token(TokenType::BITOR, "|", startLine, startCol, filename_)); }
                continue;
            case '^':
                advance();
                tokens.push_back(Token(TokenType::BITXOR, "^", startLine, startCol, filename_));
                continue;
            case '~':
                advance();
                tokens.push_back(Token(TokenType::BITNOT, "~", startLine, startCol, filename_));
                continue;
            case '?':
                advance();
                if (current() == '?') { advance(); tokens.push_back(Token(TokenType::NULLCOAL, "??", startLine, startCol, filename_)); }
                else if (current() == '.') { advance(); tokens.push_back(Token(TokenType::OPTIONAL_CHAIN, "?.", startLine, startCol, filename_)); }
                else { tokens.push_back(Token(TokenType::QUESTION, "?", startLine, startCol, filename_)); }
                continue;
            case '(':
                advance(); tokens.push_back(Token(TokenType::LPAREN, "(", startLine, startCol, filename_)); continue;
            case ')':
                advance(); tokens.push_back(Token(TokenType::RPAREN, ")", startLine, startCol, filename_)); continue;
            case '{':
                advance(); tokens.push_back(Token(TokenType::LBRACE, "{", startLine, startCol, filename_)); continue;
            case '}':
                advance(); tokens.push_back(Token(TokenType::RBRACE, "}", startLine, startCol, filename_)); continue;
            case '[':
                advance(); tokens.push_back(Token(TokenType::LBRACKET, "[", startLine, startCol, filename_)); continue;
            case ']':
                advance(); tokens.push_back(Token(TokenType::RBRACKET, "]", startLine, startCol, filename_)); continue;
            case ',':
                advance(); tokens.push_back(Token(TokenType::COMMA, ",", startLine, startCol, filename_)); continue;
            case '.':
                advance();
                if (current() == '.' && peek(1) == '.') { advance(); advance(); tokens.push_back(Token(TokenType::SPREAD, "...", startLine, startCol, filename_)); }
                else { tokens.push_back(Token(TokenType::DOT, ".", startLine, startCol, filename_)); }
                continue;
            case ':':
                advance();
                if (current() == ':') { advance(); tokens.push_back(Token(TokenType::DOUBLE_COLON, "::", startLine, startCol, filename_)); }
                else { tokens.push_back(Token(TokenType::COLON, ":", startLine, startCol, filename_)); }
                continue;
            case ';':
                advance(); tokens.push_back(Token(TokenType::SEMICOLON, ";", startLine, startCol, filename_)); continue;
            case '@':
                advance(); tokens.push_back(Token(TokenType::AT, "@", startLine, startCol, filename_)); continue;
            default:
                advance();
                tokens.push_back(Token(TokenType::ERROR, std::string(1, c), startLine, startCol, filename_));
                continue;
        }
    }

    tokens.push_back(Token(TokenType::END_OF_FILE, "", line_, column_, filename_));
    return tokens;
}

} // namespace versscript
