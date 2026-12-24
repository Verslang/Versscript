#pragma once
#include "value.h"
#include "environment.h"
#include "parser/ast.h"
#include "permissions/permissions.h"
#include "security/sandbox.h"
#include "memory/memory_manager.h"
#include "instances/instance_manager.h"
#include "modules/module_loader.h"
#include <string>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <iostream>
#include <set>
#include <mutex>
#include <chrono>
#include <stdexcept>

namespace versscript {

// Forward declare
class Debugger;

// Signal types for control flow
struct ReturnSignal {
    ValuePtr value;
};

struct BreakSignal {};
struct ContinueSignal {};

// One entry of the script-level call stack (used for stack traces).
struct CallFrame {
    std::string name;
    std::string file;
    int line = 0;
};

// A runtime error annotated with where it happened in the script.
// what() stays the plain message so `catch (e)` in scripts is unchanged.
class ScriptError : public std::runtime_error {
public:
    std::string file;
    int line = 0;
    int column = 0;
    std::vector<CallFrame> stack;
    ScriptError(const std::string& msg, const std::string& f, int l, int c, std::vector<CallFrame> st)
        : std::runtime_error(msg), file(f), line(l), column(c), stack(std::move(st)) {}
};

class Runtime {
public:
    Runtime();
    ~Runtime();

    void execute(ASTNodePtr program);
    void executeFile(const std::string& filename);
    ValuePtr eval(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    
    // Settings
    void setSetting(const std::string& key, const std::string& value);
    std::string getSetting(const std::string& key) const;
    const std::unordered_map<std::string, std::string>& allSettings() const { return settings_; }
    
    // .vconf file loading
    bool loadVconfFile(const std::string& path);
    void loadSettingsHierarchy(const std::string& scriptPath);
    void loadEnvFile(const std::string& path);
    void loadProjectConfig(const std::string& path);
    void applyCliOverrides(const std::vector<std::pair<std::string, std::string>>& overrides);
    void reloadSettings();
    void applyProfile(const std::string& name);
    void applyPermissionsFromSettings();
    
    // Mode
    void setDevMode(bool dev) { devMode_ = dev; }
    void setOverridePerms(bool override) { overridePerms_ = override; permissions_.setOverride(override); }
    
    // Debugger
    void setDebugger(Debugger* dbg) { debugger_ = dbg; }
    Debugger* debugger() const { return debugger_; }
    
    // Access to subsystems
    PermissionSystem& permissions() { return permissions_; }
    Sandbox& sandbox() { return sandbox_; }
    MemoryManager& memory() { return memory_; }
    InstanceManager& instances() { return instances_; }
    ModuleLoader& modules() { return modules_; }
    std::shared_ptr<Environment> globalEnv() { return globalEnv_; }
    
    ValuePtr callFunction(ValuePtr func, const std::vector<ValuePtr>& args, std::shared_ptr<Environment> env);

    // ── Diagnostics & debugging ────────────────────────────────
    void setTrace(bool v) { trace_ = v; }
    void setTiming(bool v) { timing_ = v; }
    void setDebugMode(bool v) { debugMode_ = v; }
    void setWarningsMode(const std::string& m) { warnMode_ = m; }
    void addBreakpoint(const std::string& file, int line) { breakpoints_.insert({file, line}); }
    void setStepMode(bool v) { stepping_ = v; }
    bool debugMode() const { return debugMode_; }
    int warningCount() const { return warningCount_; }
    bool warningsAreErrors() const { return warnMode_ == "error"; }
    const std::vector<CallFrame>& callStack() const;
    int testsRun() const { return testsPassed_ + testsFailed_; }
    int testsPassed() const { return testsPassed_; }
    int testsFailed() const { return testsFailed_; }
    void printStackTrace(std::ostream& os, const std::vector<CallFrame>& stack) const;
    void printTimingReport(std::ostream& os) const;
    void warn(const std::string& category, const std::string& msg);
    std::string sourceLine(const std::string& file, int line);
    // Enter the interactive debugger prompt (breakpoint(), --break, stepping)
    void debugPrompt(ASTNodePtr node, std::shared_ptr<Environment> env, const std::string& reason);

    // ── Settings enforcement ───────────────────────────────────
    // Validates and canonicalises settings from every source, fills in the
    // enforced defaults for anything missing and applies them.
    void enforceSettings(ASTNodePtr ast, const std::string& filename, const std::string& autoComment, int autoCommentLine);
    void applyEnforcedSettings();
    static std::string canonicalSettingKey(const std::string& key);
    bool validateSetting(const std::string& key, std::string& value, std::string& problem) const;

private:
    std::shared_ptr<Environment> globalEnv_;
    PermissionSystem permissions_;
    Sandbox sandbox_;
    MemoryManager memory_;
    InstanceManager instances_;
    ModuleLoader modules_;
    
    std::unordered_map<std::string, std::string> settings_;
    std::unordered_map<std::string, std::string> envVars_;  // .env file variables
    std::unordered_map<std::string, ASTNodePtr> runtimeFunctions_;
    std::unordered_set<std::string> deletedFunctions_;
    std::unordered_map<std::string, ValuePtr> fileVars_; // :var file-persistent variables
    std::unordered_map<std::string, std::string> importedNames_; // name -> source module (for duplicate detection)
    std::unordered_map<std::string, std::shared_ptr<Environment>> fileModules_; // import file:"x" -> its scope (loaded once)
    
    // Settings hierarchy (for reload)
    std::string userConfigPath_;
    std::string projectConfigPath_;
    std::string scriptPath_;
    std::vector<std::pair<std::string, std::string>> cliOverrides_;
    
    bool devMode_ = false;
    bool overridePerms_ = false;
    Debugger* debugger_ = nullptr;

    // Diagnostics state
    bool trace_ = false;
    bool timing_ = false;
    bool debugMode_ = false;
    bool strict_ = false;
    bool stepping_ = false;
    int maxCallDepth_ = 10000;
    int testsPassed_ = 0;
    int testsFailed_ = 0;
    void registerDebugBuiltins();
    int warningCount_ = 0;
    std::string warnMode_ = "on";
    std::set<std::pair<std::string, int>> breakpoints_;
    std::unordered_map<std::string, std::vector<std::string>> sourceLines_;
    struct ProfileEntry { uint64_t calls = 0; double totalMs = 0; };
    std::unordered_map<std::string, ProfileEntry> profile_;
    mutable std::mutex diagMutex_;
    bool needsScope(const ASTNodePtr& block);
public:
    ValuePtr runBody(ASTNodePtr body, std::shared_ptr<Environment> env, const std::string& name);
    void assignTo(ASTNodePtr target, ValuePtr val, std::shared_ptr<Environment> env);
    ValuePtr lazyGlobal(const std::string& name);
    std::string interpolate(const std::string& s, const std::shared_ptr<Environment>& env);
    std::mutex lazyMutex_;
    void bindParams(const std::shared_ptr<Environment>& fenv, const std::vector<std::string>& params,
                    const std::vector<ASTNodePtr>& defaults, const std::vector<ValuePtr>& args);
private:
    void debugHook(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    
    // Execution methods
    ValuePtr evalBlock(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalVarDecl(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalAssignment(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalCompoundAssignment(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalIf(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalWhile(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalFor(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalForEach(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalSwitch(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalTryCatch(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalFuncDecl(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalClassDecl(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalNewExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalCallExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalMemberExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalIndexExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalBinaryExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalUnaryExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalImport(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalInstance(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalRuntimeFunc(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalModify(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalDelete(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalEnumDecl(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalModuleDecl(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalVarcodeDecl(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalFileVarDecl(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    void writeFileVar(const std::string& name, ValuePtr val);
    ValuePtr evalObjectLiteral(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalArrayLiteral(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalLambda(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalTernary(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalNullCoalesce(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalPipeExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalOptionalMemberExpr(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalSettings(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    ValuePtr evalPermissions(const ASTNodePtr& node, const std::shared_ptr<Environment>& env);
    
    ValuePtr callMethod(ValuePtr obj, const std::string& methodName, const std::vector<ValuePtr>& args, std::shared_ptr<Environment> env);
    
    void registerBuiltins();
    void registerModuleBuiltins();
};

} // namespace versscript
