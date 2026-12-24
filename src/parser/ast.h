#pragma once
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include "lexer/token.h"

namespace versscript {

// Forward declarations
struct ASTNode;
using ASTNodePtr = std::shared_ptr<ASTNode>;

enum class NodeType {
    // Program
    PROGRAM,
    BLOCK,
    
    // Statements
    EXPRESSION_STMT,
    VAR_DECLARATION,
    CONST_DECLARATION,
    ASSIGNMENT,
    COMPOUND_ASSIGNMENT,
    IF_STATEMENT,
    WHILE_STATEMENT,
    FOR_STATEMENT,
    FOREACH_STATEMENT,
    RETURN_STATEMENT,
    BREAK_STATEMENT,
    CONTINUE_STATEMENT,
    THROW_STATEMENT,
    TRY_CATCH,
    SWITCH_STATEMENT,
    CASE_CLAUSE,
    
    // Declarations
    FUNCTION_DECLARATION,
    CLASS_DECLARATION,
    CONSTRUCTOR_DECLARATION,
    METHOD_DECLARATION,
    
    // Expressions
    BINARY_EXPR,
    UNARY_EXPR,
    CALL_EXPR,
    MEMBER_EXPR,
    OPTIONAL_MEMBER_EXPR,
    INDEX_EXPR,
    NEW_EXPR,
    THIS_EXPR,
    TERNARY_EXPR,
    NULL_COALESCE_EXPR,
    PIPE_EXPR,
    SPREAD_EXPR,
    
    // Literals
    NUMBER_LITERAL,
    STRING_LITERAL,
    BOOLEAN_LITERAL,
    NULL_LITERAL,
    ARRAY_LITERAL,
    OBJECT_LITERAL,
    
    // Identifier
    IDENTIFIER,
    
    // Special Versscript features
    IMPORT_STATEMENT,
    IMPORT_FILE,
    IMPORT_COMMUNITY,
    SETTINGS_DECLARATION,
    PERMISSIONS_DECLARATION,
    INSTANCE_DECLARATION,
    RUNTIME_FUNCTION,
    MODIFY_STATEMENT,
    DELETE_STATEMENT,
    CODE_SPLIT,
    ENUM_DECLARATION,
    MODULE_DECLARATION,
    VARCODE_DECLARATION,
    FILEVAR_DECLARATION,
    
    // Lambda
    LAMBDA_EXPR,
};

struct Value;

struct ASTNode {
    NodeType type;
    Token token;

    // Interpreter caches (filled lazily on first evaluation)
    int opCode = -1;                       // decoded operator for binary/unary nodes
    int scopeFlag = -1;                    // block: 1 = declares names (needs own scope), 0 = not
    std::shared_ptr<Value> cachedValue;    // literal value, built once
    
    // Generic children
    std::vector<ASTNodePtr> children;
    
    // Common fields
    std::string stringValue;
    double numberValue = 0;
    bool boolValue = false;
    
    // For declarations
    std::string name;
    std::vector<std::string> params;
    std::vector<ASTNodePtr> paramDefaults;   // default value per parameter (nullptr = none)
    
    // For class
    std::string parentClass;
    std::vector<ASTNodePtr> methods;
    std::vector<ASTNodePtr> properties;
    ASTNodePtr constructorNode;
    
    // For binary ops
    std::string op;
    ASTNodePtr left;
    ASTNodePtr right;
    
    // For control flow
    ASTNodePtr condition;
    ASTNodePtr thenBranch;
    ASTNodePtr elseBranch;
    ASTNodePtr body;
    ASTNodePtr init;
    ASTNodePtr update;
    ASTNodePtr finallyBlock;
    std::string catchVar;
    
    // For import
    std::string moduleName;
    std::string alias;
    std::string filePath;
    std::string author;  // For @author:module community imports
    
    // For settings
    std::unordered_map<std::string, std::string> settings;
    
    // For instance
    std::string instanceName;
    
    // For modify/delete
    std::string targetName;
    bool isForever = false;
    std::string modifyAction; // "replace" (default), "add", "delete", "insert"
    int modifyIndex = -1;     // line index for replace/delete/insert
    
    // Object literal pairs
    std::vector<std::pair<std::string, ASTNodePtr>> objectPairs;
    
    // Caller for method/member access
    ASTNodePtr object;
    std::string memberName;
    std::vector<ASTNodePtr> arguments;
    
    // For case clause
    bool isDefault = false;
    
    // Access modifier
    std::string accessModifier; // "public", "private", "static"

    ASTNode() : type(NodeType::PROGRAM), numberValue(0), boolValue(false), isForever(false), isDefault(false) {}
    ASTNode(NodeType t) : type(t), numberValue(0), boolValue(false), isForever(false), isDefault(false) {}
    ASTNode(NodeType t, const Token& tok) : type(t), token(tok), numberValue(0), boolValue(false), isForever(false), isDefault(false) {}
};

// Factory helpers
inline ASTNodePtr makeNode(NodeType type) {
    return std::make_shared<ASTNode>(type);
}

inline ASTNodePtr makeNode(NodeType type, const Token& token) {
    return std::make_shared<ASTNode>(type, token);
}

} // namespace versscript
