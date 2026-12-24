#pragma once
#include "ast.h"
#include "lexer/token.h"
#include <vector>
#include <string>
#include <stdexcept>

namespace versscript {

class ParseError : public std::runtime_error {
public:
    int line, column;
    std::string filename;
    ParseError(const std::string& msg, int l, int c, const std::string& f = "")
        : std::runtime_error(msg), line(l), column(c), filename(f) {}
};

class Parser {
public:
    Parser(const std::vector<Token>& tokens, const std::string& filename = "<stdin>");
    ASTNodePtr parse();

private:
    std::vector<Token> tokens_;
    size_t pos_;
    std::string filename_;

    // Token navigation
    const Token& current() const;
    const Token& peek(int offset = 1) const;
    const Token& advance();
    bool check(TokenType type) const;
    bool match(TokenType type);
    Token expect(TokenType type, const std::string& msg);
    bool isAtEnd() const;
    void skipStatementTerminators();
    bool isStatementTerminator() const;
    
    // Error
    ParseError error(const std::string& msg) const;

    // Parse rules
    ASTNodePtr parseProgram();
    ASTNodePtr parseStatement();
    ASTNodePtr parseBlock();
    ASTNodePtr parseSettingsDeclaration();
    ASTNodePtr parsePermissionsDeclaration();
    ASTNodePtr parseImportStatement();
    ASTNodePtr parseFunctionDeclaration();
    ASTNodePtr parseClassDeclaration();
    ASTNodePtr parseInstanceDeclaration();
    ASTNodePtr parseRuntimeFunction();
    ASTNodePtr parseModifyStatement();
    ASTNodePtr parseDeleteStatement();
    ASTNodePtr parseEnumDeclaration();
    ASTNodePtr parseModuleDeclaration();
    ASTNodePtr parseVarcodeDeclaration(bool isConst = false);
    ASTNodePtr parseFileVarDeclaration();
    ASTNodePtr parseIfStatement();
    ASTNodePtr parseWhileStatement();
    ASTNodePtr parseForStatement();
    ASTNodePtr parseForeachStatement();
    ASTNodePtr parseReturnStatement();
    ASTNodePtr parseBreakStatement();
    ASTNodePtr parseContinueStatement();
    ASTNodePtr parseTryCatch();
    ASTNodePtr parseSwitchStatement();
    ASTNodePtr parseThrowStatement();
    ASTNodePtr parseVarDeclaration(bool isConst = false);
    ASTNodePtr parseExpressionStatement();

    // Expression parsing (precedence climbing)
    ASTNodePtr parseExpression();
    ASTNodePtr parseAssignment();
    ASTNodePtr parseTernary();
    ASTNodePtr parseNullCoalesce();
    ASTNodePtr parsePipe();
    ASTNodePtr parseOr();
    ASTNodePtr parseAnd();
    ASTNodePtr parseBitwiseOr();
    ASTNodePtr parseBitwiseXor();
    ASTNodePtr parseBitwiseAnd();
    ASTNodePtr parseEquality();
    ASTNodePtr parseComparison();
    ASTNodePtr parseShift();
    ASTNodePtr parseAddition();
    ASTNodePtr parseMultiplication();
    ASTNodePtr parsePower();
    ASTNodePtr parseUnary();
    ASTNodePtr parsePostfix();
    ASTNodePtr parseCall();
    ASTNodePtr parsePrimary();
    
    // Helpers
    ASTNodePtr parseBlockOrStatement();
    ASTNodePtr parseObjectLiteral();
    ASTNodePtr parseArrayLiteral();
    ASTNodePtr parseLambda();
    bool isArrowLambdaStart() const;
    std::string expectName(const std::string& msg);
    void appendPermToken(std::string& spec);
    // Nodes made without an explicit token get the current token's location,
    // so runtime errors and stack traces can always point at a source line.
    ASTNodePtr makeNode(NodeType type) { return versscript::makeNode(type, current()); }
    ASTNodePtr makeNode(NodeType type, const Token& tok) { return versscript::makeNode(type, tok); }
    std::vector<ASTNodePtr> lastDefaults_;
    ASTNodePtr parseArrowLambda();
    std::vector<std::string> parseParameterList();
    std::vector<ASTNodePtr> parseArgumentList();
};

} // namespace versscript
