#include "runtime.h"
#include "builtins/builtins.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include "debugger/debugger.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cmath>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <variant>
#include <cstdio>

namespace versscript {

Runtime::Runtime() {
    globalEnv_ = std::make_shared<Environment>();
    modules_.setRuntime(this);
    registerBuiltins();
    registerModuleBuiltins();
}

Runtime::~Runtime() {
    instances_.stopAll();
}

void Runtime::execute(ASTNodePtr program) {
    eval(program, globalEnv_);
    std::cout.flush();
    fflush(stdout);
}

void Runtime::executeFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + filename);
    }
    std::string source((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    file.close();

    // Store the script path for file.self() and other uses
    setSetting("__scriptPath__", filename);
    
    // Load settings hierarchy: user config → project vconf → (script settings applied later)
    loadSettingsHierarchy(filename);
    
    // CommentMode may already be set from .vconf files
    std::string commentMode = getSetting("CommentMode");

    // Pre-scan for CommentMode in settings block before lexing (script overrides vconf)
    auto settingsStart = source.find("<settings:");
    if (settingsStart == std::string::npos) settingsStart = source.find("<settings ");
    if (settingsStart != std::string::npos) {
        auto settingsEnd = source.find(">", settingsStart);
        if (settingsEnd != std::string::npos) {
            std::string settingsContent = source.substr(settingsStart, settingsEnd - settingsStart);
            // Look for CommentMode=xxx or CommentMode:xxx (case-insensitive)
            std::string lower = settingsContent;
            std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
            auto cmPos = lower.find("commentmode");
            if (cmPos != std::string::npos) {
                size_t sepPos = settingsContent.find_first_of("=:", cmPos + 11);
                if (sepPos != std::string::npos) {
                    size_t valStart = sepPos + 1;
                    while (valStart < settingsContent.size() && settingsContent[valStart] == ' ') valStart++;
                    size_t valEnd = settingsContent.find_first_of(",> \t\n\r", valStart);
                    if (valEnd == std::string::npos) valEnd = settingsContent.size();
                    commentMode = settingsContent.substr(valStart, valEnd - valStart);
                }
            }
        }
    }

    Lexer lexer(source, filename);
    if (!commentMode.empty()) {
        lexer.setCommentMode(commentMode);
    }
    auto tokens = lexer.tokenize();
    Parser parser(tokens, filename);
    auto ast = parser.parse();

    // Check for settings block at start of file
    bool hasSettings = false;
    if (ast && ast->type == NodeType::PROGRAM) {
        for (auto& child : ast->children) {
            if (child->type == NodeType::SETTINGS_DECLARATION) {
                hasSettings = true;
                break;
            }
        }
    }
    if (!hasSettings && projectConfigPath_.empty() && userConfigPath_.empty()) {
        std::cerr << "WARNING: No <settings:...> block found in " << filename << std::endl;
        std::cerr << "  Running with default settings. Add a settings block or versscript.vconf" << std::endl;
    }

    execute(ast);
}

void Runtime::setSetting(const std::string& key, const std::string& value) {
    settings_[key] = value;
}

std::string Runtime::getSetting(const std::string& key) const {
    auto it = settings_.find(key);
    return it != settings_.end() ? it->second : "";
}

// Parse a .vconf file: key=value lines, # comments, optional block syntax
bool Runtime::loadVconfFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) return false;
    
    std::string line;
    std::string blockPrefix;
    
    while (std::getline(file, line)) {
        // Trim whitespace
        size_t start = line.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) continue;
        line = line.substr(start);
        size_t end = line.find_last_not_of(" \t\r\n");
        if (end != std::string::npos) line = line.substr(0, end + 1);
        
        // Skip empty lines and comments
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        
        // Block opening: "name {"
        if (line.back() == '{') {
            blockPrefix = line.substr(0, line.size() - 1);
            // Trim trailing whitespace from prefix
            end = blockPrefix.find_last_not_of(" \t");
            blockPrefix = (end != std::string::npos) ? blockPrefix.substr(0, end + 1) + "." : "";
            continue;
        }
        
        // Block closing
        if (line == "}") {
            blockPrefix.clear();
            continue;
        }
        
        // Key=value
        auto eq = line.find('=');
        if (eq != std::string::npos) {
            std::string key = line.substr(0, eq);
            std::string val = line.substr(eq + 1);
            // Trim key and value
            end = key.find_last_not_of(" \t");
            if (end != std::string::npos) key = key.substr(0, end + 1);
            start = val.find_first_not_of(" \t");
            if (start != std::string::npos) val = val.substr(start);
            
            settings_[blockPrefix + key] = val;
        }
        
        // Permissions directive: "Permissions: perm1 perm2 ..."
        if (line.substr(0, 12) == "Permissions:" || line.substr(0, 12) == "permissions:") {
            std::string perms = line.substr(12);
            size_t ps = perms.find_first_not_of(" \t");
            if (ps != std::string::npos) perms = perms.substr(ps);
            settings_["Permissions"] = perms;
        }
        
        // Profile directive: "profile:name"
        if (line.substr(0, 8) == "profile:") {
            std::string profile = line.substr(8);
            applyProfile(profile);
        }
    }
    return true;
}

void Runtime::applyProfile(const std::string& name) {
    if (name == "server") {
        if (settings_.find("instances") == settings_.end()) settings_["instances"] = "parallel";
        if (settings_.find("performance.monitor") == settings_.end()) settings_["performance.monitor"] = "true";
        if (settings_.find("network.tcp") == settings_.end()) settings_["network.tcp"] = "true";
    } else if (name == "secure") {
        settings_["SecurityMode"] = "Strict";
        settings_["Permissions"] = "Strict";
    } else if (name == "dev" || name == "development") {
        settings_["runtime"] = "mutable";
        settings_["functions"] = "mutable";
        devMode_ = true;
        overridePerms_ = true;
    } else if (name == "production") {
        settings_["runtime"] = "locked";
        settings_["functions"] = "immutable";
        settings_["SecurityMode"] = "Strict";
    }
}

void Runtime::loadSettingsHierarchy(const std::string& scriptPath) {
    scriptPath_ = scriptPath;
    namespace fs = std::filesystem;
    
    // 1. User global config: ~/.versscript/config.vconf
#ifdef _WIN32
    const char* userProfile = std::getenv("USERPROFILE");
    if (userProfile) {
        userConfigPath_ = std::string(userProfile) + "\\.versscript\\config.vconf";
    }
#else
    const char* home = std::getenv("HOME");
    if (home) {
        userConfigPath_ = std::string(home) + "/.versscript/config.vconf";
    }
#endif
    if (!userConfigPath_.empty() && fs::exists(userConfigPath_)) {
        loadVconfFile(userConfigPath_);
    }
    
    // 2. Project config: look for versscript.vconf in script's directory, then walk up
    fs::path scriptDir = fs::absolute(fs::path(scriptPath)).parent_path();
    fs::path searchDir = scriptDir;
    for (int depth = 0; depth < 10; depth++) {
        // Check verscript_config.json (project manifest)
        fs::path configJson = searchDir / "verscript_config.json";
        if (fs::exists(configJson) && projectConfigPath_.empty()) {
            loadProjectConfig(configJson.string());
        }
        
        // Check .env file
        fs::path envFile = searchDir / ".env";
        if (fs::exists(envFile)) {
            loadEnvFile(envFile.string());
        }
        
        fs::path vconf = searchDir / "versscript.vconf";
        if (fs::exists(vconf)) {
            projectConfigPath_ = vconf.string();
            loadVconfFile(projectConfigPath_);
            break;
        }
        // Also check .vsettings
        fs::path vsettings = searchDir / "versscript.vsettings";
        if (fs::exists(vsettings)) {
            projectConfigPath_ = vsettings.string();
            loadVconfFile(projectConfigPath_);
            break;
        }
        auto parent = searchDir.parent_path();
        if (parent == searchDir) break; // reached root
        searchDir = parent;
    }
    
    // 3. Script <settings> block will override these when evalSettings() runs
    // 4. CLI overrides applied last (in applyCliOverrides)
    applyPermissionsFromSettings();
}

void Runtime::applyCliOverrides(const std::vector<std::pair<std::string, std::string>>& overrides) {
    cliOverrides_ = overrides;
    for (auto& [key, val] : overrides) {
        settings_[key] = val;
    }
}

void Runtime::reloadSettings() {
    // Clear and reload entire hierarchy
    settings_.clear();
    if (!userConfigPath_.empty() && std::filesystem::exists(userConfigPath_)) {
        loadVconfFile(userConfigPath_);
    }
    if (!projectConfigPath_.empty() && std::filesystem::exists(projectConfigPath_)) {
        loadVconfFile(projectConfigPath_);
    }
    // Re-apply CLI overrides (highest priority)
    for (auto& [key, val] : cliOverrides_) {
        settings_[key] = val;
    }
    applyPermissionsFromSettings();
}

void Runtime::applyPermissionsFromSettings() {
    auto it = settings_.find("Permissions");
    if (it == settings_.end()) it = settings_.find("permissions");
    if (it == settings_.end()) return;
    
    std::string spec = it->second;
    if (spec.find("*") != std::string::npos && spec.find("allow") != std::string::npos) {
        permissions_.grantAll();
    } else if (spec.find("*") != std::string::npos && spec.find("deny") != std::string::npos) {
        permissions_.denyAll();
    } else {
        std::istringstream iss(spec);
        std::string perm;
        while (iss >> perm) {
            if (perm != "allow" && perm != "deny") {
                permissions_.grant(perm);
            }
        }
    }
}

void Runtime::loadEnvFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) return;
    
    std::string line;
    while (std::getline(file, line)) {
        // Trim
        size_t start = line.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) continue;
        line = line.substr(start);
        
        // Skip comments and empty lines
        if (line.empty() || line[0] == '#') continue;
        
        // Parse KEY=VALUE
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        
        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);
        
        // Trim key
        auto kEnd = key.find_last_not_of(" \t");
        if (kEnd != std::string::npos) key = key.substr(0, kEnd + 1);
        
        // Trim value and handle quotes
        auto vStart = val.find_first_not_of(" \t");
        if (vStart != std::string::npos) val = val.substr(vStart);
        auto vEnd = val.find_last_not_of(" \t\r\n");
        if (vEnd != std::string::npos) val = val.substr(0, vEnd + 1);
        
        // Strip surrounding quotes
        if (val.size() >= 2 && ((val.front() == '"' && val.back() == '"') || 
                                 (val.front() == '\'' && val.back() == '\''))) {
            val = val.substr(1, val.size() - 2);
        }
        
        envVars_[key] = val;
    }
    
    // Register env object in global environment
    auto envObj = globalEnv_->get("env");
    if (!envObj || envObj->type != ValueType::OBJECT) {
        envObj = Value::makeObject();
    }
    for (auto& [k, v] : envVars_) {
        envObj->objectValue[k] = Value::makeString(v);
    }
    
    // Add env.get(key) function
    envObj->objectValue["get"] = Value::makeNativeFunction("env.get", [this](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        std::string key = args[0]->toString();
        auto it = envVars_.find(key);
        if (it != envVars_.end()) return Value::makeString(it->second);
        // Fallback to system env
        const char* sysEnv = std::getenv(key.c_str());
        if (sysEnv) return Value::makeString(sysEnv);
        return Value::makeNull();
    });
    
    envObj->objectValue["has"] = Value::makeNativeFunction("env.has", [this](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(false);
        std::string key = args[0]->toString();
        return Value::makeBool(envVars_.count(key) > 0 || std::getenv(key.c_str()) != nullptr);
    });
    
    envObj->objectValue["keys"] = Value::makeNativeFunction("env.keys", [this](std::vector<ValuePtr> args) -> ValuePtr {
        auto arr = Value::makeArray();
        for (auto& [k, v] : envVars_) {
            arr->arrayValue.push_back(Value::makeString(k));
        }
        return arr;
    });
    
    globalEnv_->define("env", envObj);
}

void Runtime::loadProjectConfig(const std::string& path) {
    // Load verscript_config.json — simple JSON-like parsing for flat/nested keys
    std::ifstream file(path);
    if (!file.is_open()) return;
    
    std::string content((std::istreambuf_iterator<char>(file)),
                         std::istreambuf_iterator<char>());
    
    // Store the config path
    if (projectConfigPath_.empty()) {
        projectConfigPath_ = path;
    }
    
    // Simple JSON value extraction for known keys
    auto extractString = [&](const std::string& key) -> std::string {
        std::string search = "\"" + key + "\"";
        auto pos = content.find(search);
        if (pos == std::string::npos) return "";
        pos = content.find(':', pos + search.size());
        if (pos == std::string::npos) return "";
        pos = content.find('"', pos + 1);
        if (pos == std::string::npos) return "";
        auto end = content.find('"', pos + 1);
        if (end == std::string::npos) return "";
        return content.substr(pos + 1, end - pos - 1);
    };
    
    // Map config fields to settings
    std::string name = extractString("name");
    std::string version = extractString("version");
    std::string main = extractString("main");
    std::string commentMode = extractString("commentMode");
    
    if (!name.empty()) settings_["project.name"] = name;
    if (!version.empty()) settings_["project.version"] = version;
    if (!main.empty()) settings_["project.main"] = main;
    if (!commentMode.empty()) settings_["CommentMode"] = commentMode;
    
    // Make project info accessible in scripts
    auto project = Value::makeObject();
    project->objectValue["name"] = Value::makeString(name);
    project->objectValue["version"] = Value::makeString(version);
    project->objectValue["main"] = Value::makeString(main);
    project->objectValue["configPath"] = Value::makeString(path);
    globalEnv_->define("project", project);
}

ValuePtr Runtime::eval(ASTNodePtr node, std::shared_ptr<Environment> env) {
    if (!node) return Value::makeNone();
    
    sandbox_.incrementOps();

    // Debug hook — check breakpoints and stepping
    if (debugger_ && debugger_->isActive()) {
        debugger_->onEval(node, env);
    }
    
    switch (node->type) {
        case NodeType::PROGRAM:
        case NodeType::BLOCK:
            return evalBlock(node, env);
        
        case NodeType::EXPRESSION_STMT:
            return eval(node->left, env);
        
        case NodeType::VAR_DECLARATION:
        case NodeType::CONST_DECLARATION:
            return evalVarDecl(node, env);
        
        case NodeType::ASSIGNMENT:
            return evalAssignment(node, env);
        
        case NodeType::COMPOUND_ASSIGNMENT:
            return evalCompoundAssignment(node, env);
            
        case NodeType::IF_STATEMENT:
            return evalIf(node, env);
        
        case NodeType::WHILE_STATEMENT:
            return evalWhile(node, env);
        
        case NodeType::FOR_STATEMENT:
            return evalFor(node, env);
        
        case NodeType::FOREACH_STATEMENT:
            return evalForEach(node, env);
        
        case NodeType::SWITCH_STATEMENT:
            return evalSwitch(node, env);
        
        case NodeType::TRY_CATCH:
            return evalTryCatch(node, env);
        
        case NodeType::RETURN_STATEMENT: {
            ValuePtr val = node->left ? eval(node->left, env) : Value::makeNone();
            throw ReturnSignal{val};
        }
        
        case NodeType::BREAK_STATEMENT:
            throw BreakSignal{};
        
        case NodeType::CONTINUE_STATEMENT:
            throw ContinueSignal{};
        
        case NodeType::THROW_STATEMENT: {
            ValuePtr val = eval(node->left, env);
            std::string msg = val->toString();
            // Notify debugger of exception (uncaught at this point — may be caught by try/catch above)
            if (debugger_ && debugger_->isActive()) {
                debugger_->onException(msg, node->token.filename, node->token.line, false);
            }
            throw std::runtime_error(msg);
        }
        
        case NodeType::FUNCTION_DECLARATION:
            return evalFuncDecl(node, env);
        
        case NodeType::CLASS_DECLARATION:
            return evalClassDecl(node, env);
        
        case NodeType::NEW_EXPR:
            return evalNewExpr(node, env);
        
        case NodeType::CALL_EXPR:
            return evalCallExpr(node, env);
        
        case NodeType::MEMBER_EXPR:
            return evalMemberExpr(node, env);
        
        case NodeType::INDEX_EXPR:
            return evalIndexExpr(node, env);
        
        case NodeType::BINARY_EXPR:
            return evalBinaryExpr(node, env);
        
        case NodeType::UNARY_EXPR:
            return evalUnaryExpr(node, env);
        
        case NodeType::TERNARY_EXPR:
            return evalTernary(node, env);
        
        case NodeType::NULL_COALESCE_EXPR:
            return evalNullCoalesce(node, env);
        
        case NodeType::PIPE_EXPR:
            return evalPipeExpr(node, env);
        
        case NodeType::OPTIONAL_MEMBER_EXPR:
            return evalOptionalMemberExpr(node, env);
        
        case NodeType::NUMBER_LITERAL: {
            double val = node->numberValue;
            if (val == std::floor(val) && std::abs(val) < 1e15) {
                return Value::makeInt(static_cast<int64_t>(val));
            }
            return Value::makeFloat(val);
        }
        
        case NodeType::STRING_LITERAL:
            return Value::makeString(node->stringValue);
        
        case NodeType::BOOLEAN_LITERAL:
            return Value::makeBool(node->boolValue);
        
        case NodeType::NULL_LITERAL:
            return Value::makeNull();
        
        case NodeType::IDENTIFIER: {
            ValuePtr val = env->get(node->name);
            if (!val) {
                throw std::runtime_error("Undefined variable: '" + node->name + "'");
            }
            return val;
        }
        
        case NodeType::THIS_EXPR: {
            ValuePtr val = env->get("this");
            if (!val) throw std::runtime_error("'this' used outside of class context");
            return val;
        }
        
        case NodeType::OBJECT_LITERAL:
            return evalObjectLiteral(node, env);
        
        case NodeType::ARRAY_LITERAL:
            return evalArrayLiteral(node, env);
        
        case NodeType::LAMBDA_EXPR:
            return evalLambda(node, env);
        
        case NodeType::IMPORT_STATEMENT:
        case NodeType::IMPORT_FILE:
        case NodeType::IMPORT_COMMUNITY:
            return evalImport(node, env);
        
        case NodeType::SETTINGS_DECLARATION:
            return evalSettings(node, env);
        
        case NodeType::PERMISSIONS_DECLARATION:
            return evalPermissions(node, env);
        
        case NodeType::INSTANCE_DECLARATION:
            return evalInstance(node, env);
        
        case NodeType::RUNTIME_FUNCTION:
            return evalRuntimeFunc(node, env);
        
        case NodeType::MODIFY_STATEMENT:
            return evalModify(node, env);
        
        case NodeType::DELETE_STATEMENT:
            return evalDelete(node, env);
        
        case NodeType::ENUM_DECLARATION:
            return evalEnumDecl(node, env);
        
        case NodeType::MODULE_DECLARATION:
            return evalModuleDecl(node, env);
        
        case NodeType::VARCODE_DECLARATION:
            return evalVarcodeDecl(node, env);
        
        case NodeType::FILEVAR_DECLARATION:
            return evalFileVarDecl(node, env);
        
        default:
            throw std::runtime_error("Unknown AST node type");
    }
}

ValuePtr Runtime::evalBlock(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr result = Value::makeNone();
    auto blockEnv = (node->type == NodeType::PROGRAM) ? env : env->createChild();
    for (auto& child : node->children) {
        result = eval(child, blockEnv);
    }
    return result;
}

ValuePtr Runtime::evalVarDecl(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr val = node->left ? eval(node->left, env) : Value::makeNull();
    if (node->type == NodeType::CONST_DECLARATION) {
        env->defineConst(node->name, val);
    } else {
        env->define(node->name, val);
    }
    return val;
}

ValuePtr Runtime::evalAssignment(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr val = eval(node->right, env);
    
    if (node->left->type == NodeType::IDENTIFIER) {
        env->set(node->left->name, val);
        // Update file-persistent variable if applicable
        auto fvIt = fileVars_.find(node->left->name);
        if (fvIt != fileVars_.end()) {
            fileVars_[node->left->name] = val;
            writeFileVar(node->left->name, val);
        }
    } else if (node->left->type == NodeType::MEMBER_EXPR) {
        ValuePtr obj = eval(node->left->object, env);
        if (obj->type == ValueType::OBJECT || obj->type == ValueType::HASHMAP) {
            obj->objectValue[node->left->memberName] = val;
        } else if (obj->type == ValueType::INSTANCE) {
            obj->properties[node->left->memberName] = val;
        }
    } else if (node->left->type == NodeType::INDEX_EXPR) {
        ValuePtr obj = eval(node->left->object, env);
        ValuePtr idx = eval(node->left->left, env);
        if (obj->type == ValueType::ARRAY) {
            size_t i = static_cast<size_t>(idx->toInt());
            if (i < obj->arrayValue.size()) {
                obj->arrayValue[i] = val;
            }
        } else if (obj->type == ValueType::OBJECT || obj->type == ValueType::HASHMAP) {
            obj->objectValue[idx->toString()] = val;
        }
    }
    
    return val;
}

ValuePtr Runtime::evalCompoundAssignment(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr current = eval(node->left, env);
    ValuePtr rhs = eval(node->right, env);
    ValuePtr result;
    
    if (node->op == "+=") {
        if (current->type == ValueType::STRING) {
            result = Value::makeString(current->stringValue + rhs->toString());
        } else {
            result = Value::makeFloat(current->toNumber() + rhs->toNumber());
        }
    } else if (node->op == "-=") {
        result = Value::makeFloat(current->toNumber() - rhs->toNumber());
    } else if (node->op == "*=") {
        result = Value::makeFloat(current->toNumber() * rhs->toNumber());
    } else if (node->op == "/=") {
        double d = rhs->toNumber();
        if (d == 0) throw std::runtime_error("Division by zero");
        result = Value::makeFloat(current->toNumber() / d);
    } else {
        result = current;
    }
    
    // Write back
    if (node->left->type == NodeType::IDENTIFIER) {
        env->set(node->left->name, result);
    } else if (node->left->type == NodeType::MEMBER_EXPR) {
        ValuePtr obj = eval(node->left->object, env);
        if (obj->type == ValueType::INSTANCE) obj->properties[node->left->memberName] = result;
        else obj->objectValue[node->left->memberName] = result;
    }
    
    return result;
}

ValuePtr Runtime::evalIf(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr cond = eval(node->condition, env);
    if (cond->toBool()) {
        return eval(node->thenBranch, env);
    } else if (node->elseBranch) {
        return eval(node->elseBranch, env);
    }
    return Value::makeNone();
}

ValuePtr Runtime::evalWhile(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr result = Value::makeNone();
    int iterations = 0;
    while (eval(node->condition, env)->toBool()) {
        if (++iterations > sandbox_.maxIterations()) {
            throw std::runtime_error("Infinite loop detected (exceeded " + std::to_string(sandbox_.maxIterations()) + " iterations)");
        }
        try {
            result = eval(node->body, env);
        } catch (BreakSignal&) { break; }
        catch (ContinueSignal&) { continue; }
    }
    return result;
}

ValuePtr Runtime::evalFor(ASTNodePtr node, std::shared_ptr<Environment> env) {
    auto forEnv = env->createChild();
    if (node->init) eval(node->init, forEnv);
    
    ValuePtr result = Value::makeNone();
    int iterations = 0;
    while (!node->condition || eval(node->condition, forEnv)->toBool()) {
        if (++iterations > sandbox_.maxIterations()) {
            throw std::runtime_error("Infinite loop detected");
        }
        try {
            result = eval(node->body, forEnv);
        } catch (BreakSignal&) { break; }
        catch (ContinueSignal&) {}
        if (node->update) eval(node->update, forEnv);
    }
    return result;
}

ValuePtr Runtime::evalForEach(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr iterable = eval(node->condition, env);
    ValuePtr result = Value::makeNone();
    auto forEnv = env->createChild();
    
    if (iterable->type == ValueType::ARRAY) {
        for (auto& item : iterable->arrayValue) {
            forEnv->define(node->name, item);
            try {
                result = eval(node->body, forEnv);
            } catch (BreakSignal&) { break; }
            catch (ContinueSignal&) { continue; }
        }
    } else if (iterable->type == ValueType::OBJECT || iterable->type == ValueType::HASHMAP) {
        for (auto& [key, val] : iterable->objectValue) {
            forEnv->define(node->name, Value::makeString(key));
            try {
                result = eval(node->body, forEnv);
            } catch (BreakSignal&) { break; }
            catch (ContinueSignal&) { continue; }
        }
    }
    return result;
}

ValuePtr Runtime::evalSwitch(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr switchVal = eval(node->condition, env);
    bool matched = false;
    
    for (auto& caseNode : node->children) {
        if (!matched && !caseNode->isDefault) {
            ValuePtr caseVal = eval(caseNode->condition, env);
            if (switchVal->toString() == caseVal->toString()) {
                matched = true;
            }
        }
        if (matched || caseNode->isDefault) {
            matched = true;
            for (auto& stmt : caseNode->children) {
                try {
                    eval(stmt, env);
                } catch (BreakSignal&) { return Value::makeNone(); }
            }
        }
    }
    return Value::makeNone();
}

ValuePtr Runtime::evalTryCatch(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr result = Value::makeNone();
    try {
        result = eval(node->body, env);
    } catch (const std::exception& e) {
        // Notify debugger of caught exception
        if (debugger_ && debugger_->isActive()) {
            debugger_->onException(e.what(), node->token.filename, node->token.line, true);
        }
        if (node->elseBranch) {
            auto catchEnv = env->createChild();
            if (!node->catchVar.empty()) {
                catchEnv->define(node->catchVar, Value::makeString(e.what()));
            }
            eval(node->elseBranch, catchEnv);
        }
    }
    if (node->finallyBlock) {
        eval(node->finallyBlock, env);
    }
    return result;
}

ValuePtr Runtime::evalFuncDecl(ASTNodePtr node, std::shared_ptr<Environment> env) {
    auto func = Value::makeFunction(node->name, node->params, node->body, env);
    env->define(node->name, func);
    return func;
}

ValuePtr Runtime::evalClassDecl(ASTNodePtr node, std::shared_ptr<Environment> env) {
    auto classDef = std::make_shared<ClassDef>();
    classDef->name = node->name;
    classDef->parentName = node->parentClass;
    classDef->constructorNode = node->constructorNode;
    
    // Resolve parent class
    if (!node->parentClass.empty()) {
        ValuePtr parentVal = env->get(node->parentClass);
        if (parentVal && parentVal->type == ValueType::CLASS) {
            classDef->parent = parentVal->classDef;
            // Inherit methods from parent
            for (auto& [name, method] : classDef->parent->methods) {
                classDef->methods[name] = method;
            }
        }
    }
    
    // Register methods
    for (auto& method : node->methods) {
        classDef->methods[method->name] = method;
        classDef->methodAccess[method->name] = method->accessModifier;
    }
    
    auto classVal = Value::makeClass(classDef);
    env->define(node->name, classVal);
    return classVal;
}

ValuePtr Runtime::evalNewExpr(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr classVal = env->get(node->name);
    if (!classVal || classVal->type != ValueType::CLASS) {
        throw std::runtime_error("'" + node->name + "' is not a class");
    }
    
    auto instance = Value::makeInstance(node->name, classVal->classDef);
    
    // Evaluate constructor arguments
    std::vector<ValuePtr> args;
    for (auto& arg : node->arguments) {
        args.push_back(eval(arg, env));
    }
    
    // Call constructor if defined
    if (classVal->classDef->constructorNode) {
        auto ctorEnv = env->createChild();
        ctorEnv->define("this", instance);
        
        // Set up super if class has a parent
        if (classVal->classDef->parent && classVal->classDef->parent->constructorNode) {
            auto parentCtor = classVal->classDef->parent->constructorNode;
            auto superObj = Value::makeObject();
            auto thisRef = instance;
            auto parentCtorRef = parentCtor;
            auto envRef = env;
            auto rtPtr = this;
            superObj->objectValue["constructor"] = Value::makeNativeFunction("super.constructor",
                [rtPtr, thisRef, parentCtorRef, envRef](std::vector<ValuePtr> superArgs) -> ValuePtr {
                    auto superEnv = envRef->createChild();
                    superEnv->define("this", thisRef);
                    for (size_t i = 0; i < parentCtorRef->params.size(); i++) {
                        superEnv->define(parentCtorRef->params[i], 
                            i < superArgs.size() ? superArgs[i] : Value::makeNull());
                    }
                    try {
                        rtPtr->eval(parentCtorRef->body, superEnv);
                    } catch (ReturnSignal&) {}
                    return Value::makeNone();
                });
            ctorEnv->define("super", superObj);
        }
        
        auto& ctor = classVal->classDef->constructorNode;
        for (size_t i = 0; i < ctor->params.size(); i++) {
            ctorEnv->define(ctor->params[i], i < args.size() ? args[i] : Value::makeNull());
        }
        
        try {
            eval(ctor->body, ctorEnv);
        } catch (ReturnSignal&) {}
    }
    
    return instance;
}

ValuePtr Runtime::evalCallExpr(ASTNodePtr node, std::shared_ptr<Environment> env) {
    // Evaluate arguments, handling spread
    std::vector<ValuePtr> args;
    for (auto& arg : node->arguments) {
        if (arg->type == NodeType::SPREAD_EXPR) {
            ValuePtr spreadVal = eval(arg->left, env);
            if (spreadVal->type == ValueType::ARRAY) {
                for (auto& elem : spreadVal->arrayValue) {
                    args.push_back(elem);
                }
            } else {
                throw std::runtime_error("Spread operator requires an array value");
            }
        } else {
            args.push_back(eval(arg, env));
        }
    }
    
    // Handle method calls: obj.method(args)
    if (node->left->type == NodeType::MEMBER_EXPR || node->left->type == NodeType::OPTIONAL_MEMBER_EXPR) {
        ValuePtr obj = eval(node->left->object, env);
        if (node->left->type == NodeType::OPTIONAL_MEMBER_EXPR && 
            (obj->type == ValueType::NULL_VALUE || obj->type == ValueType::NONE)) {
            return Value::makeNull();
        }
        std::string methodName = node->left->memberName;
        return callMethod(obj, methodName, args, env);
    }
    
    // Regular function call
    ValuePtr func = eval(node->left, env);
    return callFunction(func, args, env);
}

ValuePtr Runtime::evalMemberExpr(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr obj = eval(node->object, env);
    const std::string& member = node->memberName;
    
    if (obj->type == ValueType::INSTANCE) {
        auto it = obj->properties.find(member);
        if (it != obj->properties.end()) return it->second;
        
        // Check class methods - return a bound method
        if (obj->instanceClass && obj->instanceClass->methods.count(member)) {
            auto method = obj->instanceClass->methods[member];
            auto boundFunc = Value::makeFunction(member, method->params, method->body, env);
            return boundFunc;
        }
    }
    
    if (obj->type == ValueType::OBJECT || obj->type == ValueType::HASHMAP) {
        auto it = obj->objectValue.find(member);
        if (it != obj->objectValue.end()) return it->second;
    }
    
    if (obj->type == ValueType::STRING) {
        if (member == "length") return Value::makeInt(obj->stringValue.size());
    }
    
    if (obj->type == ValueType::ARRAY) {
        if (member == "length") return Value::makeInt(obj->arrayValue.size());
    }
    
    if (obj->type == ValueType::VARCODE) {
        if (member == "lines" || member == "length") return Value::makeInt(obj->codeStatements.size());
    }
    
    // Could be a module's property
    return Value::makeNone();
}

ValuePtr Runtime::evalIndexExpr(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr obj = eval(node->object, env);
    ValuePtr idx = eval(node->left, env);
    
    if (obj->type == ValueType::ARRAY) {
        int64_t i = idx->toInt();
        if (i < 0) i += obj->arrayValue.size();
        if (i >= 0 && i < (int64_t)obj->arrayValue.size()) {
            return obj->arrayValue[i];
        }
        return Value::makeNull();
    }
    
    if (obj->type == ValueType::OBJECT || obj->type == ValueType::HASHMAP) {
        auto it = obj->objectValue.find(idx->toString());
        if (it != obj->objectValue.end()) return it->second;
        return Value::makeNull();
    }
    
    if (obj->type == ValueType::STRING) {
        int64_t i = idx->toInt();
        if (i >= 0 && i < (int64_t)obj->stringValue.size()) {
            return Value::makeString(std::string(1, obj->stringValue[i]));
        }
        return Value::makeNull();
    }
    
    if (obj->type == ValueType::VARCODE) {
        int64_t i = idx->toInt();
        if (i < 0) i += obj->codeStatements.size();
        if (i >= 0 && i < (int64_t)obj->codeStatements.size()) {
            // Return a single-statement varcode
            auto singleVc = Value::makeVarcode({obj->codeStatements[i]}, obj->closure);
            return singleVc;
        }
        return Value::makeNull();
    }
    
    return Value::makeNull();
}

ValuePtr Runtime::evalBinaryExpr(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr left = eval(node->left, env);
    
    // Short circuit for logical ops
    if (node->op == "&&") {
        if (!left->toBool()) return Value::makeBool(false);
        return Value::makeBool(eval(node->right, env)->toBool());
    }
    if (node->op == "||") {
        if (left->toBool()) return left;
        return eval(node->right, env);
    }
    
    ValuePtr right = eval(node->right, env);
    
    // String concatenation
    if (node->op == "+" && (left->type == ValueType::STRING || right->type == ValueType::STRING)) {
        return Value::makeString(left->toString() + right->toString());
    }
    
    // Arithmetic
    if (node->op == "+") {
        if (left->type == ValueType::INTEGER && right->type == ValueType::INTEGER)
            return Value::makeInt(left->intValue + right->intValue);
        return Value::makeFloat(left->toNumber() + right->toNumber());
    }
    if (node->op == "-") {
        if (left->type == ValueType::INTEGER && right->type == ValueType::INTEGER)
            return Value::makeInt(left->intValue - right->intValue);
        return Value::makeFloat(left->toNumber() - right->toNumber());
    }
    if (node->op == "*") {
        if (left->type == ValueType::INTEGER && right->type == ValueType::INTEGER)
            return Value::makeInt(left->intValue * right->intValue);
        return Value::makeFloat(left->toNumber() * right->toNumber());
    }
    if (node->op == "/") {
        double d = right->toNumber();
        if (d == 0) throw std::runtime_error("Division by zero");
        return Value::makeFloat(left->toNumber() / d);
    }
    if (node->op == "%") {
        int64_t d = right->toInt();
        if (d == 0) throw std::runtime_error("Modulo by zero");
        return Value::makeInt(left->toInt() % d);
    }
    if (node->op == "**") {
        return Value::makeFloat(std::pow(left->toNumber(), right->toNumber()));
    }
    
    // Comparison
    if (node->op == "==" || node->op == "!=") {
        bool equal;
        if (left->type == right->type) {
            switch (left->type) {
                case ValueType::INTEGER: equal = left->intValue == right->intValue; break;
                case ValueType::FLOAT: equal = left->floatValue == right->floatValue; break;
                case ValueType::BOOLEAN: equal = left->boolValue == right->boolValue; break;
                case ValueType::NULL_VALUE:
                case ValueType::NONE: equal = true; break;
                default: {
                    std::string ls = left->toString();
                    std::string rs = right->toString();
                    equal = (ls == rs);
                    break;
                }
            }
        } else if ((left->type == ValueType::INTEGER || left->type == ValueType::FLOAT) &&
                   (right->type == ValueType::INTEGER || right->type == ValueType::FLOAT)) {
            equal = left->toNumber() == right->toNumber();
        } else {
            std::string ls = left->toString();
            std::string rs = right->toString();
            equal = (ls == rs);
        }
        return Value::makeBool(node->op == "==" ? equal : !equal);
    }
    if (node->op == "<") return Value::makeBool(left->toNumber() < right->toNumber());
    if (node->op == ">") return Value::makeBool(left->toNumber() > right->toNumber());
    if (node->op == "<=") return Value::makeBool(left->toNumber() <= right->toNumber());
    if (node->op == ">=") return Value::makeBool(left->toNumber() >= right->toNumber());
    
    // Bitwise
    if (node->op == "&") return Value::makeInt(left->toInt() & right->toInt());
    if (node->op == "|") return Value::makeInt(left->toInt() | right->toInt());
    if (node->op == "^") return Value::makeInt(left->toInt() ^ right->toInt());
    if (node->op == "<<") return Value::makeInt(left->toInt() << right->toInt());
    if (node->op == ">>") return Value::makeInt(left->toInt() >> right->toInt());
    
    throw std::runtime_error("Unknown operator: " + node->op);
}

ValuePtr Runtime::evalUnaryExpr(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr operand = eval(node->left, env);
    
    if (node->op == "-") return Value::makeFloat(-operand->toNumber());
    if (node->op == "!" || node->op == "not") return Value::makeBool(!operand->toBool());
    if (node->op == "~") return Value::makeInt(~operand->toInt());
    if (node->op == "++" || node->op == "++_post") {
        ValuePtr newVal = Value::makeFloat(operand->toNumber() + 1);
        if (node->left->type == NodeType::IDENTIFIER) {
            env->set(node->left->name, newVal);
        }
        return node->op == "++" ? newVal : operand;
    }
    if (node->op == "--" || node->op == "--_post") {
        ValuePtr newVal = Value::makeFloat(operand->toNumber() - 1);
        if (node->left->type == NodeType::IDENTIFIER) {
            env->set(node->left->name, newVal);
        }
        return node->op == "--" ? newVal : operand;
    }
    
    return operand;
}

ValuePtr Runtime::evalImport(ASTNodePtr node, std::shared_ptr<Environment> env) {
    if (node->type == NodeType::IMPORT_COMMUNITY) {
        // Community module: import @author:modulename [-as alias]
        ValuePtr module = modules_.loadCommunityModule(node->author, node->moduleName, env);
        if (module) {
            std::string name = node->alias.empty() ? node->moduleName : node->alias;
            env->define(name, module);
            // Also spread members into scope for direct access
            if (node->alias.empty() && module->type == ValueType::OBJECT) {
                std::string srcName = "@" + node->author + ":" + node->moduleName;
                for (const auto& [memberName, memberVal] : module->objectValue) {
                    if (memberName == "__meta__") continue;
                    auto it = importedNames_.find(memberName);
                    if (it != importedNames_.end() && it->second != srcName) {
                        throw std::runtime_error("Import conflict: '" + memberName +
                            "' is exported by both '" + it->second + "' and '" + srcName + "'");
                    }
                    importedNames_[memberName] = srcName;
                    env->define(memberName, memberVal);
                }
            }
        }
    } else if (node->type == NodeType::IMPORT_FILE) {
        // Import a .vs file
        std::string path = node->filePath;
        // Resolve relative to current file
        if (!std::filesystem::path(path).is_absolute()) {
            std::string dir = std::filesystem::path(node->token.filename).parent_path().string();
            path = dir.empty() ? path : dir + "/" + path;
        }
        
        Runtime importRuntime;
        importRuntime.executeFile(path);
        
        // Copy globals from imported runtime
        auto names = importRuntime.globalEnv()->getNames();
        for (const auto& name : names) {
            ValuePtr val = importRuntime.globalEnv()->get(name);
            if (val) env->define(name, val);
        }
    } else {
        // Import module: import moduleName [-as alias]
        ValuePtr module = modules_.loadModule(node->moduleName, env);
        if (module) {
            std::string name = node->alias.empty() ? node->moduleName : node->alias;
            env->define(name, module);
            // When no alias: also spread all exported members into calling scope
            if (node->alias.empty() && module->type == ValueType::OBJECT) {
                for (const auto& [memberName, memberVal] : module->objectValue) {
                    if (memberName == "__meta__") continue;
                    auto it = importedNames_.find(memberName);
                    if (it != importedNames_.end() && it->second != node->moduleName) {
                        throw std::runtime_error("Import conflict: '" + memberName +
                            "' is exported by both '" + it->second + "' and '" + node->moduleName + "'");
                    }
                    importedNames_[memberName] = node->moduleName;
                    env->define(memberName, memberVal);
                }
            }
        }
    }
    return Value::makeNone();
}

ValuePtr Runtime::evalInstance(ASTNodePtr node, std::shared_ptr<Environment> env) {
    instances_.createInstance(node->instanceName, [this, node, env]() {
        auto instanceEnv = env->createChild();
        try {
            eval(node->body, instanceEnv);
        } catch (const std::exception& e) {
            std::cerr << "[Instance " << node->instanceName << " error]: " << e.what() << std::endl;
        }
    });
    return Value::makeNone();
}

ValuePtr Runtime::evalRuntimeFunc(ASTNodePtr node, std::shared_ptr<Environment> env) {
    runtimeFunctions_[node->name] = node;
    auto func = Value::makeFunction(node->name, node->params, node->body, env);
    env->define(node->name, func);
    return func;
}

ValuePtr Runtime::evalModify(ASTNodePtr node, std::shared_ptr<Environment> env) {
    if (settings_["functions"] != "mutable") {
        throw std::runtime_error("Cannot modify functions: functions are not mutable. Set functions=mutable in settings.");
    }
    
    const std::string& action = node->modifyAction.empty() ? std::string("replace") : node->modifyAction;
    int idx = node->modifyIndex;
    
    // Find the function body to modify
    ASTNodePtr funcBody = nullptr;
    std::vector<std::string> funcParams;
    
    auto it = runtimeFunctions_.find(node->targetName);
    if (it != runtimeFunctions_.end()) {
        funcBody = it->second->body;
        funcParams = it->second->params;
    } else {
        ValuePtr existing = env->get(node->targetName);
        if (existing && existing->type == ValueType::FUNCTION) {
            funcBody = existing->funcBody;
            funcParams = existing->params;
        } else {
            throw std::runtime_error("Cannot modify: '" + node->targetName + "' is not a function");
        }
    }
    
    if (action == "add") {
        // Append new statements to function body
        for (auto& child : node->body->children) {
            funcBody->children.push_back(child);
        }
    } else if (action == "delete") {
        if (idx < 0 || idx >= static_cast<int>(funcBody->children.size())) {
            throw std::runtime_error("modify delete: index " + std::to_string(idx) + " out of range (function has " + std::to_string(funcBody->children.size()) + " statements)");
        }
        funcBody->children.erase(funcBody->children.begin() + idx);
    } else if (action == "insert") {
        if (idx < 0 || idx > static_cast<int>(funcBody->children.size())) {
            throw std::runtime_error("modify insert: index " + std::to_string(idx) + " out of range");
        }
        for (size_t i = 0; i < node->body->children.size(); i++) {
            funcBody->children.insert(funcBody->children.begin() + idx + static_cast<int>(i), node->body->children[i]);
        }
    } else {
        // "replace" — replace whole body or specific line
        if (idx >= 0) {
            if (idx >= static_cast<int>(funcBody->children.size())) {
                throw std::runtime_error("modify replace: index " + std::to_string(idx) + " out of range");
            }
            // Replace specific statements at index with new body children
            funcBody->children.erase(funcBody->children.begin() + idx);
            for (size_t i = 0; i < node->body->children.size(); i++) {
                funcBody->children.insert(funcBody->children.begin() + idx + static_cast<int>(i), node->body->children[i]);
            }
        } else {
            // Full replace (original behavior)
            funcBody->children = node->body->children;
        }
    }
    
    // Update the function value in environment
    auto func = Value::makeFunction(node->targetName, funcParams, funcBody, env);
    env->set(node->targetName, func);
    if (it != runtimeFunctions_.end()) {
        it->second->body = funcBody;
    }
    
    return Value::makeNone();
}

ValuePtr Runtime::evalDelete(ASTNodePtr node, std::shared_ptr<Environment> env) {
    if (node->isForever) {
        env->remove(node->targetName);
        runtimeFunctions_.erase(node->targetName);
        deletedFunctions_.insert(node->targetName);
    } else {
        // Runtime delete: just remove from current scope
        env->remove(node->targetName);
    }
    return Value::makeNone();
}

ValuePtr Runtime::evalEnumDecl(ASTNodePtr node, std::shared_ptr<Environment> env) {
    auto enumObj = Value::makeObject();
    for (auto& [memberName, valNode] : node->objectPairs) {
        auto val = eval(valNode, env);
        enumObj->objectValue[memberName] = val;
    }
    env->defineConst(node->name, enumObj);
    return Value::makeNone();
}

ValuePtr Runtime::evalModuleDecl(ASTNodePtr node, std::shared_ptr<Environment> env) {
    // module myModule { var x = 1; func greet() { ... } }
    // Creates an object with all definitions as properties
    auto moduleObj = Value::makeObject();
    auto moduleEnv = env->createChild();
    
    for (auto& child : node->children) {
        if (child->type == NodeType::FUNCTION_DECLARATION) {
            // Define function in module env and add to module object
            auto funcVal = evalFuncDecl(child, moduleEnv);
            moduleObj->objectValue[child->name] = moduleEnv->get(child->name);
        } else if (child->type == NodeType::VAR_DECLARATION || child->type == NodeType::CONST_DECLARATION) {
            eval(child, moduleEnv);
            moduleObj->objectValue[child->name] = moduleEnv->get(child->name);
        } else if (child->type == NodeType::CLASS_DECLARATION) {
            eval(child, moduleEnv);
            moduleObj->objectValue[child->name] = moduleEnv->get(child->name);
        } else if (child->type == NodeType::ENUM_DECLARATION) {
            eval(child, moduleEnv);
            moduleObj->objectValue[child->name] = moduleEnv->get(child->name);
        } else if (child->type == NodeType::MODULE_DECLARATION) {
            // Nested module
            auto nested = evalModuleDecl(child, moduleEnv);
            moduleObj->objectValue[child->name] = moduleEnv->get(child->name);
        } else {
            eval(child, moduleEnv);
        }
    }
    
    env->define(node->name, moduleObj);
    return moduleObj;
}

ValuePtr Runtime::evalVarcodeDecl(ASTNodePtr node, std::shared_ptr<Environment> env) {
    // Collect statements from the block
    std::vector<ASTNodePtr> statements;
    if (node->body && !node->body->children.empty()) {
        statements = node->body->children;
    }
    auto vc = Value::makeVarcode(statements, env);
    if (node->boolValue) {
        env->defineConst(node->name, vc);
    } else {
        env->define(node->name, vc);
    }
    return vc;
}

ValuePtr Runtime::evalFileVarDecl(ASTNodePtr node, std::shared_ptr<Environment> env) {
    // :var name = value — file-persistent variable
    ValuePtr val = node->left ? eval(node->left, env) : Value::makeNone();
    
    // Check if already loaded from file
    auto it = fileVars_.find(node->name);
    if (it != fileVars_.end()) {
        // Already exists — return the stored value, don't overwrite
        env->define(node->name, it->second);
        return it->second;
    }
    
    // Store in memory and environment
    fileVars_[node->name] = val;
    env->define(node->name, val);
    
    // Write to file
    writeFileVar(node->name, val);
    
    return val;
}

void Runtime::writeFileVar(const std::string& name, ValuePtr val) {
    std::string path = settings_["__scriptPath__"];
    if (path.empty()) return;
    
    std::ifstream inFile(path);
    if (!inFile.is_open()) return;
    
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(inFile, line)) {
        lines.push_back(line);
    }
    inFile.close();
    
    // Find the :var declaration line and update the value
    std::string searchPattern = ":var " + name;
    for (size_t i = 0; i < lines.size(); i++) {
        size_t pos = lines[i].find(searchPattern);
        if (pos != std::string::npos) {
            lines[i] = ":var " + name + " = " + val->toString();
            break;
        }
    }
    
    // Write back
    std::ofstream outFile(path);
    if (!outFile.is_open()) return;
    for (size_t i = 0; i < lines.size(); i++) {
        outFile << lines[i];
        if (i + 1 < lines.size()) outFile << "\n";
    }
    outFile.close();
}

ValuePtr Runtime::evalObjectLiteral(ASTNodePtr node, std::shared_ptr<Environment> env) {
    auto obj = Value::makeObject();
    for (auto& [key, valNode] : node->objectPairs) {
        obj->objectValue[key] = eval(valNode, env);
    }
    return obj;
}

ValuePtr Runtime::evalArrayLiteral(ASTNodePtr node, std::shared_ptr<Environment> env) {
    auto arr = Value::makeArray();
    for (auto& child : node->children) {
        if (child->type == NodeType::SPREAD_EXPR) {
            ValuePtr spreadVal = eval(child->left, env);
            if (spreadVal->type == ValueType::ARRAY) {
                for (auto& elem : spreadVal->arrayValue) {
                    arr->arrayValue.push_back(elem);
                }
            } else {
                throw std::runtime_error("Spread operator requires an array value");
            }
        } else {
            arr->arrayValue.push_back(eval(child, env));
        }
    }
    return arr;
}

ValuePtr Runtime::evalLambda(ASTNodePtr node, std::shared_ptr<Environment> env) {
    return Value::makeFunction("<lambda>", node->params, node->body, env);
}

ValuePtr Runtime::evalTernary(ASTNodePtr node, std::shared_ptr<Environment> env) {
    if (eval(node->condition, env)->toBool()) {
        return eval(node->thenBranch->left, env);
    }
    return eval(node->elseBranch->left, env);
}

ValuePtr Runtime::evalNullCoalesce(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr left = eval(node->left, env);
    if (left->type != ValueType::NULL_VALUE && left->type != ValueType::NONE) {
        return left;
    }
    return eval(node->right, env);
}

ValuePtr Runtime::evalPipeExpr(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr left = eval(node->left, env);
    ValuePtr right = eval(node->right, env);
    return callFunction(right, {left}, env);
}

ValuePtr Runtime::evalOptionalMemberExpr(ASTNodePtr node, std::shared_ptr<Environment> env) {
    ValuePtr obj = eval(node->object, env);
    if (obj->type == ValueType::NULL_VALUE || obj->type == ValueType::NONE) {
        return Value::makeNull();
    }
    // Delegate to normal member access logic
    return evalMemberExpr(node, env);
}

ValuePtr Runtime::evalSettings(ASTNodePtr node, std::shared_ptr<Environment> env) {
    for (auto& [key, val] : node->settings) {
        settings_[key] = val;
        // Handle inline permissions in settings block
        if (key == "permissions" || key == "Permissions") {
            std::istringstream iss(val);
            std::string perm;
            while (iss >> perm) {
                if (perm != "allow" && perm != "deny") {
                    permissions_.grant(perm);
                }
            }
        }
        // Handle allowed ports
        if (key == "allowedports" || key == "allowedPorts" || key == "AllowedPorts") {
            permissions_.setAllowedPorts(val);
        }
        // Handle module-specific settings (format: module.setting=value)
        auto dot = key.find('.');
        if (dot != std::string::npos) {
            std::string mod = key.substr(0, dot);
            std::string setting = key.substr(dot + 1);
            permissions_.setModuleSetting(mod, setting, val);
        }
    }
    // Also apply global permissions from settings
    applyPermissionsFromSettings();
    return Value::makeNone();
}

ValuePtr Runtime::evalPermissions(ASTNodePtr node, std::shared_ptr<Environment> env) {
    std::string spec = node->stringValue;
    // Parse "* allow" or specific permissions
    if (spec.find("*") != std::string::npos && spec.find("allow") != std::string::npos) {
        permissions_.grantAll();
    } else if (spec.find("*") != std::string::npos && spec.find("deny") != std::string::npos) {
        permissions_.denyAll();
    } else {
        // Parse individual permissions with allow/deny support
        // Supports: "allow file.read; deny net.raw; allow crypto"
        // Also supports simple list: "file net crypto"
        std::istringstream iss(spec);
        std::string token;
        std::string action = "allow"; // default action
        while (iss >> token) {
            // Trim semicolons
            while (!token.empty() && token.back() == ';') token.pop_back();
            if (token.empty()) continue;
            if (token == "allow") { action = "allow"; continue; }
            if (token == "deny") { action = "deny"; continue; }
            if (action == "deny") {
                permissions_.revoke(token);
            } else {
                permissions_.grant(token);
            }
            action = "allow"; // reset to default after each permission
        }
    }
    return Value::makeNone();
}

ValuePtr Runtime::callFunction(ValuePtr func, const std::vector<ValuePtr>& args, std::shared_ptr<Environment> env) {
    if (!func) throw std::runtime_error("Attempt to call null value");
    
    if (func->type == ValueType::NATIVE_FUNCTION) {
        return func->nativeFunc(args);
    }
    
    if (func->type == ValueType::FUNCTION) {
        auto funcEnv = func->closure ? func->closure->createChild() : env->createChild();
        for (size_t i = 0; i < func->params.size(); i++) {
            funcEnv->define(func->params[i], i < args.size() ? args[i] : Value::makeNull());
        }
        // Debug: push/pop stack frame
        if (debugger_ && debugger_->isActive() && func->funcBody) {
            debugger_->pushFrame(func->funcName.empty() ? "<anonymous>" : func->funcName,
                                func->funcBody->token.filename,
                                func->funcBody->token.line,
                                func->funcBody->token.column, funcEnv);
        }
        try {
            auto result = eval(func->funcBody, funcEnv);
            if (debugger_ && debugger_->isActive()) debugger_->popFrame();
            return result;
        } catch (ReturnSignal& ret) {
            if (debugger_ && debugger_->isActive()) debugger_->popFrame();
            return ret.value;
        } catch (...) {
            if (debugger_ && debugger_->isActive()) debugger_->popFrame();
            throw;
        }
    }
    
    if (func->type == ValueType::VARCODE) {
        // Execute all statements in the varcode
        auto vcEnv = func->closure ? func->closure->createChild() : env->createChild();
        ValuePtr result = Value::makeNone();
        for (auto& stmt : func->codeStatements) {
            result = eval(stmt, vcEnv);
        }
        return result;
    }
    
    throw std::runtime_error("'" + func->toString() + "' is not a function");
}

ValuePtr Runtime::callMethod(ValuePtr obj, const std::string& methodName,
                              const std::vector<ValuePtr>& args, std::shared_ptr<Environment> env) {
    // Instance method
    if (obj->type == ValueType::INSTANCE) {
        if (obj->instanceClass && obj->instanceClass->methods.count(methodName)) {
            auto& method = obj->instanceClass->methods[methodName];
            auto methodEnv = env->createChild();
            methodEnv->define("this", obj);
            for (size_t i = 0; i < method->params.size(); i++) {
                methodEnv->define(method->params[i], i < args.size() ? args[i] : Value::makeNull());
            }
            try {
                return eval(method->body, methodEnv);
            } catch (ReturnSignal& ret) {
                return ret.value;
            }
        }
    }
    
    // Object/HashMap method or module method
    if (obj->type == ValueType::OBJECT || obj->type == ValueType::HASHMAP) {
        auto it = obj->objectValue.find(methodName);
        if (it != obj->objectValue.end()) {
            if (it->second->type == ValueType::FUNCTION) {
                // Bind 'this' to the object for user-defined functions
                auto funcEnv = it->second->closure ? it->second->closure->createChild() : env->createChild();
                funcEnv->define("this", obj);
                for (size_t i = 0; i < it->second->params.size(); i++) {
                    funcEnv->define(it->second->params[i], i < args.size() ? args[i] : Value::makeNull());
                }
                try {
                    return eval(it->second->funcBody, funcEnv);
                } catch (ReturnSignal& ret) {
                    return ret.value;
                }
            }
            return callFunction(it->second, args, env);
        }
    }
    
    // String methods
    if (obj->type == ValueType::STRING) {
        if (methodName == "toUpperCase" || methodName == "upper") {
            std::string s = obj->stringValue;
            std::transform(s.begin(), s.end(), s.begin(), ::toupper);
            return Value::makeString(s);
        }
        if (methodName == "toLowerCase" || methodName == "lower") {
            std::string s = obj->stringValue;
            std::transform(s.begin(), s.end(), s.begin(), ::tolower);
            return Value::makeString(s);
        }
        if (methodName == "length" || methodName == "len") {
            return Value::makeInt(obj->stringValue.size());
        }
        if (methodName == "substring" || methodName == "substr") {
            int start = args.size() > 0 ? (int)args[0]->toInt() : 0;
            int len = args.size() > 1 ? (int)args[1]->toInt() : (int)obj->stringValue.size();
            return Value::makeString(obj->stringValue.substr(start, len));
        }
        if (methodName == "indexOf" || methodName == "find") {
            std::string search = args.size() > 0 ? args[0]->toString() : "";
            auto pos = obj->stringValue.find(search);
            return Value::makeInt(pos != std::string::npos ? (int64_t)pos : -1);
        }
        if (methodName == "split") {
            std::string delim = args.size() > 0 ? args[0]->toString() : " ";
            auto arr = Value::makeArray();
            std::string s = obj->stringValue;
            size_t pos = 0;
            while ((pos = s.find(delim)) != std::string::npos) {
                arr->arrayValue.push_back(Value::makeString(s.substr(0, pos)));
                s.erase(0, pos + delim.length());
            }
            arr->arrayValue.push_back(Value::makeString(s));
            return arr;
        }
        if (methodName == "replace") {
            std::string from = args.size() > 0 ? args[0]->toString() : "";
            std::string to = args.size() > 1 ? args[1]->toString() : "";
            std::string result = obj->stringValue;
            size_t pos = result.find(from);
            if (pos != std::string::npos) {
                result.replace(pos, from.length(), to);
            }
            return Value::makeString(result);
        }
        if (methodName == "trim") {
            std::string s = obj->stringValue;
            s.erase(0, s.find_first_not_of(" \t\r\n"));
            s.erase(s.find_last_not_of(" \t\r\n") + 1);
            return Value::makeString(s);
        }
        if (methodName == "startsWith") {
            std::string prefix = args.size() > 0 ? args[0]->toString() : "";
            return Value::makeBool(obj->stringValue.substr(0, prefix.size()) == prefix);
        }
        if (methodName == "endsWith") {
            std::string suffix = args.size() > 0 ? args[0]->toString() : "";
            if (suffix.size() > obj->stringValue.size()) return Value::makeBool(false);
            return Value::makeBool(obj->stringValue.compare(obj->stringValue.size() - suffix.size(), suffix.size(), suffix) == 0);
        }
        if (methodName == "contains" || methodName == "includes") {
            std::string search = args.size() > 0 ? args[0]->toString() : "";
            return Value::makeBool(obj->stringValue.find(search) != std::string::npos);
        }
        if (methodName == "repeat") {
            int count = args.size() > 0 ? (int)args[0]->toInt() : 1;
            std::string result;
            for (int i = 0; i < count; i++) result += obj->stringValue;
            return Value::makeString(result);
        }
        if (methodName == "charAt") {
            int idx = args.size() > 0 ? (int)args[0]->toInt() : 0;
            if (idx >= 0 && idx < (int)obj->stringValue.size())
                return Value::makeString(std::string(1, obj->stringValue[idx]));
            return Value::makeString("");
        }
        if (methodName == "reverse") {
            std::string s = obj->stringValue;
            std::reverse(s.begin(), s.end());
            return Value::makeString(s);
        }
    }
    
    // Array methods
    if (obj->type == ValueType::ARRAY) {
        if (methodName == "push" || methodName == "append") {
            for (auto& a : args) obj->arrayValue.push_back(a);
            return Value::makeInt(obj->arrayValue.size());
        }
        if (methodName == "pop") {
            if (obj->arrayValue.empty()) return Value::makeNull();
            auto val = obj->arrayValue.back();
            obj->arrayValue.pop_back();
            return val;
        }
        if (methodName == "shift") {
            if (obj->arrayValue.empty()) return Value::makeNull();
            auto val = obj->arrayValue.front();
            obj->arrayValue.erase(obj->arrayValue.begin());
            return val;
        }
        if (methodName == "unshift") {
            for (int i = (int)args.size() - 1; i >= 0; i--) {
                obj->arrayValue.insert(obj->arrayValue.begin(), args[i]);
            }
            return Value::makeInt(obj->arrayValue.size());
        }
        if (methodName == "length" || methodName == "len" || methodName == "size") {
            return Value::makeInt(obj->arrayValue.size());
        }
        if (methodName == "indexOf" || methodName == "find") {
            std::string search = args.size() > 0 ? args[0]->toString() : "";
            for (size_t i = 0; i < obj->arrayValue.size(); i++) {
                if (obj->arrayValue[i]->toString() == search) return Value::makeInt(i);
            }
            return Value::makeInt(-1);
        }
        if (methodName == "contains" || methodName == "includes") {
            std::string search = args.size() > 0 ? args[0]->toString() : "";
            for (auto& item : obj->arrayValue) {
                if (item->toString() == search) return Value::makeBool(true);
            }
            return Value::makeBool(false);
        }
        if (methodName == "join") {
            std::string delim = args.size() > 0 ? args[0]->toString() : ",";
            std::string result;
            for (size_t i = 0; i < obj->arrayValue.size(); i++) {
                if (i > 0) result += delim;
                result += obj->arrayValue[i]->toString();
            }
            return Value::makeString(result);
        }
        if (methodName == "reverse") {
            std::reverse(obj->arrayValue.begin(), obj->arrayValue.end());
            return obj;
        }
        if (methodName == "slice") {
            int start = args.size() > 0 ? (int)args[0]->toInt() : 0;
            int end = args.size() > 1 ? (int)args[1]->toInt() : (int)obj->arrayValue.size();
            if (start < 0) start += obj->arrayValue.size();
            if (end < 0) end += obj->arrayValue.size();
            auto arr = Value::makeArray();
            for (int i = start; i < end && i < (int)obj->arrayValue.size(); i++) {
                arr->arrayValue.push_back(obj->arrayValue[i]);
            }
            return arr;
        }
        if (methodName == "map") {
            if (args.empty()) throw std::runtime_error("map() requires a function argument");
            auto arr = Value::makeArray();
            for (auto& item : obj->arrayValue) {
                arr->arrayValue.push_back(callFunction(args[0], {item}, env));
            }
            return arr;
        }
        if (methodName == "filter") {
            if (args.empty()) throw std::runtime_error("filter() requires a function argument");
            auto arr = Value::makeArray();
            for (auto& item : obj->arrayValue) {
                if (callFunction(args[0], {item}, env)->toBool()) {
                    arr->arrayValue.push_back(item);
                }
            }
            return arr;
        }
        if (methodName == "reduce") {
            if (args.empty()) throw std::runtime_error("reduce() requires a function argument");
            ValuePtr acc = args.size() > 1 ? args[1] : (obj->arrayValue.empty() ? Value::makeNull() : obj->arrayValue[0]);
            size_t start = args.size() > 1 ? 0 : 1;
            for (size_t i = start; i < obj->arrayValue.size(); i++) {
                acc = callFunction(args[0], {acc, obj->arrayValue[i]}, env);
            }
            return acc;
        }
        if (methodName == "forEach") {
            if (args.empty()) throw std::runtime_error("forEach() requires a function argument");
            for (size_t i = 0; i < obj->arrayValue.size(); i++) {
                callFunction(args[0], {obj->arrayValue[i], Value::makeInt(i)}, env);
            }
            return Value::makeNone();
        }
        if (methodName == "sort") {
            std::sort(obj->arrayValue.begin(), obj->arrayValue.end(),
                      [](const ValuePtr& a, const ValuePtr& b) {
                          return a->toNumber() < b->toNumber();
                      });
            return obj;
        }
        if (methodName == "flat") {
            auto arr = Value::makeArray();
            for (auto& item : obj->arrayValue) {
                if (item->type == ValueType::ARRAY) {
                    for (auto& sub : item->arrayValue) arr->arrayValue.push_back(sub);
                } else {
                    arr->arrayValue.push_back(item);
                }
            }
            return arr;
        }
        if (methodName == "every") {
            if (args.empty()) return Value::makeBool(true);
            for (auto& item : obj->arrayValue) {
                if (!callFunction(args[0], {item}, env)->toBool()) return Value::makeBool(false);
            }
            return Value::makeBool(true);
        }
        if (methodName == "some") {
            if (args.empty()) return Value::makeBool(false);
            for (auto& item : obj->arrayValue) {
                if (callFunction(args[0], {item}, env)->toBool()) return Value::makeBool(true);
            }
            return Value::makeBool(false);
        }
        if (methodName == "clear") {
            obj->arrayValue.clear();
            return Value::makeNone();
        }
    }
    
    // Varcode methods
    if (obj->type == ValueType::VARCODE) {
        if (methodName == "exec" || methodName == "run") {
            auto vcEnv = obj->closure ? obj->closure->createChild() : env->createChild();
            ValuePtr result = Value::makeNone();
            for (auto& stmt : obj->codeStatements) {
                result = eval(stmt, vcEnv);
            }
            return result;
        }
        if (methodName == "lines" || methodName == "length" || methodName == "size") {
            return Value::makeInt(obj->codeStatements.size());
        }
    }
    
    // HashMap methods
    if (obj->type == ValueType::HASHMAP) {
        if (methodName == "set") {
            if (args.size() >= 2) obj->objectValue[args[0]->toString()] = args[1];
            return obj;
        }
        if (methodName == "get") {
            if (args.empty()) return Value::makeNull();
            auto it = obj->objectValue.find(args[0]->toString());
            return it != obj->objectValue.end() ? it->second : Value::makeNull();
        }
        if (methodName == "has") {
            if (args.empty()) return Value::makeBool(false);
            return Value::makeBool(obj->objectValue.count(args[0]->toString()) > 0);
        }
        if (methodName == "delete" || methodName == "remove") {
            if (!args.empty()) obj->objectValue.erase(args[0]->toString());
            return obj;
        }
        if (methodName == "keys") {
            auto arr = Value::makeArray();
            for (auto& [k, v] : obj->objectValue) arr->arrayValue.push_back(Value::makeString(k));
            return arr;
        }
        if (methodName == "values") {
            auto arr = Value::makeArray();
            for (auto& [k, v] : obj->objectValue) arr->arrayValue.push_back(v);
            return arr;
        }
        if (methodName == "size" || methodName == "length") {
            return Value::makeInt(obj->objectValue.size());
        }
        if (methodName == "clear") {
            obj->objectValue.clear();
            return obj;
        }
    }
    
    throw std::runtime_error("No method '" + methodName + "' on " + obj->toString());
}

void Runtime::registerBuiltins() {
    Builtins::registerAll(globalEnv_, this);
}

void Runtime::registerModuleBuiltins() {
    // Register module-related globals
    modules_.registerModules(globalEnv_);
}

} // namespace versscript
