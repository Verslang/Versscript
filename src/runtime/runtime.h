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

namespace versscript {

// Forward declare
class Debugger;

// Signal types for control flow
struct ReturnSignal {
    ValuePtr value;
};

struct BreakSignal {};
struct ContinueSignal {};

class Runtime {
public:
    Runtime();
    ~Runtime();

    void execute(ASTNodePtr program);
    void executeFile(const std::string& filename);
    ValuePtr eval(ASTNodePtr node, std::shared_ptr<Environment> env);
    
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
    
    // Settings hierarchy (for reload)
    std::string userConfigPath_;
    std::string projectConfigPath_;
    std::string scriptPath_;
    std::vector<std::pair<std::string, std::string>> cliOverrides_;
    
    bool devMode_ = false;
    bool overridePerms_ = false;
    Debugger* debugger_ = nullptr;
    
    // Execution methods
    ValuePtr evalBlock(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalVarDecl(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalAssignment(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalCompoundAssignment(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalIf(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalWhile(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalFor(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalForEach(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalSwitch(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalTryCatch(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalFuncDecl(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalClassDecl(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalNewExpr(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalCallExpr(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalMemberExpr(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalIndexExpr(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalBinaryExpr(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalUnaryExpr(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalImport(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalInstance(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalRuntimeFunc(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalModify(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalDelete(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalEnumDecl(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalModuleDecl(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalVarcodeDecl(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalFileVarDecl(ASTNodePtr node, std::shared_ptr<Environment> env);
    void writeFileVar(const std::string& name, ValuePtr val);
    ValuePtr evalObjectLiteral(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalArrayLiteral(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalLambda(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalTernary(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalNullCoalesce(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalPipeExpr(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalOptionalMemberExpr(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalSettings(ASTNodePtr node, std::shared_ptr<Environment> env);
    ValuePtr evalPermissions(ASTNodePtr node, std::shared_ptr<Environment> env);
    
    ValuePtr callMethod(ValuePtr obj, const std::string& methodName, const std::vector<ValuePtr>& args, std::shared_ptr<Environment> env);
    
    void registerBuiltins();
    void registerModuleBuiltins();
};

} // namespace versscript
