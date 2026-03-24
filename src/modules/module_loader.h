#pragma once
#include "runtime/value.h"
#include "runtime/environment.h"
#include <string>
#include <memory>
#include <unordered_map>
#include <unordered_set>

namespace versscript {

class Runtime;

class ModuleLoader {
public:
    ModuleLoader() = default;
    
    void setRuntime(Runtime* rt) { runtime_ = rt; }
    
    // Register all built-in modules
    void registerModules(std::shared_ptr<Environment> env);
    
    // Load a file module
    ValuePtr loadFile(const std::string& path, std::shared_ptr<Environment> env);
    
    // Load a module by name (built-in or file)
    ValuePtr loadModule(const std::string& name, std::shared_ptr<Environment> env);
    
    // Load a native .vs module (shipped with Versscript in vsnativemodules/)
    ValuePtr loadNativeModule(const std::string& name, std::shared_ptr<Environment> env);
    
    // Load a community module (@author:module)
    ValuePtr loadCommunityModule(const std::string& author, const std::string& name, std::shared_ptr<Environment> env);
    
    // Check if module is loaded
    bool isLoaded(const std::string& path) const;
    
    // Add module search path
    void addSearchPath(const std::string& path);
    
    // Resolve module path
    std::string resolve(const std::string& name) const;

private:
    Runtime* runtime_ = nullptr;
    std::unordered_map<std::string, ValuePtr> loadedModules_;
    std::unordered_set<std::string> loadingModules_; // circular dependency detection
    std::vector<std::string> searchPaths_;
    
    // Core modules
    void registerCryptoModule(std::shared_ptr<Environment> env);
    void registerHttpModule(std::shared_ptr<Environment> env);
    void registerDbModule(std::shared_ptr<Environment> env);
    void registerServerModule(std::shared_ptr<Environment> env);
    void registerWindowModule(std::shared_ptr<Environment> env);
    void registerFileModule(std::shared_ptr<Environment> env);
    void registerCodeModule(std::shared_ptr<Environment> env);
    void registerNetModule(std::shared_ptr<Environment> env);
    void registerObfuscateModule(std::shared_ptr<Environment> env);
    void registerMediaModule(std::shared_ptr<Environment> env);
    void registerGuiModule(std::shared_ptr<Environment> env);
    void registerIsoModule(std::shared_ptr<Environment> env);
    void registerInputModule(std::shared_ptr<Environment> env);
    
    // Extended modules (250+)
    void registerExtendedModules(std::shared_ptr<Environment> env);
};

} // namespace versscript
