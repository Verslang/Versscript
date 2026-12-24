#include "runtime.h"
#include <cctype>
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

// ── Control flow without C++ exceptions ─────────────────────────────
// return / break / continue set a per-thread flag that blocks, loops and
// calls check after each statement. (Throwing for every `return` was the
// interpreter's main bottleneck.) Thread-local because `instance` blocks
// run on their own threads with the same Runtime.
enum class Ctrl : uint8_t { None, Return, Break, Continue };
static thread_local Ctrl t_ctrl = Ctrl::None;
static thread_local ValuePtr t_ret;
static thread_local std::vector<CallFrame> t_stack;
static thread_local const Token* t_curTok = nullptr;   // statement being executed

const std::vector<CallFrame>& Runtime::callStack() const { return t_stack; }

static int decodeBinOp(const std::string& op);
static ValuePtr applyBinOp(int op, const ValuePtr& left, const ValuePtr& right, const std::string& opText);
static bool valuesEqual(const ValuePtr& left, const ValuePtr& right);

Runtime::Runtime() {
    globalEnv_ = std::make_shared<Environment>();
    modules_.setRuntime(this);
    registerBuiltins();
    registerModuleBuiltins();
    registerDebugBuiltins();
    // ARGV: script arguments (`verss file.vs -- a b`, or `verss module x a b`)
    {
        auto argvArr = Value::makeArray();
        if (const char* raw = std::getenv("VERS_ARGS")) {
            std::string all = raw;
            if (!all.empty()) {
                size_t st = 0;
                while (true) {
                    size_t e = all.find('\x1F', st);
                    argvArr->arrayValue.push_back(Value::makeString(all.substr(st, e == std::string::npos ? std::string::npos : e - st)));
                    if (e == std::string::npos) break;
                    st = e + 1;
                }
            }
        }
        globalEnv_->define("ARGV", argvArr);
    }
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

    // CLI overrides win over every config file (they were applied before the
    // hierarchy was loaded, so re-apply them now).
    for (auto& [key, val] : cliOverrides_) settings_[key] = val;
    if (commentMode.empty()) commentMode = getSetting("commentMode");

    Lexer lexer(source, filename);
    lexer.setCommentMode(commentMode.empty() ? "auto" : commentMode);
    auto tokens = lexer.tokenize();
    Parser parser(tokens, filename);
    auto ast = parser.parse();

    // Settings are optional: validate what was given, enforce defaults for the
    // rest and explain it with warnings.
    enforceSettings(ast, filename, lexer.autoCommentStyle(), lexer.autoCommentLine());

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
        bool deny = false;
        while (iss >> perm) {
            while (!perm.empty() && (perm.back() == ',' || perm.back() == ';')) perm.pop_back();
            if (perm.empty()) continue;
            if (perm == "allow") { deny = false; continue; }
            if (perm == "deny") { deny = true; continue; }
            if (deny) permissions_.revoke(perm); else permissions_.grant(perm);
            deny = false;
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

ValuePtr Runtime::eval(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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
            t_ret = val;
            t_ctrl = Ctrl::Return;
            return val;
        }
        
        case NodeType::BREAK_STATEMENT:
            t_ctrl = Ctrl::Break;
            return Value::makeNone();
        
        case NodeType::CONTINUE_STATEMENT:
            t_ctrl = Ctrl::Continue;
            return Value::makeNone();
        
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
            // Values are immutable, so a literal's Value is built once and shared.
            if (!node->cachedValue) {
                double val = node->numberValue;
                if (val == std::floor(val) && std::abs(val) < 1e15)
                    node->cachedValue = Value::makeInt(static_cast<int64_t>(val));
                else
                    node->cachedValue = Value::makeFloat(val);
            }
            return node->cachedValue;
        }
        
        case NodeType::STRING_LITERAL:
            if (node->opCode < 0) node->opCode = node->stringValue.find("${") != std::string::npos ? 1 : 0;
            if (node->opCode == 1) return Value::makeString(interpolate(node->stringValue, env));
            if (!node->cachedValue) node->cachedValue = Value::makeString(node->stringValue);
            return node->cachedValue;
        
        case NodeType::BOOLEAN_LITERAL:
            if (!node->cachedValue) node->cachedValue = Value::makeBool(node->boolValue);
            return node->cachedValue;
        
        case NodeType::NULL_LITERAL:
            return Value::makeNull();
        
        case NodeType::IDENTIFIER: {
            ValuePtr val = env->get(node->name);
            if (!val) {
                if ((val = lazyGlobal(node->name))) return val;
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

ValuePtr Runtime::evalBlock(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    ValuePtr result = Value::makeNone();
    // Only blocks that declare names get their own scope (saves an
    // Environment allocation per loop iteration for the common case).
    auto blockEnv = (node->type == NodeType::PROGRAM || !needsScope(node)) ? env : env->createChild();
    const bool hooks = trace_ || stepping_ || !breakpoints_.empty();
    size_t i = 0;
    const size_t n = node->children.size();
    try {
        for (; i < n; ++i) {
            const auto& child = node->children[i];
            t_curTok = &child->token;
            if (hooks) debugHook(child, blockEnv);
            result = eval(child, blockEnv);
            if (t_ctrl != Ctrl::None) return result;
        }
    } catch (const ScriptError&) {
        throw;
    } catch (const ParseError&) {
        throw;
    } catch (const std::runtime_error& e) {
        // Attach the location of the statement that failed (once).
        const auto& tok = node->children[i < n ? i : n - 1]->token;
        throw ScriptError(e.what(), tok.filename, tok.line, tok.column, t_stack);
    }
    return result;
}

ValuePtr Runtime::evalVarDecl(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    ValuePtr val = node->left ? eval(node->left, env) : Value::makeNull();
    if (node->type == NodeType::CONST_DECLARATION) {
        env->defineConst(node->name, val);
    } else {
        env->define(node->name, val);
    }
    return val;
}

ValuePtr Runtime::evalAssignment(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    ValuePtr val = eval(node->right, env);
    assignTo(node->left, val, env);
    return val;
}

ValuePtr Runtime::evalCompoundAssignment(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    ValuePtr current = eval(node->left, env);
    ValuePtr rhs = eval(node->right, env);
    if (node->opCode < 0) {
        std::string base = node->op;
        if (!base.empty() && base.back() == '=') base.pop_back();
        node->opCode = base == "??" ? -2 : decodeBinOp(base);
    }
    ValuePtr result;
    if (node->opCode == -2) {   // ??=
        result = (current->type == ValueType::NULL_VALUE || current->type == ValueType::NONE) ? rhs : current;
    } else {
        result = applyBinOp(node->opCode, current, rhs, node->op);
    }
    assignTo(node->left, result, env);
    return result;
}

ValuePtr Runtime::evalIf(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    ValuePtr cond = eval(node->condition, env);
    if (cond->toBool()) {
        return eval(node->thenBranch, env);
    } else if (node->elseBranch) {
        return eval(node->elseBranch, env);
    }
    return Value::makeNone();
}

ValuePtr Runtime::evalWhile(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    ValuePtr result = Value::makeNone();
    int iterations = 0;
    const int limit = sandbox_.maxIterations();
    while (eval(node->condition, env)->toBool()) {
        if (++iterations > limit && limit > 0) {
            throw std::runtime_error("Infinite loop detected (exceeded " + std::to_string(limit) +
                                     " iterations; raise it with <settings: maxIterations=N>)");
        }
        result = eval(node->body, env);
        if (t_ctrl != Ctrl::None) {
            if (t_ctrl == Ctrl::Break) { t_ctrl = Ctrl::None; break; }
            if (t_ctrl == Ctrl::Continue) { t_ctrl = Ctrl::None; continue; }
            return result;   // Return propagates
        }
    }
    return result;
}

ValuePtr Runtime::evalFor(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    auto forEnv = env->createChild();
    if (node->init) eval(node->init, forEnv);
    
    ValuePtr result = Value::makeNone();
    int iterations = 0;
    const int limit = sandbox_.maxIterations();
    while (!node->condition || eval(node->condition, forEnv)->toBool()) {
        if (++iterations > limit && limit > 0) {
            throw std::runtime_error("Infinite loop detected (exceeded " + std::to_string(limit) +
                                     " iterations; raise it with <settings: maxIterations=N>)");
        }
        result = eval(node->body, forEnv);
        if (t_ctrl != Ctrl::None) {
            if (t_ctrl == Ctrl::Break) { t_ctrl = Ctrl::None; break; }
            if (t_ctrl == Ctrl::Continue) t_ctrl = Ctrl::None;
            else return result;
        }
        if (node->update) eval(node->update, forEnv);
    }
    return result;
}

ValuePtr Runtime::evalForEach(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    ValuePtr iterable = eval(node->condition, env);
    ValuePtr result = Value::makeNone();
    auto forEnv = env->createChild();
    
    if (iterable->type == ValueType::ARRAY) {
        for (auto& item : iterable->arrayValue) {
            forEnv->define(node->name, item);
            result = eval(node->body, forEnv);
            if (t_ctrl != Ctrl::None) {
                if (t_ctrl == Ctrl::Break) { t_ctrl = Ctrl::None; break; }
                if (t_ctrl == Ctrl::Continue) { t_ctrl = Ctrl::None; continue; }
                return result;
            }
        }
    } else if (iterable->type == ValueType::OBJECT || iterable->type == ValueType::HASHMAP) {
        for (auto& [key, val] : iterable->objectValue) {
            forEnv->define(node->name, Value::makeString(key));
            result = eval(node->body, forEnv);
            if (t_ctrl != Ctrl::None) {
                if (t_ctrl == Ctrl::Break) { t_ctrl = Ctrl::None; break; }
                if (t_ctrl == Ctrl::Continue) { t_ctrl = Ctrl::None; continue; }
                return result;
            }
        }
    }
    return result;
}

ValuePtr Runtime::evalSwitch(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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
                eval(stmt, env);
                if (t_ctrl == Ctrl::Break) { t_ctrl = Ctrl::None; return Value::makeNone(); }
                if (t_ctrl != Ctrl::None) return Value::makeNone();   // return / continue propagate
            }
        }
    }
    return Value::makeNone();
}

ValuePtr Runtime::evalTryCatch(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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
        Ctrl saved = t_ctrl;
        ValuePtr savedRet = t_ret;
        t_ctrl = Ctrl::None;
        eval(node->finallyBlock, env);
        if (t_ctrl == Ctrl::None) { t_ctrl = saved; t_ret = savedRet; }
    }
    return result;
}

ValuePtr Runtime::evalFuncDecl(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    if (settings_.count("functions") && settings_["functions"] == "immutable" && env->hasLocal(node->name)) {
        auto existing = env->get(node->name);
        if (existing && existing->type == ValueType::FUNCTION)
            throw std::runtime_error("Cannot redefine function '" + node->name + "' (functions=immutable)");
    }
    auto func = Value::makeFunction(node->name, node->params, node->body, env);
    func->paramDefaults = node->paramDefaults;
    env->define(node->name, func);
    return func;
}

ValuePtr Runtime::evalClassDecl(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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

ValuePtr Runtime::evalNewExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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
                    rtPtr->runBody(parentCtorRef->body, superEnv, "super.constructor");
                    return Value::makeNone();
                });
            ctorEnv->define("super", superObj);
        }
        
        auto& ctor = classVal->classDef->constructorNode;
        bindParams(ctorEnv, ctor->params, ctor->paramDefaults, args);
        
        runBody(ctor->body, ctorEnv, node->name + ".constructor");
    }
    
    return instance;
}

ValuePtr Runtime::evalCallExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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

ValuePtr Runtime::evalMemberExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    ValuePtr obj = eval(node->object, env);
    const std::string& member = node->memberName;
    
    if (obj->type == ValueType::INSTANCE) {
        auto it = obj->properties.find(member);
        if (it != obj->properties.end()) return it->second;
        
        // Check class methods - return a bound method
        if (obj->instanceClass && obj->instanceClass->methods.count(member)) {
            auto method = obj->instanceClass->methods[member];
            auto boundFunc = Value::makeFunction(member, method->params, method->body, env);
            boundFunc->paramDefaults = method->paramDefaults;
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

ValuePtr Runtime::evalIndexExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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

// Operator codes, decoded once per AST node (string compares were a hot spot).
enum BinOp : int {
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD, OP_POW, OP_EQ, OP_NE, OP_LT, OP_GT, OP_LE, OP_GE,
    OP_AND, OP_OR, OP_BAND, OP_BOR, OP_BXOR, OP_SHL, OP_SHR, OP_UNKNOWN
};

static int decodeBinOp(const std::string& op) {
    static const std::unordered_map<std::string, int> m = {
        {"+", OP_ADD}, {"-", OP_SUB}, {"*", OP_MUL}, {"/", OP_DIV}, {"%", OP_MOD}, {"**", OP_POW},
        {"==", OP_EQ}, {"!=", OP_NE}, {"<", OP_LT}, {">", OP_GT}, {"<=", OP_LE}, {">=", OP_GE},
        {"&&", OP_AND}, {"and", OP_AND}, {"||", OP_OR}, {"or", OP_OR},
        {"&", OP_BAND}, {"|", OP_BOR}, {"^", OP_BXOR}, {"<<", OP_SHL}, {">>", OP_SHR}};
    auto it = m.find(op);
    return it == m.end() ? OP_UNKNOWN : it->second;
}

static bool valuesEqual(const ValuePtr& left, const ValuePtr& right) {
    if (left->type == right->type) {
        switch (left->type) {
            case ValueType::INTEGER: return left->intValue == right->intValue;
            case ValueType::FLOAT:   return left->floatValue == right->floatValue;
            case ValueType::BOOLEAN: return left->boolValue == right->boolValue;
            case ValueType::STRING:  return left->stringValue == right->stringValue;
            case ValueType::NULL_VALUE:
            case ValueType::NONE:    return true;
            default:                 return left->toString() == right->toString();
        }
    }
    if ((left->type == ValueType::INTEGER || left->type == ValueType::FLOAT) &&
        (right->type == ValueType::INTEGER || right->type == ValueType::FLOAT))
        return left->toNumber() == right->toNumber();
    if ((left->type == ValueType::NULL_VALUE || left->type == ValueType::NONE) &&
        (right->type == ValueType::NULL_VALUE || right->type == ValueType::NONE)) return true;
    return left->toString() == right->toString();
}

// Shared arithmetic for binary and compound-assignment operators.
static ValuePtr applyBinOp(int op, const ValuePtr& left, const ValuePtr& right, const std::string& opText) {
    const bool ints = left->type == ValueType::INTEGER && right->type == ValueType::INTEGER;
    switch (op) {
        case OP_ADD:
            if (left->type == ValueType::STRING || right->type == ValueType::STRING)
                return Value::makeString(left->toString() + right->toString());
            if (left->type == ValueType::ARRAY && right->type == ValueType::ARRAY) {
                auto out = left->arrayValue;
                out.insert(out.end(), right->arrayValue.begin(), right->arrayValue.end());
                return Value::makeArray(out);
            }
            if (ints) return Value::makeInt(left->intValue + right->intValue);
            return Value::makeFloat(left->toNumber() + right->toNumber());
        case OP_SUB:
            if (ints) return Value::makeInt(left->intValue - right->intValue);
            return Value::makeFloat(left->toNumber() - right->toNumber());
        case OP_MUL:
            if (ints) return Value::makeInt(left->intValue * right->intValue);
            if (left->type == ValueType::STRING && right->type == ValueType::INTEGER) {
                std::string out;
                for (int64_t i = 0; i < right->intValue; ++i) out += left->stringValue;
                return Value::makeString(out);
            }
            return Value::makeFloat(left->toNumber() * right->toNumber());
        case OP_DIV: {
            double d = right->toNumber();
            if (d == 0) throw std::runtime_error("Division by zero");
            if (ints && left->intValue % right->intValue == 0) return Value::makeInt(left->intValue / right->intValue);
            return Value::makeFloat(left->toNumber() / d);
        }
        case OP_MOD: {
            if (ints) {
                if (right->intValue == 0) throw std::runtime_error("Modulo by zero");
                return Value::makeInt(left->intValue % right->intValue);
            }
            double d = right->toNumber();
            if (d == 0) throw std::runtime_error("Modulo by zero");
            return Value::makeFloat(std::fmod(left->toNumber(), d));
        }
        case OP_POW:
            if (ints && right->intValue >= 0 && right->intValue < 63) {
                int64_t res = 1, b = left->intValue;
                for (int64_t e = right->intValue; e > 0; --e) res *= b;
                return Value::makeInt(res);
            }
            return Value::makeFloat(std::pow(left->toNumber(), right->toNumber()));
        case OP_EQ: return Value::makeBool(valuesEqual(left, right));
        case OP_NE: return Value::makeBool(!valuesEqual(left, right));
        case OP_LT:
            if (left->type == ValueType::STRING && right->type == ValueType::STRING) return Value::makeBool(left->stringValue < right->stringValue);
            if (ints) return Value::makeBool(left->intValue < right->intValue);
            return Value::makeBool(left->toNumber() < right->toNumber());
        case OP_GT:
            if (left->type == ValueType::STRING && right->type == ValueType::STRING) return Value::makeBool(left->stringValue > right->stringValue);
            if (ints) return Value::makeBool(left->intValue > right->intValue);
            return Value::makeBool(left->toNumber() > right->toNumber());
        case OP_LE:
            if (left->type == ValueType::STRING && right->type == ValueType::STRING) return Value::makeBool(left->stringValue <= right->stringValue);
            if (ints) return Value::makeBool(left->intValue <= right->intValue);
            return Value::makeBool(left->toNumber() <= right->toNumber());
        case OP_GE:
            if (left->type == ValueType::STRING && right->type == ValueType::STRING) return Value::makeBool(left->stringValue >= right->stringValue);
            if (ints) return Value::makeBool(left->intValue >= right->intValue);
            return Value::makeBool(left->toNumber() >= right->toNumber());
        case OP_BAND: return Value::makeInt(left->toInt() & right->toInt());
        case OP_BOR:  return Value::makeInt(left->toInt() | right->toInt());
        case OP_BXOR: return Value::makeInt(left->toInt() ^ right->toInt());
        case OP_SHL:  return Value::makeInt(left->toInt() << (right->toInt() & 63));
        case OP_SHR:  return Value::makeInt(left->toInt() >> (right->toInt() & 63));
        default: break;
    }
    throw std::runtime_error("Unknown operator: " + opText);
}

ValuePtr Runtime::evalBinaryExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    if (node->opCode < 0) node->opCode = decodeBinOp(node->op);
    const int op = node->opCode;
    ValuePtr left = eval(node->left, env);

    // Short circuit for logical ops
    if (op == OP_AND) {
        if (!left->toBool()) return Value::makeBool(false);
        return Value::makeBool(eval(node->right, env)->toBool());
    }
    if (op == OP_OR) {
        if (left->toBool()) return left;
        return eval(node->right, env);
    }
    ValuePtr right = eval(node->right, env);
    return applyBinOp(op, left, right, node->op);
}

// Store `val` into an assignable expression (identifier, member, index).
void Runtime::assignTo(ASTNodePtr target, ValuePtr val, std::shared_ptr<Environment> env) {
    switch (target->type) {
        case NodeType::IDENTIFIER: {
            if (strict_ && !env->has(target->name)) {
                throw std::runtime_error("strictMode: assignment to undeclared variable '" + target->name +
                                         "' - declare it first with let/var/const");
            }
            env->set(target->name, val);
            auto fvIt = fileVars_.find(target->name);
            if (fvIt != fileVars_.end()) {
                fileVars_[target->name] = val;
                writeFileVar(target->name, val);
            }
            return;
        }
        case NodeType::MEMBER_EXPR: {
            ValuePtr obj = eval(target->object, env);
            if (obj->type == ValueType::OBJECT || obj->type == ValueType::HASHMAP) obj->objectValue[target->memberName] = val;
            else if (obj->type == ValueType::INSTANCE) obj->properties[target->memberName] = val;
            else throw std::runtime_error("Cannot set property '" + target->memberName + "' on " + obj->toString());
            return;
        }
        case NodeType::INDEX_EXPR: {
            ValuePtr obj = eval(target->object, env);
            ValuePtr idx = eval(target->left, env);
            if (obj->type == ValueType::ARRAY) {
                int64_t i = idx->toInt();
                if (i < 0) i += (int64_t)obj->arrayValue.size();
                if (i < 0) throw std::runtime_error("Array index " + idx->toString() + " out of range");
                if ((size_t)i >= obj->arrayValue.size()) obj->arrayValue.resize((size_t)i + 1, Value::makeNull());
                obj->arrayValue[(size_t)i] = val;
            } else if (obj->type == ValueType::OBJECT || obj->type == ValueType::HASHMAP) {
                obj->objectValue[idx->toString()] = val;
            } else if (obj->type == ValueType::INSTANCE) {
                obj->properties[idx->toString()] = val;
            } else {
                throw std::runtime_error("Cannot index-assign into " + obj->toString());
            }
            return;
        }
        default:
            throw std::runtime_error("Invalid assignment target");
    }
}

ValuePtr Runtime::evalUnaryExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    const std::string& op = node->op;
    if (op == "++" || op == "++_post" || op == "--" || op == "--_post") {
        ValuePtr operand = eval(node->left, env);
        bool inc = op[0] == '+';
        ValuePtr newVal = operand->type == ValueType::INTEGER
            ? Value::makeInt(operand->intValue + (inc ? 1 : -1))
            : Value::makeFloat(operand->toNumber() + (inc ? 1 : -1));
        assignTo(node->left, newVal, env);
        return (op == "++" || op == "--") ? newVal : operand;
    }
    ValuePtr operand = eval(node->left, env);
    if (op == "-") {
        if (operand->type == ValueType::INTEGER) return Value::makeInt(-operand->intValue);
        return Value::makeFloat(-operand->toNumber());
    }
    if (op == "+") {
        if (operand->type == ValueType::INTEGER || operand->type == ValueType::FLOAT) return operand;
        return Value::makeFloat(operand->toNumber());
    }
    if (op == "!" || op == "not") return Value::makeBool(!operand->toBool());
    if (op == "~") return Value::makeInt(~operand->toInt());
    return operand;
}

ValuePtr Runtime::evalImport(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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
        
        // Run the file once, in this runtime, in its own scope whose parent is
        // the global scope (so it sees the same builtins), then copy what it
        // defined into the importer. (It used to run in a temporary Runtime
        // whose builtins were copied over and then destroyed with it, which
        // crashed later calls such as indexOf/push/sort from imported code.)
        std::error_code ec;
        std::string key = std::filesystem::weakly_canonical(path, ec).string();
        if (ec) key = path;
        auto cached = fileModules_.find(key);
        std::shared_ptr<Environment> moduleEnv;
        if (cached != fileModules_.end()) {
            moduleEnv = cached->second;
            if (!moduleEnv) throw std::runtime_error("Circular import of " + path);
        } else {
            std::ifstream in(path, std::ios::binary);
            if (!in) throw std::runtime_error("Cannot open imported file: " + path);
            std::string source((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            // comment style comes from the imported file's own settings
            std::string commentMode = "auto";
            auto st = source.find("<settings");
            if (st != std::string::npos) {
                auto en = source.find('>', st);
                std::string block = source.substr(st, en == std::string::npos ? std::string::npos : en - st);
                std::string low = block;
                std::transform(low.begin(), low.end(), low.begin(), ::tolower);
                auto cm = low.find("commentmode");
                if (cm != std::string::npos) {
                    auto sep = block.find_first_of("=:", cm + 11);
                    if (sep != std::string::npos) {
                        auto vs = block.find_first_not_of(" ", sep + 1);
                        auto ve = block.find_first_of(",> \t\r\n\x1F", vs);
                        if (vs != std::string::npos) commentMode = block.substr(vs, ve == std::string::npos ? std::string::npos : ve - vs);
                    }
                }
            }
            Lexer lexer(source, path);
            lexer.setCommentMode(commentMode);
            auto tokens = lexer.tokenize();
            Parser parser(tokens, path);
            auto ast = parser.parse();
            fileModules_[key] = nullptr;                    // marks "loading" for cycle detection
            moduleEnv = globalEnv_->createChild();
            for (auto& stmt : ast->children) {
                if (stmt && stmt->type == NodeType::SETTINGS_DECLARATION) continue;   // importer's settings win
                eval(stmt, moduleEnv);
                if (t_ctrl != Ctrl::None) { t_ctrl = Ctrl::None; t_ret.reset(); }
            }
            fileModules_[key] = moduleEnv;
        }
        for (const auto& name : moduleEnv->getNames()) {
            ValuePtr val = moduleEnv->get(name);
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

ValuePtr Runtime::evalInstance(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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

ValuePtr Runtime::evalRuntimeFunc(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    runtimeFunctions_[node->name] = node;
    auto func = Value::makeFunction(node->name, node->params, node->body, env);
    func->paramDefaults = node->paramDefaults;
    env->define(node->name, func);
    return func;
}

ValuePtr Runtime::evalModify(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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

ValuePtr Runtime::evalDelete(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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

ValuePtr Runtime::evalEnumDecl(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    auto enumObj = Value::makeObject();
    for (auto& [memberName, valNode] : node->objectPairs) {
        auto val = eval(valNode, env);
        enumObj->objectValue[memberName] = val;
    }
    env->defineConst(node->name, enumObj);
    return Value::makeNone();
}

ValuePtr Runtime::evalModuleDecl(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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

ValuePtr Runtime::evalVarcodeDecl(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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

ValuePtr Runtime::evalFileVarDecl(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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

ValuePtr Runtime::evalObjectLiteral(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    auto obj = Value::makeObject();
    for (auto& [key, valNode] : node->objectPairs) {
        obj->objectValue[key] = eval(valNode, env);
    }
    return obj;
}

ValuePtr Runtime::evalArrayLiteral(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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

ValuePtr Runtime::evalLambda(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    auto lam = Value::makeFunction("<lambda>", node->params, node->body, env);
    lam->paramDefaults = node->paramDefaults;
    return lam;
}

ValuePtr Runtime::evalTernary(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    if (eval(node->condition, env)->toBool()) {
        return eval(node->thenBranch->left, env);
    }
    return eval(node->elseBranch->left, env);
}

ValuePtr Runtime::evalNullCoalesce(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    ValuePtr left = eval(node->left, env);
    if (left->type != ValueType::NULL_VALUE && left->type != ValueType::NONE) {
        return left;
    }
    return eval(node->right, env);
}

ValuePtr Runtime::evalPipeExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    ValuePtr left = eval(node->left, env);
    ValuePtr right = eval(node->right, env);
    return callFunction(right, {left}, env);
}

ValuePtr Runtime::evalOptionalMemberExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    ValuePtr obj = eval(node->object, env);
    if (obj->type == ValueType::NULL_VALUE || obj->type == ValueType::NONE) {
        return Value::makeNull();
    }
    // Delegate to normal member access logic
    return evalMemberExpr(node, env);
}

ValuePtr Runtime::evalSettings(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    for (auto& [key, val] : node->settings) {
        settings_[key] = val;
        if (key == "commentMode") settings_["CommentMode"] = val;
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
    applyEnforcedSettings();
    return Value::makeNone();
}

ValuePtr Runtime::evalPermissions(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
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

// Evaluate a function/method body: maintains the script call stack, enforces
// maxCallDepth, records timing when profiling, and resolves `return`.
ValuePtr Runtime::runBody(ASTNodePtr body, std::shared_ptr<Environment> env, const std::string& name) {
    if ((int)t_stack.size() >= maxCallDepth_) {
        throw std::runtime_error("Maximum call depth exceeded (" + std::to_string(maxCallDepth_) +
                                 " nested calls) - runaway recursion? Raise it with <settings: maxCallDepth=N>");
    }
    // Record where the call happened (the statement running in the caller).
    if (t_curTok && t_curTok->line > 0) t_stack.push_back({name, t_curTok->filename, t_curTok->line});
    else t_stack.push_back({name, body ? body->token.filename : "", body ? body->token.line : 0});
    struct Pop { ~Pop() { t_stack.pop_back(); } } pop;
    std::chrono::steady_clock::time_point t0;
    if (timing_) t0 = std::chrono::steady_clock::now();
    ValuePtr result = eval(body, env);
    if (t_ctrl != Ctrl::None) {
        if (t_ctrl == Ctrl::Return) result = t_ret;
        t_ctrl = Ctrl::None;       // stray break/continue cannot leave a function
        t_ret.reset();
    }
    if (timing_) {
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        std::lock_guard<std::mutex> lk(diagMutex_);
        auto& e = profile_[name];
        e.calls++;
        e.totalMs += ms;
    }
    return result ? result : Value::makeNone();
}

// "Hello, ${name}!" — ${...} with a variable (or dotted path such as user.name)
// that exists in the script is replaced by its value; anything else is kept
// as literal text, so strings meant for shells (e.g. "${PATH}") still work.
std::string Runtime::interpolate(const std::string& s, const std::shared_ptr<Environment>& env) {
    std::string out;
    size_t i = 0;
    while (i < s.size()) {
        size_t open = s.find("${", i);
        if (open == std::string::npos) { out += s.substr(i); break; }
        size_t close = s.find('}', open + 2);
        if (close == std::string::npos) { out += s.substr(i); break; }
        out += s.substr(i, open - i);
        std::string expr = s.substr(open + 2, close - open - 2);
        while (!expr.empty() && expr.front() == ' ') expr.erase(0, 1);
        while (!expr.empty() && expr.back() == ' ') expr.pop_back();
        ValuePtr v;
        bool simple = !expr.empty() && (std::isalpha((unsigned char)expr[0]) || expr[0] == '_');
        for (char c : expr) if (!(std::isalnum((unsigned char)c) || c == '_' || c == '.')) simple = false;
        if (simple) {
            size_t dot = expr.find('.');
            v = env->get(expr.substr(0, dot));
            while (v && dot != std::string::npos) {
                size_t next = expr.find('.', dot + 1);
                std::string key = expr.substr(dot + 1, next == std::string::npos ? std::string::npos : next - dot - 1);
                if (v->type == ValueType::OBJECT || v->type == ValueType::HASHMAP) {
                    auto it = v->objectValue.find(key);
                    v = it == v->objectValue.end() ? nullptr : it->second;
                } else if (v->type == ValueType::INSTANCE) {
                    auto it = v->properties.find(key);
                    v = it == v->properties.end() ? nullptr : it->second;
                } else {
                    v = nullptr;
                }
                dot = next;
            }
        }
        if (v) out += v->toString();
        else out += s.substr(open, close - open + 1);
        i = close + 1;
    }
    return out;
}

// JavaScript-style globals (Math, JSON, String, Regex, match, findAll) are
// backed by the built-in modules and loaded the first time they are used.
ValuePtr Runtime::lazyGlobal(const std::string& name) {
    static const std::unordered_set<std::string> known = {"Math", "JSON", "String", "Regex", "RegExp", "match", "findAll", "File"};
    if (!known.count(name)) return nullptr;
    std::lock_guard<std::mutex> lk(lazyMutex_);
    if (auto existing = globalEnv_->get(name)) return existing;
    auto load = [&](const char* m) { return modules_.loadModule(m, globalEnv_); };
    ValuePtr v;
    if (name == "Math") {
        v = Value::makeObject({});
        auto math = load("math");
        if (math) v->objectValue = math->objectValue;
        auto rnd = load("random");
        if (rnd && rnd->objectValue.count("float")) v->objectValue["random"] = rnd->objectValue["float"];
    } else if (name == "JSON") {
        v = load("json");
    } else if (name == "String") {
        v = load("string");
    } else if (name == "File") {
        v = load("file");
    } else if (name == "Regex" || name == "RegExp") {
        v = load("regex");
    } else {
        auto rx = load("regex");
        if (rx) v = rx->objectValue[name == "match" ? "test" : "find"];
    }
    if (v && v->type != ValueType::NULL_VALUE) globalEnv_->define(name, v);
    return v && v->type != ValueType::NULL_VALUE ? v : nullptr;
}

// Bind call arguments to parameters; a missing argument takes the
// parameter's default (evaluated in the function's own scope, so it may use
// earlier parameters) or null.
void Runtime::bindParams(const std::shared_ptr<Environment>& fenv, const std::vector<std::string>& params,
                         const std::vector<ASTNodePtr>& defaults, const std::vector<ValuePtr>& args) {
    for (size_t i = 0; i < params.size(); i++) {
        if (params[i].size() > 3 && params[i].compare(0, 3, "...") == 0) {
            std::vector<ValuePtr> rest;
            for (size_t k = i; k < args.size(); ++k) rest.push_back(args[k]);
            fenv->define(params[i].substr(3), Value::makeArray(rest));
            break;
        }
        ValuePtr v;
        if (i < args.size()) v = args[i];
        else if (i < defaults.size() && defaults[i]) v = eval(defaults[i], fenv);
        else v = Value::makeNull();
        fenv->define(params[i], v);
    }
}

ValuePtr Runtime::callFunction(ValuePtr func, const std::vector<ValuePtr>& args, std::shared_ptr<Environment> env) {
    if (!func) throw std::runtime_error("Attempt to call null value");
    
    if (func->type == ValueType::NATIVE_FUNCTION) {
        return func->nativeFunc(args);
    }
    
    if (func->type == ValueType::FUNCTION) {
        auto funcEnv = func->closure ? func->closure->createChild() : env->createChild();
        bindParams(funcEnv, func->params, func->paramDefaults, args);
        // Debug: push/pop stack frame
        if (debugger_ && debugger_->isActive() && func->funcBody) {
            debugger_->pushFrame(func->funcName.empty() ? "<anonymous>" : func->funcName,
                                func->funcBody->token.filename,
                                func->funcBody->token.line,
                                func->funcBody->token.column, funcEnv);
        }
        try {
            auto result = runBody(func->funcBody, funcEnv, func->funcName.empty() ? "<anonymous>" : func->funcName);
            if (debugger_ && debugger_->isActive()) debugger_->popFrame();
            return result;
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
            if (t_ctrl != Ctrl::None) {
                if (t_ctrl == Ctrl::Return) result = t_ret;
                t_ctrl = Ctrl::None; t_ret.reset();
                break;
            }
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
            bindParams(methodEnv, method->params, method->paramDefaults, args);
            return runBody(method->body, methodEnv, obj->instanceClass->name + "." + methodName);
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
                bindParams(funcEnv, it->second->params, it->second->paramDefaults, args);
                return runBody(it->second->funcBody, funcEnv, methodName);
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
            if (delim.empty()) {   // split("abc", "") -> ["a", "b", "c"]
                for (char ch : s) arr->arrayValue.push_back(Value::makeString(std::string(1, ch)));
                return arr;
            }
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

// Debugging & testing builtins that need access to the runtime state.
void Runtime::registerDebugBuiltins() {
    auto def = [this](const std::string& name, NativeFunction fn) {
        globalEnv_->define(name, Value::makeNativeFunction(name, std::move(fn)));
    };
    auto where = []() -> std::string {
        if (!t_curTok || t_curTok->line <= 0) return "";
        return std::filesystem::path(t_curTok->filename).filename().string() + ":" + std::to_string(t_curTok->line);
    };

    // ── array helpers (mutating ones change the array in place) ──
    auto needArray = [](const std::vector<ValuePtr>& a, const char* fn) -> ValuePtr {
        if (a.empty() || a[0]->type != ValueType::ARRAY) throw std::runtime_error(std::string(fn) + "() needs an array as first argument");
        return a[0];
    };
    auto defIfMissing = [&](const std::string& name, NativeFunction fn) {
        if (!globalEnv_->get(name)) def(name, std::move(fn));
    };
    defIfMissing("push", [needArray](std::vector<ValuePtr> a) -> ValuePtr {
        auto arr = needArray(a, "push");
        for (size_t i = 1; i < a.size(); ++i) arr->arrayValue.push_back(a[i]);
        return Value::makeInt((int64_t)arr->arrayValue.size());
    });
    defIfMissing("pop", [needArray](std::vector<ValuePtr> a) -> ValuePtr {
        auto arr = needArray(a, "pop");
        if (arr->arrayValue.empty()) return Value::makeNull();
        auto v = arr->arrayValue.back();
        arr->arrayValue.pop_back();
        return v;
    });
    defIfMissing("shift", [needArray](std::vector<ValuePtr> a) -> ValuePtr {
        auto arr = needArray(a, "shift");
        if (arr->arrayValue.empty()) return Value::makeNull();
        auto v = arr->arrayValue.front();
        arr->arrayValue.erase(arr->arrayValue.begin());
        return v;
    });
    defIfMissing("unshift", [needArray](std::vector<ValuePtr> a) -> ValuePtr {
        auto arr = needArray(a, "unshift");
        arr->arrayValue.insert(arr->arrayValue.begin(), a.begin() + 1, a.end());
        return Value::makeInt((int64_t)arr->arrayValue.size());
    });
    defIfMissing("reverse", [](std::vector<ValuePtr> a) -> ValuePtr {
        if (a.empty()) return Value::makeNull();
        if (a[0]->type == ValueType::STRING) return Value::makeString(std::string(a[0]->stringValue.rbegin(), a[0]->stringValue.rend()));
        if (a[0]->type != ValueType::ARRAY) throw std::runtime_error("reverse() needs an array or string");
        return Value::makeArray(std::vector<ValuePtr>(a[0]->arrayValue.rbegin(), a[0]->arrayValue.rend()));
    });
    defIfMissing("sort", [this, needArray](std::vector<ValuePtr> a) -> ValuePtr {
        auto arr = needArray(a, "sort");
        std::vector<ValuePtr> out = arr->arrayValue;
        if (a.size() > 1) {
            ValuePtr cmp = a[1];
            std::stable_sort(out.begin(), out.end(), [&](const ValuePtr& x, const ValuePtr& y) {
                return callFunction(cmp, {x, y}, globalEnv_)->toNumber() < 0;
            });
        } else {
            std::stable_sort(out.begin(), out.end(), [](const ValuePtr& x, const ValuePtr& y) {
                bool nx = x->type == ValueType::INTEGER || x->type == ValueType::FLOAT;
                bool ny = y->type == ValueType::INTEGER || y->type == ValueType::FLOAT;
                if (nx && ny) return x->toNumber() < y->toNumber();
                return x->toString() < y->toString();
            });
        }
        return Value::makeArray(out);
    });
    defIfMissing("slice", [](std::vector<ValuePtr> a) -> ValuePtr {
        if (a.empty()) return Value::makeNull();
        int64_t n = a[0]->type == ValueType::STRING ? (int64_t)a[0]->stringValue.size()
                  : a[0]->type == ValueType::ARRAY ? (int64_t)a[0]->arrayValue.size() : -1;
        if (n < 0) throw std::runtime_error("slice() needs an array or string");
        auto clampIdx = [n](int64_t i) { if (i < 0) i += n; return std::max<int64_t>(0, std::min(i, n)); };
        int64_t s = a.size() > 1 ? clampIdx(a[1]->toInt()) : 0;
        int64_t e = a.size() > 2 ? clampIdx(a[2]->toInt()) : n;
        if (e < s) e = s;
        if (a[0]->type == ValueType::STRING) return Value::makeString(a[0]->stringValue.substr((size_t)s, (size_t)(e - s)));
        return Value::makeArray(std::vector<ValuePtr>(a[0]->arrayValue.begin() + s, a[0]->arrayValue.begin() + e));
    });
    defIfMissing("includes", [](std::vector<ValuePtr> a) -> ValuePtr {
        if (a.size() < 2) return Value::makeBool(false);
        if (a[0]->type == ValueType::STRING) return Value::makeBool(a[0]->stringValue.find(a[1]->toString()) != std::string::npos);
        if (a[0]->type == ValueType::ARRAY) {
            for (auto& v : a[0]->arrayValue) if (valuesEqual(v, a[1])) return Value::makeBool(true);
            return Value::makeBool(false);
        }
        if (a[0]->type == ValueType::OBJECT || a[0]->type == ValueType::HASHMAP) return Value::makeBool(a[0]->objectValue.count(a[1]->toString()) > 0);
        return Value::makeBool(false);
    });
    // indexOf: arrays as well as strings
    if (auto strIndexOf = globalEnv_->get("indexOf")) {
        def("indexOf", [this, strIndexOf](std::vector<ValuePtr> a) -> ValuePtr {
            if (!a.empty() && a[0]->type == ValueType::ARRAY) {
                for (size_t i = 0; a.size() > 1 && i < a[0]->arrayValue.size(); ++i)
                    if (valuesEqual(a[0]->arrayValue[i], a[1])) return Value::makeInt((int64_t)i);
                return Value::makeInt(-1);
            }
            return callFunction(strIndexOf, a, globalEnv_);
        });
    }

    // typeOf(x) — JavaScript-style typeof(): integers and floats are both "number"
    if (auto to = globalEnv_->get("typeof")) {
        def("typeOf", [this, to](std::vector<ValuePtr> a) -> ValuePtr {
            ValuePtr t = callFunction(to, a, globalEnv_);
            std::string s = t ? t->toString() : "";
            if (s == "integer" || s == "float") return Value::makeString("number");
            return t;
        });
    }
    // instance(obj, Class) — alias of instanceof()
    if (auto io = globalEnv_->get("instanceof")) globalEnv_->define("instance", io);
    // exit(code) - alias of sys.exit(code), as most scripts expect it globally
    if (auto sysv = globalEnv_->get("sys")) {
        if (sysv->type == ValueType::OBJECT) {
            auto it = sysv->objectValue.find("exit");
            if (it != sysv->objectValue.end() && !globalEnv_->has("exit")) globalEnv_->define("exit", it->second);
        }
    }

    // debug(a, b, ...) — print values with their location to stderr
    def("debug", [where](std::vector<ValuePtr> args) -> ValuePtr {
        std::cout.flush();
        std::cerr << "\033[36m[debug " << where() << "]\033[0m";
        for (auto& a : args) {
            std::string t;
            switch (a->type) {
                case ValueType::INTEGER: t = "int"; break;   case ValueType::FLOAT: t = "float"; break;
                case ValueType::STRING: t = "string"; break; case ValueType::BOOLEAN: t = "bool"; break;
                case ValueType::ARRAY: t = "array"; break;   case ValueType::OBJECT: t = "object"; break;
                case ValueType::NULL_VALUE: t = "null"; break; default: t = "value"; break;
            }
            std::cerr << " " << a->toString() << " \033[90m(" << t << ")\033[0m";
        }
        std::cerr << std::endl;
        return args.empty() ? Value::makeNone() : args.back();
    });

    // stacktrace() — the current call stack as a string
    def("stacktrace", [this](std::vector<ValuePtr>) -> ValuePtr {
        std::ostringstream os;
        printStackTrace(os, t_stack);
        return Value::makeString(os.str());
    });

    // breakpoint() — stop here in the interactive debugger (vsdb)
    def("breakpoint", [this](std::vector<ValuePtr>) -> ValuePtr {
        auto node = std::make_shared<ASTNode>();
        if (t_curTok) node->token = *t_curTok;
        debugPrompt(node, globalEnv_, "breakpoint()");
        return Value::makeNone();
    });

    // test(name, fn) — run fn, report PASS/FAIL, keep going
    def("test", [this](std::vector<ValuePtr> args) -> ValuePtr {
        std::string name = args.size() > 0 ? args[0]->toString() : "test";
        if (args.size() < 2) throw std::runtime_error("test(name, fn) needs a function");
        try {
            callFunction(args[1], {}, globalEnv_);
            ++testsPassed_;
            std::cout << "  \033[32mPASS\033[0m " << name << std::endl;
        } catch (const std::exception& e) {
            ++testsFailed_;
            std::cout << "  \033[31mFAIL\033[0m " << name << ": " << e.what() << std::endl;
        }
        return Value::makeNone();
    });

    // assertEqual(actual, expected, message?)
    def("assertEqual", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("assertEqual(actual, expected) needs two values");
        if (!valuesEqual(args[0], args[1])) {
            std::string msg = "assertEqual failed: expected " + args[1]->toString() + " but got " + args[0]->toString();
            if (args.size() > 2) msg += " - " + args[2]->toString();
            throw std::runtime_error(msg);
        }
        return Value::makeBool(true);
    });

    // assertThrows(fn, message?) — fn must raise an error
    def("assertThrows", [this](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) throw std::runtime_error("assertThrows(fn) needs a function");
        bool threw = false;
        try { callFunction(args[0], {}, globalEnv_); } catch (const std::exception&) { threw = true; }
        if (!threw) throw std::runtime_error("assertThrows failed: no error was raised" +
                                             (args.size() > 1 ? " - " + args[1]->toString() : std::string()));
        return Value::makeBool(true);
    });
}

void Runtime::registerModuleBuiltins() {
    // Register module-related globals
    modules_.registerModules(globalEnv_);
}

} // namespace versscript
