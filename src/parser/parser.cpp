#include "parser.h"
#include <cctype>
#include <unordered_set>
#include <algorithm>
#include <sstream>

namespace versscript {

Parser::Parser(const std::vector<Token>& tokens, const std::string& filename)
    : tokens_(tokens), pos_(0), filename_(filename) {}

const Token& Parser::current() const {
    if (pos_ >= tokens_.size()) return tokens_.back();
    return tokens_[pos_];
}

const Token& Parser::peek(int offset) const {
    size_t idx = pos_ + offset;
    if (idx >= tokens_.size()) return tokens_.back();
    return tokens_[idx];
}

const Token& Parser::advance() {
    const Token& tok = current();
    if (pos_ < tokens_.size()) pos_++;
    return tok;
}

bool Parser::check(TokenType type) const {
    return current().type == type;
}

bool Parser::match(TokenType type) {
    if (check(type)) { advance(); return true; }
    return false;
}

Token Parser::expect(TokenType type, const std::string& msg) {
    if (check(type)) return advance();
    throw error(msg + " (got '" + current().value + "')");
}

bool Parser::isAtEnd() const {
    return current().type == TokenType::END_OF_FILE;
}

bool Parser::isStatementTerminator() const {
    return check(TokenType::SEMICOLON) || check(TokenType::SECTION_SIGN) || check(TokenType::NEWLINE);
}

void Parser::skipStatementTerminators() {
    while (match(TokenType::SEMICOLON) || match(TokenType::SECTION_SIGN) || match(TokenType::NEWLINE)) {}
}

ParseError Parser::error(const std::string& msg) const {
    std::string fullMsg = msg;
    if (!filename_.empty() && filename_ != "<stdin>" && filename_ != "<repl>") {
        fullMsg += " at " + filename_ + ":" + std::to_string(current().line) + ":" + std::to_string(current().column);
    } else {
        fullMsg += " at line " + std::to_string(current().line) + ", column " + std::to_string(current().column);
    }
    return ParseError(fullMsg, current().line, current().column, filename_);
}

ASTNodePtr Parser::parse() {
    return parseProgram();
}

ASTNodePtr Parser::parseProgram() {
    auto program = makeNode(NodeType::PROGRAM);
    skipStatementTerminators();
    while (!isAtEnd()) {
        program->children.push_back(parseStatement());
        skipStatementTerminators();
    }
    return program;
}

ASTNodePtr Parser::parseStatement() {
    skipStatementTerminators();

    // Settings block
    if (check(TokenType::SETTINGS_OPEN)) {
        return parseSettingsDeclaration();
    }
    
    // Permissions
    if (check(TokenType::KW_PERMISSIONS) || 
        (check(TokenType::IDENTIFIER) && current().value == "Permissions")) {
        return parsePermissionsDeclaration();
    }

    // Import
    if (check(TokenType::KW_IMPORT)) return parseImportStatement();
    
    // Function declaration
    if (check(TokenType::KW_FUNCTION)) return parseFunctionDeclaration();
    
    // Class declaration
    if (check(TokenType::KW_CLASS)) return parseClassDeclaration();
    
    // Instance
    if (check(TokenType::KW_INSTANCE)) return parseInstanceDeclaration();
    
    // Runtime function
    if (check(TokenType::KW_RUNTIME) && peek().type == TokenType::KW_FUNCTION) return parseRuntimeFunction();
    
    // Modify
    if (check(TokenType::KW_MODIFY)) return parseModifyStatement();
    
    // Delete
    if (check(TokenType::KW_DELETE)) return parseDeleteStatement();
    
    // Control flow
    if (check(TokenType::KW_IF)) return parseIfStatement();
    if (check(TokenType::KW_WHILE)) return parseWhileStatement();
    // forever { ... }  — an endless loop, leave it with break/return
    if (check(TokenType::KW_FOREVER) && peek().type == TokenType::LBRACE) {
        auto node = makeNode(NodeType::WHILE_STATEMENT, current());
        advance();
        auto cond = makeNode(NodeType::BOOLEAN_LITERAL, node->token);
        cond->boolValue = true;
        node->condition = cond;
        node->body = parseBlock();
        return node;
    }
    if (check(TokenType::KW_FOR)) return parseForStatement();
    if (check(TokenType::KW_FOREACH)) return parseForeachStatement();
    if (check(TokenType::KW_RETURN)) return parseReturnStatement();
    if (check(TokenType::KW_BREAK)) return parseBreakStatement();
    if (check(TokenType::KW_CONTINUE)) return parseContinueStatement();
    if (check(TokenType::KW_TRY)) return parseTryCatch();
    if (check(TokenType::KW_SWITCH)) return parseSwitchStatement();
    if (check(TokenType::KW_THROW)) return parseThrowStatement();
    
    // Varcode declaration
    if (check(TokenType::KW_VARCODE)) return parseVarcodeDeclaration(false);
    if (check(TokenType::KW_CONST) && peek().type == TokenType::KW_VARCODE) return parseVarcodeDeclaration(true);

    // File-persistent variable (:var)
    if (check(TokenType::COLON) && peek().type == TokenType::KW_VAR) return parseFileVarDeclaration();
    
    // Var/Const
    if (check(TokenType::KW_VAR)) return parseVarDeclaration(false);
    if (check(TokenType::KW_CONST)) return parseVarDeclaration(true);
    
    // Enum
    if (check(TokenType::KW_ENUM)) return parseEnumDeclaration();
    
    // Module declaration: module name { ... }
    if (check(TokenType::KW_MODULE) && peek().type == TokenType::IDENTIFIER && peek(2).type == TokenType::LBRACE) return parseModuleDeclaration();
    
    // Expression statement (includes assignments)
    return parseExpressionStatement();
}

ASTNodePtr Parser::parseBlock() {
    expect(TokenType::LBRACE, "Expected '{'");
    auto block = makeNode(NodeType::BLOCK);
    skipStatementTerminators();
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        block->children.push_back(parseStatement());
        skipStatementTerminators();
    }
    expect(TokenType::RBRACE, "Expected '}'");
    return block;
}

ASTNodePtr Parser::parseBlockOrStatement() {
    if (check(TokenType::LBRACE)) {
        return parseBlock();
    }
    // Single statement (no braces)
    auto block = makeNode(NodeType::BLOCK);
    block->children.push_back(parseStatement());
    return block;
}

// A name position (function, method, property) accepts keywords too:
// `func add(x, y)`, `obj.replace(...)`.
std::string Parser::expectName(const std::string& msg) {
    const Token& t = current();
    if (t.type == TokenType::IDENTIFIER ||
        (!t.value.empty() && (std::isalpha((unsigned char)t.value[0]) || t.value[0] == '_') &&
         t.type != TokenType::STRING && t.type != TokenType::INTEGER && t.type != TokenType::FLOAT &&
         t.type != TokenType::BOOLEAN && t.type != TokenType::NULL_LITERAL)) {
        return advance().value;
    }
    return expect(TokenType::IDENTIFIER, msg).value;
}

ASTNodePtr Parser::parseSettingsDeclaration() {
    auto node = makeNode(NodeType::SETTINGS_DECLARATION, current());
    std::string content = advance().value;
    // Parse key=value pairs from "settings: key=value, key=value"
    // Remove "settings:" prefix
    size_t colonPos = content.find(':');
    if (colonPos != std::string::npos) {
        content = content.substr(colonPos + 1);
    }
    // Split by comma
    std::istringstream ss(content);
    std::string pair;
    const char sepChar = content.find('\x1F') != std::string::npos ? '\x1F' : ',';   // block form uses \x1F
    while (std::getline(ss, pair, sepChar)) {
        size_t eq = pair.find('=');
        size_t col = pair.find(':');
        size_t sep = (eq != std::string::npos) ? eq : col;
        if (sep != std::string::npos) {
            std::string key = pair.substr(0, sep);
            std::string val = pair.substr(sep + 1);
            // Trim
            key.erase(0, key.find_first_not_of(" \t"));
            key.erase(key.find_last_not_of(" \t") + 1);
            val.erase(0, val.find_first_not_of(" \t"));
            val.erase(val.find_last_not_of(" \t>") + 1);
            node->settings[key] = val;
        }
    }
    return node;
}

// Permission names are dotted ("file.read", "net.tcp.listen") but arrive as
// several tokens: glue "a" "." "b" back together, and treat commas as spaces.
void Parser::appendPermToken(std::string& spec) {
    const Token& t = current();
    if (t.type == TokenType::DOT) {
        if (!spec.empty() && spec.back() == ' ') spec.pop_back();
        spec += ".";
    } else if (t.type == TokenType::COMMA) {
        if (spec.empty() || spec.back() != ' ') spec += " ";
    } else {
        spec += t.value;
        if (peek().type != TokenType::DOT) spec += " ";
    }
    advance();
}

ASTNodePtr Parser::parsePermissionsDeclaration() {
    auto node = makeNode(NodeType::PERMISSIONS_DECLARATION, current());
    int startLine = current().line;
    advance(); // skip "Permissions"
    
    // Block syntax: Permissions { allow perm1; deny perm2; }
    if (check(TokenType::LBRACE)) {
        advance(); // skip {
        std::string permSpec;
        while (!isAtEnd() && !check(TokenType::RBRACE)) {
            skipStatementTerminators();
            if (check(TokenType::RBRACE)) break;
            appendPermToken(permSpec);
            // Consume semicolons as delimiters within the block
            if (check(TokenType::SEMICOLON)) advance();
        }
        if (check(TokenType::RBRACE)) advance(); // skip }
        node->stringValue = permSpec;
        return node;
    }
    
    // Colon syntax: Permissions: perm1 perm2
    if (check(TokenType::COLON)) {
        advance(); // skip :
    }
    // Read permission spec: could be "* allow" or specific perms
    // Stop at semicolon, section sign, or when we move to a new line
    std::string permSpec;
    while (!isAtEnd() && !check(TokenType::SEMICOLON) && !check(TokenType::SECTION_SIGN)
           && current().line == startLine) {
        appendPermToken(permSpec);
    }
    node->stringValue = permSpec;
    return node;
}

ASTNodePtr Parser::parseImportStatement() {
    auto node = makeNode(NodeType::IMPORT_STATEMENT, current());
    advance(); // skip 'import'
    
    if (check(TokenType::AT)) {
        // import @author:modulename [-as alias]
        node->type = NodeType::IMPORT_COMMUNITY;
        advance(); // skip '@'
        node->author = expect(TokenType::IDENTIFIER, "Expected author name after '@'").value;
        expect(TokenType::COLON, "Expected ':' after author name");
        // Accept keywords or identifiers as module names
        if (check(TokenType::IDENTIFIER) || !current().value.empty()) {
            node->moduleName = advance().value;
        } else {
            throw std::runtime_error("Expected module name after '@" + node->author + ":'");
        }
        // Check for -as alias
        if (check(TokenType::MINUS) && peek().value == "as") {
            advance(); // skip '-'
            advance(); // skip 'as'
            node->alias = expect(TokenType::IDENTIFIER, "Expected alias").value;
        } else if (match(TokenType::KW_AS)) {
            node->alias = expect(TokenType::IDENTIFIER, "Expected alias").value;
        }
    } else if (check(TokenType::KW_MODULE)) {
        // import module:name -as alias
        advance(); // skip 'module'
        expect(TokenType::COLON, "Expected ':' after 'module'");
        // Accept keywords as module names too (e.g., import module:server)
        if (check(TokenType::IDENTIFIER) || !current().value.empty()) {
            node->moduleName = advance().value;
        } else {
            throw std::runtime_error("Expected module name");
        }
        
        // Check for -as alias (the '-' is a MINUS token)
        if (check(TokenType::MINUS) && peek().value == "as") {
            advance(); // skip '-'
            advance(); // skip 'as'
            node->alias = expect(TokenType::IDENTIFIER, "Expected alias").value;
        } else if (match(TokenType::KW_AS)) {
            node->alias = expect(TokenType::IDENTIFIER, "Expected alias").value;
        }
    } else if (check(TokenType::KW_FILE)) {
        advance(); // skip 'file'
        if (check(TokenType::COLON)) {
            // import file:"path"
            node->type = NodeType::IMPORT_FILE;
            advance(); // skip ':'
            node->filePath = expect(TokenType::STRING, "Expected file path").value;
        } else {
            // import file (as module name)
            node->moduleName = "file";
        }
    } else {
        // import "path" or import name
        if (check(TokenType::STRING)) {
            node->type = NodeType::IMPORT_FILE;
            node->filePath = advance().value;
        } else if (check(TokenType::IDENTIFIER) || !current().value.empty()) {
            // Accept identifiers and keywords as module names (e.g., import server)
            node->moduleName = advance().value;
        } else {
            throw std::runtime_error("Expected module name (got '" + current().value + "')");
        }
    }
    // import name -as alias  /  import name as alias  (every form)
    if (node->alias.empty() && node->type != NodeType::IMPORT_FILE) {
        if (check(TokenType::MINUS) && peek().value == "as") { advance(); advance(); node->alias = expectName("Expected alias"); }
        else if (current().value == "as" && current().line == node->token.line) { advance(); node->alias = expectName("Expected alias"); }
    }
    
    return node;
}

ASTNodePtr Parser::parseFunctionDeclaration() {
    auto node = makeNode(NodeType::FUNCTION_DECLARATION, current());
    advance(); // skip 'function'
    node->name = expectName("Expected function name");
    expect(TokenType::LPAREN, "Expected '('");
    node->params = parseParameterList(); node->paramDefaults = lastDefaults_;
    expect(TokenType::RPAREN, "Expected ')'");
    node->body = parseBlock();
    return node;
}

ASTNodePtr Parser::parseClassDeclaration() {
    auto node = makeNode(NodeType::CLASS_DECLARATION, current());
    advance(); // skip 'class'
    node->name = expect(TokenType::IDENTIFIER, "Expected class name").value;
    
    // Optional extends
    if (match(TokenType::KW_EXTENDS)) {
        node->parentClass = expect(TokenType::IDENTIFIER, "Expected parent class name").value;
    }
    
    expect(TokenType::LBRACE, "Expected '{'");
    skipStatementTerminators();
    
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        skipStatementTerminators();
        if (check(TokenType::RBRACE)) break;
        
        // Access modifiers
        std::string access = "public";
        if (check(TokenType::KW_PRIVATE)) { access = "private"; advance(); }
        else if (check(TokenType::KW_PUBLIC)) { access = "public"; advance(); }
        else if (check(TokenType::KW_STATIC)) { access = "static"; advance(); }
        
        if (check(TokenType::KW_CONSTRUCTOR)) {
            // Constructor
            advance();
            auto ctor = makeNode(NodeType::CONSTRUCTOR_DECLARATION);
            expect(TokenType::LPAREN, "Expected '('");
            ctor->params = parseParameterList(); ctor->paramDefaults = lastDefaults_;
            expect(TokenType::RPAREN, "Expected ')'");
            ctor->body = parseBlock();
            node->constructorNode = ctor;
        } else if (check(TokenType::KW_FUNCTION)) {
            // Method or constructor with func keyword
            advance();
            if (check(TokenType::KW_CONSTRUCTOR)) {
                // func constructor(...)
                advance();
                auto ctor = makeNode(NodeType::CONSTRUCTOR_DECLARATION);
                expect(TokenType::LPAREN, "Expected '('");
                ctor->params = parseParameterList(); ctor->paramDefaults = lastDefaults_;
                expect(TokenType::RPAREN, "Expected ')'");
                ctor->body = parseBlock();
                node->constructorNode = ctor;
            } else {
                auto method = makeNode(NodeType::METHOD_DECLARATION);
                method->accessModifier = access;
                method->name = expectName("Expected method name");
                expect(TokenType::LPAREN, "Expected '('");
                method->params = parseParameterList(); method->paramDefaults = lastDefaults_;
                expect(TokenType::RPAREN, "Expected ')'");
                method->body = parseBlock();
                if (method->name == "init" && !node->constructorNode) {
                    // `func init(...)` is a constructor too
                    method->type = NodeType::CONSTRUCTOR_DECLARATION;
                    node->constructorNode = method;
                } else {
                    node->methods.push_back(method);
                }
            }
        }
        skipStatementTerminators();
    }
    
    expect(TokenType::RBRACE, "Expected '}'");
    return node;
}

ASTNodePtr Parser::parseInstanceDeclaration() {
    auto node = makeNode(NodeType::INSTANCE_DECLARATION, current());
    advance(); // skip 'instance'
    node->instanceName = expect(TokenType::IDENTIFIER, "Expected instance name").value;
    node->body = parseBlock();
    return node;
}

ASTNodePtr Parser::parseRuntimeFunction() {
    auto node = makeNode(NodeType::RUNTIME_FUNCTION, current());
    advance(); // skip 'runtime'
    advance(); // skip 'function'
    node->name = expectName("Expected function name");
    expect(TokenType::LPAREN, "Expected '('");
    node->params = parseParameterList(); node->paramDefaults = lastDefaults_;
    expect(TokenType::RPAREN, "Expected ')'");
    node->body = parseBlock();
    return node;
}

ASTNodePtr Parser::parseModifyStatement() {
    auto node = makeNode(NodeType::MODIFY_STATEMENT, current());
    advance(); // skip 'modify'
    node->targetName = expect(TokenType::IDENTIFIER, "Expected target name").value;
    
    // Check for modify action: add, replace, delete, insert
    if (check(TokenType::KW_ADD)) {
        advance();
        node->modifyAction = "add";
        node->body = parseBlock();
    } else if (check(TokenType::KW_REPLACE)) {
        advance();
        node->modifyAction = "replace";
        if (match(TokenType::LPAREN)) {
            // replace(lineNum) { ... }
            auto indexExpr = parseExpression();
            node->modifyIndex = static_cast<int>(indexExpr->numberValue);
            expect(TokenType::RPAREN, "Expected ')' after line number");
        }
        node->body = parseBlock();
    } else if (check(TokenType::KW_DELETE)) {
        advance();
        node->modifyAction = "delete";
        if (match(TokenType::LPAREN)) {
            auto indexExpr = parseExpression();
            node->modifyIndex = static_cast<int>(indexExpr->numberValue);
            expect(TokenType::RPAREN, "Expected ')' after line number");
        }
        // No body for delete
    } else if (check(TokenType::KW_INSERT)) {
        advance();
        node->modifyAction = "insert";
        expect(TokenType::LPAREN, "Expected '(' after insert");
        auto indexExpr = parseExpression();
        node->modifyIndex = static_cast<int>(indexExpr->numberValue);
        expect(TokenType::RPAREN, "Expected ')' after position");
        node->body = parseBlock();
    } else {
        // Default: full replace (original behavior)
        node->modifyAction = "replace";
        node->body = parseBlock();
    }
    return node;
}

ASTNodePtr Parser::parseDeleteStatement() {
    auto node = makeNode(NodeType::DELETE_STATEMENT, current());
    advance(); // skip 'delete'
    node->targetName = expect(TokenType::IDENTIFIER, "Expected target name").value;
    
    if (match(TokenType::KW_RUNTIME)) {
        node->isForever = false;
    } else if (match(TokenType::KW_FOREVER)) {
        node->isForever = true;
    }
    return node;
}

ASTNodePtr Parser::parseVarcodeDeclaration(bool isConst) {
    if (isConst) advance(); // skip 'const'
    auto node = makeNode(NodeType::VARCODE_DECLARATION, current());
    advance(); // skip 'varcode'
    node->boolValue = isConst;
    node->name = expect(TokenType::IDENTIFIER, "Expected varcode name").value;
    expect(TokenType::ASSIGN, "Expected '=' after varcode name");
    node->body = parseBlock();
    return node;
}

ASTNodePtr Parser::parseFileVarDeclaration() {
    auto node = makeNode(NodeType::FILEVAR_DECLARATION, current());
    advance(); // skip ':'
    advance(); // skip 'var'
    node->name = expect(TokenType::IDENTIFIER, "Expected file variable name").value;
    if (match(TokenType::ASSIGN)) {
        node->left = parseExpression();
    }
    return node;
}

ASTNodePtr Parser::parseEnumDeclaration() {
    auto node = makeNode(NodeType::ENUM_DECLARATION, current());
    advance(); // skip 'enum'
    node->name = expect(TokenType::IDENTIFIER, "Expected enum name").value;
    expect(TokenType::LBRACE, "Expected '{' after enum name");
    skipStatementTerminators();
    
    int index = 0;
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        std::string memberName = expect(TokenType::IDENTIFIER, "Expected enum member name").value;
        
        // Optional explicit value: = <number> or = <string>
        ASTNodePtr valueNode = nullptr;
        if (match(TokenType::ASSIGN)) {
            valueNode = parsePrimary();
        }
        
        if (valueNode) {
            node->objectPairs.push_back({memberName, valueNode});
        } else {
            // Auto-assign integer index
            auto numNode = makeNode(NodeType::NUMBER_LITERAL, current());
            numNode->numberValue = index;
            node->objectPairs.push_back({memberName, numNode});
        }
        index++;
        
        // Skip comma and/or newlines between members
        match(TokenType::COMMA);
        skipStatementTerminators();
    }
    expect(TokenType::RBRACE, "Expected '}' to close enum");
    return node;
}

ASTNodePtr Parser::parseModuleDeclaration() {
    auto node = makeNode(NodeType::MODULE_DECLARATION, current());
    advance(); // skip 'module'
    node->name = expect(TokenType::IDENTIFIER, "Expected module name").value;
    expect(TokenType::LBRACE, "Expected '{' after module name");
    skipStatementTerminators();
    
    // Parse module body: var/const declarations, function declarations
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        if (check(TokenType::KW_FUNCTION)) {
            node->children.push_back(parseFunctionDeclaration());
        } else if (check(TokenType::KW_VAR) || check(TokenType::KW_CONST)) {
            node->children.push_back(parseVarDeclaration(check(TokenType::KW_CONST)));
        } else if (check(TokenType::KW_CLASS)) {
            node->children.push_back(parseClassDeclaration());
        } else if (check(TokenType::KW_ENUM)) {
            node->children.push_back(parseEnumDeclaration());
        } else if (check(TokenType::KW_MODULE)) {
            // Nested modules
            if (peek().type == TokenType::IDENTIFIER && peek(2).type == TokenType::LBRACE) {
                node->children.push_back(parseModuleDeclaration());
            } else {
                node->children.push_back(parseExpressionStatement());
            }
        } else {
            node->children.push_back(parseExpressionStatement());
        }
        skipStatementTerminators();
    }
    expect(TokenType::RBRACE, "Expected '}' to close module");
    return node;
}

ASTNodePtr Parser::parseIfStatement() {
    auto node = makeNode(NodeType::IF_STATEMENT, current());
    advance(); // skip 'if'
    
    bool hasParen = match(TokenType::LPAREN);
    node->condition = parseExpression();
    if (hasParen) expect(TokenType::RPAREN, "Expected ')'");
    
    node->thenBranch = parseBlockOrStatement();
    
    skipStatementTerminators();
    
    if (check(TokenType::KW_ELSEIF)) {
        node->elseBranch = parseIfStatement(); // Reuse as elseif chain
    } else if (match(TokenType::KW_ELSE)) {
        if (check(TokenType::KW_IF)) {
            node->elseBranch = parseIfStatement();
        } else {
            node->elseBranch = parseBlockOrStatement();
        }
    }
    
    return node;
}

ASTNodePtr Parser::parseWhileStatement() {
    auto node = makeNode(NodeType::WHILE_STATEMENT, current());
    advance(); // skip 'while'
    bool hasParen = match(TokenType::LPAREN);
    node->condition = parseExpression();
    if (hasParen) expect(TokenType::RPAREN, "Expected ')'");
    node->body = parseBlockOrStatement();
    return node;
}

ASTNodePtr Parser::parseForStatement() {
    auto node = makeNode(NodeType::FOR_STATEMENT, current());
    advance(); // skip 'for'
    expect(TokenType::LPAREN, "Expected '('");
    
    // Init
    if (!check(TokenType::SEMICOLON)) {
        if (check(TokenType::KW_VAR)) {
            node->init = parseVarDeclaration(false);
        } else {
            node->init = parseExpressionStatement();
        }
    }
    match(TokenType::SEMICOLON);
    
    // Condition
    if (!check(TokenType::SEMICOLON)) {
        node->condition = parseExpression();
    }
    match(TokenType::SEMICOLON);
    
    // Update
    if (!check(TokenType::RPAREN)) {
        node->update = parseExpression();
    }
    expect(TokenType::RPAREN, "Expected ')'");
    
    node->body = parseBlockOrStatement();
    return node;
}

ASTNodePtr Parser::parseForeachStatement() {
    auto node = makeNode(NodeType::FOREACH_STATEMENT, current());
    advance(); // skip 'foreach'
    expect(TokenType::LPAREN, "Expected '('");
    // foreach (x in list) and foreach (var x in list) / (let x in list)
    if (check(TokenType::KW_VAR) || (check(TokenType::IDENTIFIER) && current().value == "let" &&
                                     peek().type == TokenType::IDENTIFIER)) advance();
    node->name = expect(TokenType::IDENTIFIER, "Expected variable name").value;
    expect(TokenType::KW_IN, "Expected 'in'");
    node->condition = parseExpression(); // the iterable
    expect(TokenType::RPAREN, "Expected ')'");
    node->body = parseBlockOrStatement();
    return node;
}

ASTNodePtr Parser::parseReturnStatement() {
    auto node = makeNode(NodeType::RETURN_STATEMENT, current());
    advance(); // skip 'return'
    if (!isStatementTerminator() && !check(TokenType::RBRACE) && !isAtEnd()) {
        node->left = parseExpression();
    }
    return node;
}

ASTNodePtr Parser::parseBreakStatement() {
    auto node = makeNode(NodeType::BREAK_STATEMENT, current());
    advance();
    return node;
}

ASTNodePtr Parser::parseContinueStatement() {
    auto node = makeNode(NodeType::CONTINUE_STATEMENT, current());
    advance();
    return node;
}

ASTNodePtr Parser::parseThrowStatement() {
    auto node = makeNode(NodeType::THROW_STATEMENT, current());
    advance(); // skip 'throw'
    node->left = parseExpression();
    return node;
}

ASTNodePtr Parser::parseTryCatch() {
    auto node = makeNode(NodeType::TRY_CATCH, current());
    advance(); // skip 'try'
    node->body = parseBlock();
    
    if (match(TokenType::KW_CATCH)) {
        if (match(TokenType::LPAREN)) {
            node->catchVar = expect(TokenType::IDENTIFIER, "Expected catch variable").value;
            expect(TokenType::RPAREN, "Expected ')'");
        }
        node->elseBranch = parseBlock(); // catch block
    }
    
    if (match(TokenType::KW_FINALLY)) {
        node->finallyBlock = parseBlock();
    }
    
    return node;
}

ASTNodePtr Parser::parseSwitchStatement() {
    auto node = makeNode(NodeType::SWITCH_STATEMENT, current());
    advance(); // skip 'switch'
    bool hasParen = match(TokenType::LPAREN);
    node->condition = parseExpression();
    if (hasParen) expect(TokenType::RPAREN, "Expected ')'");
    
    expect(TokenType::LBRACE, "Expected '{'");
    skipStatementTerminators();
    
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        auto caseNode = makeNode(NodeType::CASE_CLAUSE);
        if (match(TokenType::KW_CASE)) {
            caseNode->condition = parseExpression();
            expect(TokenType::COLON, "Expected ':'");
        } else if (match(TokenType::KW_DEFAULT)) {
            caseNode->isDefault = true;
            expect(TokenType::COLON, "Expected ':'");
        }
        
        skipStatementTerminators();
        while (!check(TokenType::KW_CASE) && !check(TokenType::KW_DEFAULT) && 
               !check(TokenType::RBRACE) && !isAtEnd()) {
            caseNode->children.push_back(parseStatement());
            skipStatementTerminators();
        }
        
        node->children.push_back(caseNode);
    }
    
    expect(TokenType::RBRACE, "Expected '}'");
    return node;
}

ASTNodePtr Parser::parseVarDeclaration(bool isConst) {
    auto node = makeNode(isConst ? NodeType::CONST_DECLARATION : NodeType::VAR_DECLARATION, current());
    advance(); // skip 'var' or 'const'
    // Allow keywords that are also valid as variable names
    if (check(TokenType::IDENTIFIER) || check(TokenType::KW_CLIENT) ||
        check(TokenType::KW_SERVER) || check(TokenType::KW_FILE) ||
        check(TokenType::KW_ADD) || check(TokenType::KW_REPLACE) ||
        check(TokenType::KW_INSERT) || check(TokenType::KW_MODULE)) {
        node->name = current().value;
        advance();
    } else {
        node->name = expect(TokenType::IDENTIFIER, "Expected variable name").value;
    }
    if (match(TokenType::ASSIGN)) {
        node->left = parseExpression();
    }
    return node;
}

ASTNodePtr Parser::parseExpressionStatement() {
    const Token startTok = current();   // statements report the line they start on
    auto expr = parseExpression();
    
    // Check for assignment: identifier = expr
    if (check(TokenType::ASSIGN) && (expr->type == NodeType::IDENTIFIER || 
        expr->type == NodeType::MEMBER_EXPR || expr->type == NodeType::INDEX_EXPR)) {
        advance(); // skip '='
        auto node = makeNode(NodeType::ASSIGNMENT, startTok);
        node->left = expr;
        node->right = parseExpression();
        return node;
    }
    
    // Check for compound assignment
    if ((check(TokenType::PLUS_ASSIGN) || check(TokenType::MINUS_ASSIGN) ||
         check(TokenType::STAR_ASSIGN) || check(TokenType::SLASH_ASSIGN) || check(TokenType::PERCENT_ASSIGN)) &&
        (expr->type == NodeType::IDENTIFIER || expr->type == NodeType::MEMBER_EXPR || expr->type == NodeType::INDEX_EXPR)) {
        auto node = makeNode(NodeType::COMPOUND_ASSIGNMENT, startTok);
        node->op = advance().value;
        node->left = expr;
        node->right = parseExpression();
        return node;
    }
    
    auto stmt = makeNode(NodeType::EXPRESSION_STMT, startTok);
    stmt->left = expr;
    return stmt;
}

// Expression Parsing with Precedence Climbing

ASTNodePtr Parser::parseExpression() {
    return parseAssignment();
}

ASTNodePtr Parser::parseAssignment() {
    auto left = parseTernary();
    
    if (check(TokenType::ASSIGN) && (left->type == NodeType::IDENTIFIER || 
        left->type == NodeType::MEMBER_EXPR || left->type == NodeType::INDEX_EXPR)) {
        advance();
        auto node = makeNode(NodeType::ASSIGNMENT);
        node->left = left;
        node->right = parseAssignment();
        return node;
    }
    
    return left;
}

ASTNodePtr Parser::parseTernary() {
    auto expr = parsePipe();
    if (match(TokenType::QUESTION)) {
        auto node = makeNode(NodeType::TERNARY_EXPR);
        node->condition = expr;
        node->thenBranch = makeNode(NodeType::EXPRESSION_STMT);
        node->thenBranch->left = parseExpression();
        expect(TokenType::COLON, "Expected ':' in ternary");
        node->elseBranch = makeNode(NodeType::EXPRESSION_STMT);
        node->elseBranch->left = parseExpression();
        return node;
    }
    return expr;
}

ASTNodePtr Parser::parsePipe() {
    auto left = parseNullCoalesce();
    while (match(TokenType::PIPE_ARROW)) {
        auto node = makeNode(NodeType::PIPE_EXPR);
        node->left = left;
        node->right = parseNullCoalesce();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parseNullCoalesce() {
    auto left = parseOr();
    while (match(TokenType::NULLCOAL)) {
        auto node = makeNode(NodeType::NULL_COALESCE_EXPR);
        node->left = left;
        node->right = parseOr();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parseOr() {
    auto left = parseAnd();
    while (match(TokenType::OR_OP) || match(TokenType::KW_OR)) {
        auto node = makeNode(NodeType::BINARY_EXPR);
        node->op = "||";
        node->left = left;
        node->right = parseAnd();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parseAnd() {
    auto left = parseBitwiseOr();
    while (match(TokenType::AND_OP) || match(TokenType::KW_AND)) {
        auto node = makeNode(NodeType::BINARY_EXPR);
        node->op = "&&";
        node->left = left;
        node->right = parseBitwiseOr();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parseBitwiseOr() {
    auto left = parseBitwiseXor();
    while (match(TokenType::BITOR)) {
        auto node = makeNode(NodeType::BINARY_EXPR);
        node->op = "|";
        node->left = left;
        node->right = parseBitwiseXor();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parseBitwiseXor() {
    auto left = parseBitwiseAnd();
    while (match(TokenType::BITXOR)) {
        auto node = makeNode(NodeType::BINARY_EXPR);
        node->op = "^";
        node->left = left;
        node->right = parseBitwiseAnd();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parseBitwiseAnd() {
    auto left = parseEquality();
    while (match(TokenType::BITAND)) {
        auto node = makeNode(NodeType::BINARY_EXPR);
        node->op = "&";
        node->left = left;
        node->right = parseEquality();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parseEquality() {
    auto left = parseComparison();
    while (check(TokenType::EQUAL) || check(TokenType::NOT_EQUAL)) {
        auto node = makeNode(NodeType::BINARY_EXPR);
        node->op = advance().value;
        node->left = left;
        node->right = parseComparison();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parseComparison() {
    auto left = parseShift();
    while (check(TokenType::LESS) || check(TokenType::GREATER) ||
           check(TokenType::LESS_EQUAL) || check(TokenType::GREATER_EQUAL)) {
        auto node = makeNode(NodeType::BINARY_EXPR);
        node->op = advance().value;
        node->left = left;
        node->right = parseShift();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parseShift() {
    auto left = parseAddition();
    while (check(TokenType::LSHIFT) || check(TokenType::RSHIFT)) {
        auto node = makeNode(NodeType::BINARY_EXPR);
        node->op = advance().value;
        node->left = left;
        node->right = parseAddition();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parseAddition() {
    auto left = parseMultiplication();
    while (check(TokenType::PLUS) || check(TokenType::MINUS)) {
        auto node = makeNode(NodeType::BINARY_EXPR);
        node->op = advance().value;
        node->left = left;
        node->right = parseMultiplication();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parseMultiplication() {
    auto left = parsePower();
    while (check(TokenType::STAR) || check(TokenType::SLASH) || check(TokenType::PERCENT)) {
        auto node = makeNode(NodeType::BINARY_EXPR);
        node->op = advance().value;
        node->left = left;
        node->right = parsePower();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parsePower() {
    auto left = parseUnary();
    if (match(TokenType::POWER)) {
        auto node = makeNode(NodeType::BINARY_EXPR);
        node->op = "**";
        node->left = left;
        node->right = parsePower(); // Right-associative
        return node;
    }
    return left;
}

ASTNodePtr Parser::parseUnary() {
    if (check(TokenType::MINUS) || check(TokenType::NOT_OP) || check(TokenType::KW_NOT) ||
        check(TokenType::BITNOT) || check(TokenType::INCREMENT) || check(TokenType::DECREMENT)) {
        auto node = makeNode(NodeType::UNARY_EXPR);
        node->op = advance().value;
        node->left = parseUnary();
        return node;
    }
    return parsePostfix();
}

ASTNodePtr Parser::parsePostfix() {
    auto expr = parseCall();
    while (check(TokenType::INCREMENT) || check(TokenType::DECREMENT)) {
        auto node = makeNode(NodeType::UNARY_EXPR);
        node->op = advance().value + "_post";
        node->left = expr;
        expr = node;
    }
    return expr;
}

ASTNodePtr Parser::parseCall() {
    auto expr = parsePrimary();
    
    while (true) {
        // Method chains may continue on the next line:
        //   new QueryBuilder()
        //       .table("users")
        if (check(TokenType::NEWLINE)) {
            size_t la = pos_;
            while (la < tokens_.size() && tokens_[la].type == TokenType::NEWLINE) ++la;
            if (la < tokens_.size() && (tokens_[la].type == TokenType::DOT || tokens_[la].type == TokenType::OPTIONAL_CHAIN))
                pos_ = la;
        }
        if (check(TokenType::LPAREN)) {
            advance();
            auto call = makeNode(NodeType::CALL_EXPR);
            call->left = expr;
            call->arguments = parseArgumentList();
            expect(TokenType::RPAREN, "Expected ')' after arguments");
            expr = call;
        } else if (check(TokenType::DOT) || check(TokenType::OPTIONAL_CHAIN)) {
            bool isOptional = check(TokenType::OPTIONAL_CHAIN);
            advance(); // consume DOT or OPTIONAL_CHAIN
            auto member = makeNode(isOptional ? NodeType::OPTIONAL_MEMBER_EXPR : NodeType::MEMBER_EXPR);
            member->object = expr;
            // Allow identifiers and any keyword as property/method name
            if (check(TokenType::IDENTIFIER) || 
                (static_cast<int>(current().type) >= static_cast<int>(TokenType::KW_IF) &&
                 static_cast<int>(current().type) <= static_cast<int>(TokenType::KW_INSERT))) {
                member->memberName = advance().value;
            } else {
                member->memberName = expectName("Expected property name");
            }
            expr = member;
        } else if (check(TokenType::LBRACKET)) {
            advance();
            auto index = makeNode(NodeType::INDEX_EXPR);
            index->object = expr;
            index->left = parseExpression();
            expect(TokenType::RBRACKET, "Expected ']'");
            expr = index;
        } else {
            break;
        }
    }
    
    return expr;
}

ASTNodePtr Parser::parsePrimary() {
    // Number
    if (check(TokenType::INTEGER) || check(TokenType::FLOAT)) {
        auto node = makeNode(NodeType::NUMBER_LITERAL, current());
        node->numberValue = std::stod(advance().value);
        return node;
    }
    
    // String
    if (check(TokenType::STRING)) {
        auto node = makeNode(NodeType::STRING_LITERAL, current());
        node->stringValue = advance().value;
        return node;
    }
    
    // Boolean
    if (check(TokenType::BOOLEAN)) {
        auto node = makeNode(NodeType::BOOLEAN_LITERAL, current());
        node->boolValue = (advance().value == "true");
        return node;
    }
    
    // Null
    if (check(TokenType::KW_NULL)) {
        advance();
        return makeNode(NodeType::NULL_LITERAL);
    }
    
    // This
    if (check(TokenType::KW_THIS)) {
        advance();
        return makeNode(NodeType::THIS_EXPR);
    }
    
    // New expression
    if (check(TokenType::KW_NEW)) {
        advance();
        auto node = makeNode(NodeType::NEW_EXPR);
        node->name = expect(TokenType::IDENTIFIER, "Expected class name after 'new'").value;
        expect(TokenType::LPAREN, "Expected '('");
        node->arguments = parseArgumentList();
        expect(TokenType::RPAREN, "Expected ')'");
        return node;
    }
    
    // Lambda: function(params) { body }
    if (check(TokenType::KW_FUNCTION) && peek().type == TokenType::LPAREN) {
        return parseLambda();
    }
    
    // Array literal
    if (check(TokenType::LBRACKET)) {
        return parseArrayLiteral();
    }
    
    // Object literal
    if (check(TokenType::LBRACE)) {
        // Could be block or object - peek to decide
        // Skip newlines in lookahead to handle multi-line objects
        size_t la = 1;
        while (pos_ + la < tokens_.size() && tokens_[pos_ + la].type == TokenType::NEWLINE) la++;
        TokenType laType = (pos_ + la < tokens_.size()) ? tokens_[pos_ + la].type : TokenType::END_OF_FILE;
        size_t la2 = la + 1;
        while (pos_ + la2 < tokens_.size() && tokens_[pos_ + la2].type == TokenType::NEWLINE) la2++;
        TokenType la2Type = (pos_ + la2 < tokens_.size()) ? tokens_[pos_ + la2].type : TokenType::END_OF_FILE;
        
        if ((laType == TokenType::IDENTIFIER || laType == TokenType::STRING || 
             (laType >= TokenType::KW_IF && laType <= TokenType::KW_ENUM)) && la2Type == TokenType::COLON) {
            return parseObjectLiteral();
        }
        if (laType == TokenType::RBRACE) {
            return parseObjectLiteral(); // Empty object
        }
        return parseBlock();
    }
    
    // Arrow function:  (a, b) => expr   |   (a) => { ... }   |   x => expr
    if (isArrowLambdaStart()) return parseArrowLambda();

    // Parenthesized expression
    if (match(TokenType::LPAREN)) {
        auto expr = parseExpression();
        expect(TokenType::RPAREN, "Expected ')'");
        return expr;
    }
    
    // A keyword directly followed by '(' in expression position is a call to a
    // function of that name (builtins such as replace(), instance(), add()).
    {
        static const std::unordered_set<std::string> exprKeywords = {
            "function", "func", "fn", "new", "this", "super", "typeof", "lambda", "if", "match",
            "switch", "await", "async", "not", "and", "or", "in", "true", "false", "null", "none"};
        const Token& t = current();
        if (t.type != TokenType::IDENTIFIER && t.type != TokenType::STRING && peek().type == TokenType::LPAREN &&
            !t.value.empty() && std::isalpha((unsigned char)t.value[0]) && !exprKeywords.count(t.value)) {
            auto node = makeNode(NodeType::IDENTIFIER, current());
            node->name = advance().value;
            return node;
        }
    }

    // Identifier (and keywords that can be used as identifiers in expressions)
    if (check(TokenType::IDENTIFIER) || check(TokenType::KW_SERVER) || check(TokenType::KW_CLIENT)
        || check(TokenType::KW_FILE) || check(TokenType::KW_MODULE) || check(TokenType::KW_DEFAULT)
        || check(TokenType::KW_DELETE) || check(TokenType::KW_IMPORT)
        || check(TokenType::KW_REPLACE) || check(TokenType::KW_ADD) || check(TokenType::KW_INSERT)) {
        auto node = makeNode(NodeType::IDENTIFIER, current());
        node->name = advance().value;
        return node;
    }
    
    throw error("Unexpected token: '" + current().value + "'");
}

ASTNodePtr Parser::parseObjectLiteral() {
    auto node = makeNode(NodeType::OBJECT_LITERAL);
    expect(TokenType::LBRACE, "Expected '{'");
    skipStatementTerminators();
    
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        std::string key;
        if (check(TokenType::STRING)) {
            key = advance().value;
        } else if (check(TokenType::IDENTIFIER)) {
            key = advance().value;
        } else {
            // Allow keywords (class, for, if, etc.) as property names
            auto& tok = current();
            if (tok.type >= TokenType::KW_IF && tok.type <= TokenType::KW_INSERT) {
                key = advance().value;
            } else {
                key = expectName("Expected property name");
            }
        }
        expect(TokenType::COLON, "Expected ':'");
        auto value = parseExpression();
        node->objectPairs.push_back({key, value});
        
        if (!check(TokenType::RBRACE)) {
            if (!match(TokenType::COMMA)) {
                skipStatementTerminators();
            }
        }
        skipStatementTerminators();
    }
    
    expect(TokenType::RBRACE, "Expected '}'");
    return node;
}

ASTNodePtr Parser::parseArrayLiteral() {
    auto node = makeNode(NodeType::ARRAY_LITERAL);
    expect(TokenType::LBRACKET, "Expected '['");
    
    while (!check(TokenType::RBRACKET) && !isAtEnd()) {
        if (match(TokenType::SPREAD)) {
            auto spread = makeNode(NodeType::SPREAD_EXPR);
            spread->left = parseExpression();
            node->children.push_back(spread);
        } else {
            node->children.push_back(parseExpression());
        }
        if (!check(TokenType::RBRACKET)) {
            expect(TokenType::COMMA, "Expected ','");
        }
    }
    
    expect(TokenType::RBRACKET, "Expected ']'");
    return node;
}

bool Parser::isArrowLambdaStart() const {
    auto at = [&](size_t i) { return pos_ + i < tokens_.size() ? tokens_[pos_ + i].type : TokenType::END_OF_FILE; };
    if (at(0) == TokenType::IDENTIFIER) return at(1) == TokenType::FAT_ARROW;
    if (at(0) != TokenType::LPAREN) return false;
    size_t i = 1;
    while (at(i) == TokenType::IDENTIFIER || at(i) == TokenType::COMMA || at(i) == TokenType::NEWLINE) ++i;
    return at(i) == TokenType::RPAREN && at(i + 1) == TokenType::FAT_ARROW;
}

ASTNodePtr Parser::parseArrowLambda() {
    auto node = makeNode(NodeType::LAMBDA_EXPR, current());
    if (check(TokenType::IDENTIFIER)) {
        node->params.push_back(advance().value);
    } else {
        expect(TokenType::LPAREN, "Expected '('");
        while (check(TokenType::NEWLINE)) advance();
        while (!check(TokenType::RPAREN) && !isAtEnd()) {
            node->params.push_back(expect(TokenType::IDENTIFIER, "Expected parameter name").value);
            while (check(TokenType::NEWLINE)) advance();
            if (!check(TokenType::RPAREN)) expect(TokenType::COMMA, "Expected ','");
            while (check(TokenType::NEWLINE)) advance();
        }
        expect(TokenType::RPAREN, "Expected ')'");
    }
    expect(TokenType::FAT_ARROW, "Expected '=>'");
    if (check(TokenType::LBRACE)) {
        node->body = parseBlock();
    } else {
        // expression body: wrap as { return expr }
        auto ret = makeNode(NodeType::RETURN_STATEMENT, current());
        ret->left = parseExpression();
        auto block = makeNode(NodeType::BLOCK, ret->token);
        block->children.push_back(ret);
        node->body = block;
    }
    return node;
}

ASTNodePtr Parser::parseLambda() {
    auto node = makeNode(NodeType::LAMBDA_EXPR, current());
    advance(); // skip 'function'
    expect(TokenType::LPAREN, "Expected '('");
    node->params = parseParameterList(); node->paramDefaults = lastDefaults_;
    expect(TokenType::RPAREN, "Expected ')'");
    node->body = parseBlock();
    return node;
}

std::vector<std::string> Parser::parseParameterList() {
    std::vector<std::string> params;
    lastDefaults_.clear();
    while (!check(TokenType::RPAREN) && !isAtEnd()) {
        if (match(TokenType::SPREAD)) {
            // rest parameter: func sum(...nums) — collects the remaining arguments
            params.push_back("..." + expectName("Expected parameter name"));
            lastDefaults_.resize(params.size());
            break;
        }
        params.push_back(expectName("Expected parameter name"));
        // default value:  func greet(name, prefix = "Hello")
        if (match(TokenType::ASSIGN)) lastDefaults_.resize(params.size()), lastDefaults_.back() = parseExpression();
        else lastDefaults_.resize(params.size());
        if (!check(TokenType::RPAREN)) {
            expect(TokenType::COMMA, "Expected ','");
        }
    }
    return params;
}

std::vector<ASTNodePtr> Parser::parseArgumentList() {
    std::vector<ASTNodePtr> args;
    while (!check(TokenType::RPAREN) && !isAtEnd()) {
        if (match(TokenType::SPREAD)) {
            auto spread = makeNode(NodeType::SPREAD_EXPR);
            spread->left = parseExpression();
            args.push_back(spread);
        } else {
            args.push_back(parseExpression());
        }
        if (!check(TokenType::RPAREN)) {
            expect(TokenType::COMMA, "Expected ','");
        }
    }
    return args;
}

} // namespace versscript
