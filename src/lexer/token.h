#pragma once
#include <string>
#include <unordered_map>

namespace versscript {

enum class TokenType {
    // Literals
    INTEGER, FLOAT, STRING, BOOLEAN, NULL_LITERAL,

    // Identifiers & Keywords
    IDENTIFIER, 

    // Keywords
    KW_IF, KW_ELSE, KW_ELSEIF, KW_WHILE, KW_FOR, KW_FOREACH,
    KW_FUNCTION, KW_RETURN, KW_CLASS, KW_NEW, KW_THIS,
    KW_EXTENDS, KW_CONSTRUCTOR, KW_IMPORT, KW_MODULE, KW_AS,
    KW_INSTANCE, KW_RUNTIME, KW_MODIFY, KW_DELETE, KW_FOREVER,
    KW_VAR, KW_CONST, KW_TRUE, KW_FALSE, KW_NULL,
    KW_AND, KW_OR, KW_NOT, KW_IN, KW_BREAK, KW_CONTINUE,
    KW_TRY, KW_CATCH, KW_THROW, KW_FINALLY,
    KW_SWITCH, KW_CASE, KW_DEFAULT,
    KW_FILE, KW_SETTINGS, KW_PERMISSIONS,
    KW_SERVER, KW_CLIENT, KW_ALLOW, KW_DENY,
    KW_STATIC, KW_PRIVATE, KW_PUBLIC,
    KW_ENUM,
    KW_VARCODE, KW_ADD, KW_REPLACE, KW_INSERT,

    // Operators
    PLUS, MINUS, STAR, SLASH, PERCENT, POWER,
    ASSIGN, PLUS_ASSIGN, MINUS_ASSIGN, STAR_ASSIGN, SLASH_ASSIGN, PERCENT_ASSIGN, FAT_ARROW,
    EQUAL, NOT_EQUAL, LESS, GREATER, LESS_EQUAL, GREATER_EQUAL,
    AND_OP, OR_OP, NOT_OP,
    BITAND, BITOR, BITXOR, BITNOT, LSHIFT, RSHIFT,
    INCREMENT, DECREMENT,
    DOT, ARROW, COLON, DOUBLE_COLON,
    QUESTION, NULLCOAL,
    PIPE_ARROW,      // |>
    OPTIONAL_CHAIN,  // ?.
    SPREAD,          // ...
    AT,

    // Delimiters
    LPAREN, RPAREN, LBRACE, RBRACE, LBRACKET, RBRACKET,
    COMMA, SEMICOLON, SECTION_SIGN, // § 
    
    // Special
    SETTINGS_OPEN, SETTINGS_CLOSE, // <settings: ... >
    NEWLINE,
    END_OF_FILE,
    ERROR
};

struct Token {
    TokenType type;
    std::string value;
    int line;
    int column;
    std::string filename;

    Token() : type(TokenType::END_OF_FILE), line(0), column(0) {}
    Token(TokenType t, const std::string& v, int l, int c, const std::string& f = "")
        : type(t), value(v), line(l), column(c), filename(f) {}
};

inline std::string tokenTypeToString(TokenType t) {
    static const std::unordered_map<TokenType, std::string> names = {
        {TokenType::INTEGER, "INTEGER"}, {TokenType::FLOAT, "FLOAT"},
        {TokenType::STRING, "STRING"}, {TokenType::BOOLEAN, "BOOLEAN"},
        {TokenType::NULL_LITERAL, "NULL"}, {TokenType::IDENTIFIER, "IDENTIFIER"},
        {TokenType::KW_IF, "if"}, {TokenType::KW_ELSE, "else"},
        {TokenType::KW_ELSEIF, "elseif"}, {TokenType::KW_WHILE, "while"},
        {TokenType::KW_FOR, "for"}, {TokenType::KW_FOREACH, "foreach"},
        {TokenType::KW_FUNCTION, "function"}, {TokenType::KW_RETURN, "return"},
        {TokenType::KW_CLASS, "class"}, {TokenType::KW_NEW, "new"},
        {TokenType::KW_THIS, "this"}, {TokenType::KW_EXTENDS, "extends"},
        {TokenType::KW_CONSTRUCTOR, "constructor"}, {TokenType::KW_IMPORT, "import"},
        {TokenType::KW_MODULE, "module"}, {TokenType::KW_AS, "as"},
        {TokenType::KW_INSTANCE, "instance"}, {TokenType::KW_RUNTIME, "runtime"},
        {TokenType::KW_MODIFY, "modify"}, {TokenType::KW_DELETE, "delete"},
        {TokenType::KW_FOREVER, "forever"}, {TokenType::KW_VAR, "var"},
        {TokenType::KW_CONST, "const"}, {TokenType::KW_TRUE, "true"},
        {TokenType::KW_FALSE, "false"}, {TokenType::KW_NULL, "null"},
        {TokenType::KW_AND, "and"}, {TokenType::KW_OR, "or"},
        {TokenType::KW_NOT, "not"}, {TokenType::KW_IN, "in"},
        {TokenType::KW_BREAK, "break"}, {TokenType::KW_CONTINUE, "continue"},
        {TokenType::KW_TRY, "try"}, {TokenType::KW_CATCH, "catch"},
        {TokenType::KW_THROW, "throw"}, {TokenType::KW_FINALLY, "finally"},
        {TokenType::KW_SWITCH, "switch"}, {TokenType::KW_CASE, "case"},
        {TokenType::KW_DEFAULT, "default"}, {TokenType::KW_FILE, "file"},
        {TokenType::KW_SETTINGS, "settings"}, {TokenType::KW_PERMISSIONS, "Permissions"},
        {TokenType::KW_SERVER, "server"}, {TokenType::KW_CLIENT, "client"},
        {TokenType::KW_ALLOW, "allow"}, {TokenType::KW_DENY, "deny"},
        {TokenType::KW_STATIC, "static"}, {TokenType::KW_PRIVATE, "private"},
        {TokenType::KW_PUBLIC, "public"},
        {TokenType::KW_ENUM, "enum"},
        {TokenType::KW_VARCODE, "varcode"},
        {TokenType::KW_ADD, "add"},
        {TokenType::KW_REPLACE, "replace"},
        {TokenType::KW_INSERT, "insert"},
        {TokenType::PLUS, "+"}, {TokenType::MINUS, "-"},
        {TokenType::STAR, "*"}, {TokenType::SLASH, "/"},
        {TokenType::PERCENT, "%"}, {TokenType::POWER, "**"},
        {TokenType::ASSIGN, "="}, {TokenType::EQUAL, "=="},
        {TokenType::NOT_EQUAL, "!="}, {TokenType::LESS, "<"},
        {TokenType::GREATER, ">"}, {TokenType::LESS_EQUAL, "<="},
        {TokenType::GREATER_EQUAL, ">="}, {TokenType::DOT, "."},
        {TokenType::COMMA, ","}, {TokenType::SEMICOLON, ";"},
        {TokenType::SECTION_SIGN, "§"}, {TokenType::COLON, ":"},
        {TokenType::LPAREN, "("}, {TokenType::RPAREN, ")"},
        {TokenType::LBRACE, "{"}, {TokenType::RBRACE, "}"},
        {TokenType::LBRACKET, "["}, {TokenType::RBRACKET, "]"},
        {TokenType::AT, "@"},
        {TokenType::PIPE_ARROW, "|>"}, {TokenType::OPTIONAL_CHAIN, "?."},
        {TokenType::SPREAD, "..."},
        {TokenType::END_OF_FILE, "EOF"}, {TokenType::ERROR, "ERROR"},
    };
    auto it = names.find(t);
    return it != names.end() ? it->second : "UNKNOWN";
}

inline const std::unordered_map<std::string, TokenType>& getKeywords() {
    static const std::unordered_map<std::string, TokenType> keywords = {
        {"if", TokenType::KW_IF}, {"else", TokenType::KW_ELSE},
        {"elseif", TokenType::KW_ELSEIF}, {"while", TokenType::KW_WHILE},
        {"for", TokenType::KW_FOR}, {"foreach", TokenType::KW_FOREACH},
        {"function", TokenType::KW_FUNCTION}, {"func", TokenType::KW_FUNCTION},
        {"return", TokenType::KW_RETURN},
        {"class", TokenType::KW_CLASS}, {"new", TokenType::KW_NEW},
        {"this", TokenType::KW_THIS}, {"extends", TokenType::KW_EXTENDS},
        {"constructor", TokenType::KW_CONSTRUCTOR},
        {"import", TokenType::KW_IMPORT}, {"module", TokenType::KW_MODULE},
        {"as", TokenType::KW_AS}, {"instance", TokenType::KW_INSTANCE},
        {"runtime", TokenType::KW_RUNTIME}, {"modify", TokenType::KW_MODIFY},
        {"delete", TokenType::KW_DELETE}, {"forever", TokenType::KW_FOREVER},
        {"var", TokenType::KW_VAR}, {"let", TokenType::KW_VAR},
        {"const", TokenType::KW_CONST},
        {"true", TokenType::KW_TRUE}, {"false", TokenType::KW_FALSE},
        {"null", TokenType::KW_NULL}, {"and", TokenType::KW_AND},
        {"or", TokenType::KW_OR}, {"not", TokenType::KW_NOT},
        {"in", TokenType::KW_IN}, {"break", TokenType::KW_BREAK},
        {"continue", TokenType::KW_CONTINUE}, {"try", TokenType::KW_TRY},
        {"catch", TokenType::KW_CATCH}, {"throw", TokenType::KW_THROW},
        {"finally", TokenType::KW_FINALLY}, {"switch", TokenType::KW_SWITCH},
        {"case", TokenType::KW_CASE}, {"default", TokenType::KW_DEFAULT},
        {"file", TokenType::KW_FILE}, {"settings", TokenType::KW_SETTINGS},
        {"Permissions", TokenType::KW_PERMISSIONS},
        {"server", TokenType::KW_SERVER}, {"client", TokenType::KW_CLIENT},
        {"allow", TokenType::KW_ALLOW}, {"deny", TokenType::KW_DENY},
        {"static", TokenType::KW_STATIC}, {"private", TokenType::KW_PRIVATE},
        {"public", TokenType::KW_PUBLIC},
        {"enum", TokenType::KW_ENUM},
        {"varcode", TokenType::KW_VARCODE},
        {"add", TokenType::KW_ADD},
        {"replace", TokenType::KW_REPLACE},
        {"insert", TokenType::KW_INSERT},
    };
    return keywords;
}

} // namespace versscript
