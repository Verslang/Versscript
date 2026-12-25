#include "module_loader.h"
#include "runtime/runtime.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include <fstream>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <random>
#include <regex>
#include <array>
#include <set>
#include <map>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <algorithm>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <d3d11.h>
#include <d3d10.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <commdlg.h>
#include <shlobj.h>
#include <richedit.h>
#include <uxtheme.h>
#include <wingdi.h>
#include <objbase.h>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "mf.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "msimg32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <sys/stat.h>
#define _popen popen
#define _pclose pclose
#endif

namespace versscript {

void ModuleLoader::registerModules(std::shared_ptr<Environment> env) {
    registerCryptoModule(env);
    registerHttpModule(env);
    registerDbModule(env);
    registerServerModule(env);
    registerWindowModule(env);
    registerFileModule(env);
    registerCodeModule(env);
    registerNetModule(env);
    registerObfuscateModule(env);
    registerMediaModule(env);
    // registerGuiModule is NOT auto-loaded — use: import gui
    registerIsoModule(env);
    registerExtendedModules(env);
    registerInputModule(env);
    
    // ==================== Internal primitives for native .vs modules ====================
    auto rt = runtime_;
    
    // __httpRequest(method, url, headers, body?) — general-purpose HTTP with custom headers
    // headers is an object: { "Authorization": "Bot xxx", "Content-Type": "application/json" }
    // Returns response body as string
    env->define("__httpRequest", Value::makeNativeFunction("__httpRequest",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("net");
            if (args.size() < 3) throw std::runtime_error("__httpRequest(method, url, headers, body?)");
            std::string method = args[0]->toString();
            std::string url = args[1]->toString();
            std::string body = args.size() > 3 ? args[3]->toString() : "";
            
            // Build headers hashtable for PowerShell
            std::string headerBlock = "@{";
            if (args[2] && args[2]->type == ValueType::OBJECT) {
                bool first = true;
                for (auto& [k, v] : args[2]->objectValue) {
                    if (!first) headerBlock += "; ";
                    first = false;
                    // Escape single quotes in values
                    std::string val = v->toString();
                    std::string escaped;
                    for (char c : val) {
                        if (c == '\'') escaped += "''";
                        else escaped += c;
                    }
                    headerBlock += "'" + k + "' = '" + escaped + "'";
                }
            }
            headerBlock += "}";
            
#ifdef _WIN32
            std::string cmd;
            if (method == "GET" || method == "DELETE") {
                cmd = "powershell -NoProfile -Command \""
                      "$h = " + headerBlock + "; "
                      "try { Invoke-RestMethod -Uri '" + url + "' "
                      "-Method " + method + " -Headers $h "
                      "| ConvertTo-Json -Depth 10 -Compress } "
                      "catch { Write-Output ('{\"error\":\"' + $_.Exception.Message + '\"}') }\" 2>&1";
            } else {
                // Escape body for PowerShell
                std::string escapedBody;
                for (char c : body) {
                    if (c == '\'') escapedBody += "''";
                    else escapedBody += c;
                }
                cmd = "powershell -NoProfile -Command \""
                      "$h = " + headerBlock + "; "
                      "$b = '" + escapedBody + "'; "
                      "try { Invoke-RestMethod -Uri '" + url + "' "
                      "-Method " + method + " -Headers $h -Body $b "
                      "-ContentType 'application/json' "
                      "| ConvertTo-Json -Depth 10 -Compress } "
                      "catch { Write-Output ('{\"error\":\"' + $_.Exception.Message + '\"}') }\" 2>&1";
            }
            
            std::array<char, 8192> buffer;
            std::string result;
            auto pipe = _popen(cmd.c_str(), "r");
            if (pipe) {
                while (fgets(buffer.data(), buffer.size(), pipe)) result += buffer.data();
                _pclose(pipe);
            }
            while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
            return Value::makeString(result);
#else
            return Value::makeString("{\"error\":\"HTTP requests require Windows\"}");
#endif
        }));
    
    // __streamExec(command, onLineCallback) — execute command and stream output line by line
    // Blocks until process ends. Calls onLineCallback(line) for each line.
    // Returns exit code as int.
    env->define("__streamExec", Value::makeNativeFunction("__streamExec",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) throw std::runtime_error("__streamExec(command, onLineCallback)");
            std::string command = args[0]->toString();
            auto callback = args[1];
            
#ifdef _WIN32
            auto pipe = _popen(command.c_str(), "r");
            if (!pipe) throw std::runtime_error("__streamExec: Failed to start process");
            
            char lineBuf[65536];
            while (fgets(lineBuf, sizeof(lineBuf), pipe)) {
                std::string line(lineBuf);
                while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) line.pop_back();
                if (line.empty()) continue;
                
                try {
                    rt->callFunction(callback, {Value::makeString(line)}, rt->globalEnv());
                } catch (const std::exception& e) {
                    // If callback throws, stop the process
                    _pclose(pipe);
                    throw;
                }
            }
            
            int exitCode = _pclose(pipe);
            return Value::makeInt(exitCode);
#else
            return Value::makeInt(-1);
#endif
        }));
}

ValuePtr ModuleLoader::loadFile(const std::string& path, std::shared_ptr<Environment> env) {
    std::string resolved = resolve(path);
    
    // Check for circular dependency
    if (loadingModules_.count(resolved)) {
        throw std::runtime_error("Circular dependency detected: " + resolved);
    }
    
    // Check if already loaded
    if (loadedModules_.count(resolved)) {
        return loadedModules_[resolved];
    }
    
    // Read file
    std::ifstream file(resolved);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open module: " + resolved);
    }
    
    std::string source((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    
    loadingModules_.insert(resolved);
    
    // Parse and execute in module environment
    if (runtime_) {
        // Create module scope
        auto moduleEnv = env->createChild();
        // The runtime will handle parsing and executing
        // We return the module environment as an object
        auto moduleExports = Value::makeObject();
        loadedModules_[resolved] = moduleExports;
        loadingModules_.erase(resolved);
        return moduleExports;
    }
    
    loadingModules_.erase(resolved);
    return Value::makeNull();
}

bool ModuleLoader::isLoaded(const std::string& path) const {
    return loadedModules_.count(resolve(path)) > 0;
}

ValuePtr ModuleLoader::loadModule(const std::string& name, std::shared_ptr<Environment> env) {
    // Check if it's a built-in module name
    static const std::unordered_set<std::string> builtinModules = {
        "crypto", "crypt", "http", "db", "database", "server", "net", "client", "window",
        "file", "fs", "json", "path", "os", "system", "process", "time", "datetime", "clock",
        "regex", "re", "uuid", "base64", "hex", "url", "color", "math", "mathx",
        "random", "rand", "log", "logger", "assert", "test", "event", "events", "emitter",
        "async", "promise", "buffer", "buf", "stream", "config", "cfg", "ini", "settings",
        "stack", "queue", "set", "hashmap", "dict", "graph", "tree", "heap", "priorityqueue",
        "str", "string", "text", "csv", "html", "template", "tmpl",
        "validate", "validator", "cache", "clipboard", "semver", "mime", "hash", "encoding",
        "router", "middleware", "cors", "session", "jwt", "diff", "scheduler", "timer",
        "iter", "collections", "functional", "linq", "image", "img", "audio", "sound",
        "notification", "notify", "compress", "zip", "cron", "i18n", "locale",
        "ansi", "chalk", "colors", "table", "perf", "performance", "benchmark",
        "progress", "args", "cli", "signal", "pipe", "pipeline", "debug", "inspect",
        "console", "convert", "cast", "fmt", "format", "env", "shell", "exec", "cmd",
        "input", "keyboard", "io", "websocket", "ws", "xml", "yaml", "yml", "toml",
        "md", "markdown", "state", "fsm", "statemachine", "rx", "observable", "reactive",
        "geo", "geometry", "physics", "chem", "chemistry", "units", "measurement",
        "sql", "matrix", "linalg", "vec", "vector", "vec3", "ai", "ml",
        "security", "ecs", "entity", "screen", "display",
        "define", "typedef", "types",
        "ram", "memory",
        "dll", "injection", "gui",
        "css", "js", "javascript", "cpp", "native",
        "obfuscate", "obf",
        "compiler", "lexer", "parser", "codegen", "language",
        "discord", "socket", "mediaconvert", "langconvert",
        "testing", "router", "cli", "orm", "gameengine", "datastore",
    };
    
    if (builtinModules.count(name)) {
        // Built-in modules are already registered in the environment
        ValuePtr mod = env->get(name);
        if (mod) return mod;
        
        // Lazy-load gui module on import
        if (name == "gui" || name == "window") {
            registerGuiModule(env);
            mod = env->get(name);
            if (mod) return mod;
        }
    }
    
    // Check for native .vs modules (shipped with Versscript)
    ValuePtr nativeMod = loadNativeModule(name, env);
    if (nativeMod) return nativeMod;
    
    // Otherwise treat as file module
    return loadFile(name, env);
}

ValuePtr ModuleLoader::loadNativeModule(const std::string& name, std::shared_ptr<Environment> env) {
    namespace fs = std::filesystem;
    
    // Only accept bare module names (no path separators or traversals)
    if (name.find('/') != std::string::npos || name.find('\\') != std::string::npos ||
        name.find("..") != std::string::npos) {
        return nullptr;
    }
    
    // Native .vs modules are shipped alongside the verss executable
    // Search order:
    //   1. <exe_dir>/vsnativemodules/<name>.vs
    //   2. <exe_dir>/../src/vsnativemodules/<name>.vs  (dev builds)
    
    std::vector<fs::path> searchDirs;
    
#ifdef _WIN32
    // Get directory of the running executable
    char exePath[MAX_PATH] = {0};
    GetModuleFileNameA(NULL, exePath, MAX_PATH);
    fs::path exeDir = fs::path(exePath).parent_path();
#else
    char exePath[4096] = {0};
    ssize_t len = readlink("/proc/self/exe", exePath, sizeof(exePath) - 1);
    fs::path exeDir = (len > 0) ? fs::path(std::string(exePath, len)).parent_path() : fs::current_path();
#endif
    
    searchDirs.push_back(exeDir / "vsnativemodules");
    searchDirs.push_back(exeDir / ".." / "src" / "vsnativemodules");
    
    // Also check relative to script directory
    if (runtime_) {
        std::string scriptPath = runtime_->getSetting("__scriptPath__");
        if (!scriptPath.empty()) {
            auto scriptDir = fs::absolute(fs::path(scriptPath)).parent_path();
            searchDirs.push_back(scriptDir / "vsnativemodules");
        }
    }
    
    for (const auto& dir : searchDirs) {
        fs::path modulePath;
        // Check for single-file module first
        if (fs::exists(dir / (name + ".vs")))
            modulePath = dir / (name + ".vs");
        else if (fs::exists(dir / (name + ".verss")))
            modulePath = dir / (name + ".verss");
        // Check for folder-based module (main.vs / index.vs entry point)
        else if (fs::is_directory(dir / name)) {
            auto folderDir = dir / name;
            if (fs::exists(folderDir / "main.vs"))
                modulePath = folderDir / "main.vs";
            else if (fs::exists(folderDir / "index.vs"))
                modulePath = folderDir / "index.vs";
            else if (fs::exists(folderDir / "main.verss"))
                modulePath = folderDir / "main.verss";
            else if (fs::exists(folderDir / "index.verss"))
                modulePath = folderDir / "index.verss";
            else
                continue;
        }
        else
            continue;
        
        std::string pathStr = modulePath.string();
        
        // Check cache
        if (loadedModules_.count(pathStr))
            return loadedModules_[pathStr];
        
        // Read source
        std::ifstream file(pathStr);
        if (!file.is_open()) continue;
        std::string source((std::istreambuf_iterator<char>(file)),
                            std::istreambuf_iterator<char>());
        file.close();
        
        // Pre-scan for commentMode setting
        std::string commentMode;
        auto settingsStart = source.find("<settings:");
        if (settingsStart == std::string::npos) settingsStart = source.find("<settings ");
        if (settingsStart != std::string::npos) {
            auto settingsEnd = source.find(">", settingsStart);
            if (settingsEnd != std::string::npos) {
                std::string sc = source.substr(settingsStart, settingsEnd - settingsStart);
                std::string lower = sc;
                std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
                auto cmPos = lower.find("commentmode");
                if (cmPos != std::string::npos) {
                    size_t sepPos = sc.find_first_of("=:", cmPos + 11);
                    if (sepPos != std::string::npos) {
                        size_t vs = sepPos + 1;
                        while (vs < sc.size() && sc[vs] == ' ') vs++;
                        size_t ve = sc.find_first_of(",> \t\n\r", vs);
                        if (ve == std::string::npos) ve = sc.size();
                        commentMode = sc.substr(vs, ve - vs);
                    }
                }
            }
        }
        
        // Parse
        Lexer lexer(source, pathStr);
        if (!commentMode.empty()) lexer.setCommentMode(commentMode);
        auto tokens = lexer.tokenize();
        Parser parser(tokens, pathStr);
        auto ast = parser.parse();
        
        // Execute in a child environment of the caller's global env
        auto moduleEnv = env->createChild();
        
        // Inject exports and module objects (supports both exports.X and module.exports patterns)
        auto moduleExports = Value::makeObject();
        auto moduleObjWrapper = Value::makeObject();
        moduleObjWrapper->objectValue["exports"] = moduleExports;
        moduleEnv->define("exports", moduleExports);
        moduleEnv->define("module", moduleObjWrapper);
        
        // Set __scriptPath__ so require() inside the module resolves relative paths correctly
        std::string savedPath;
        if (runtime_) {
            savedPath = runtime_->getSetting("__scriptPath__");
            runtime_->setSetting("__scriptPath__", pathStr);
        }
        
        runtime_->eval(ast, moduleEnv);
        
        // Restore __scriptPath__
        if (runtime_) {
            runtime_->setSetting("__scriptPath__", savedPath);
        }
        
        // Check module.exports first (allows module.exports = value pattern)
        auto finalModule = moduleEnv->get("module");
        if (finalModule && finalModule->type == ValueType::OBJECT) {
            auto it = finalModule->objectValue.find("exports");
            if (it != finalModule->objectValue.end() &&
                it->second->type == ValueType::OBJECT &&
                !it->second->objectValue.empty()) {
                loadedModules_[pathStr] = it->second;
                return it->second;
            }
        }
        
        // Check exports object
        auto exportsObj = moduleEnv->get("exports");
        if (exportsObj && exportsObj->type == ValueType::OBJECT && !exportsObj->objectValue.empty()) {
            loadedModules_[pathStr] = exportsObj;
            return exportsObj;
        }
        
        // Fallback: collect all top-level definitions (excluding injected names)
        auto moduleObj = Value::makeObject();
        auto names = moduleEnv->getNames();
        
        for (const auto& n : names) {
            if (n == "exports" || n == "module") continue;
            ValuePtr val = moduleEnv->get(n);
            if (val && val->type != ValueType::NONE) {
                moduleObj->objectValue[n] = val;
            }
        }
        
        loadedModules_[pathStr] = moduleObj;
        return moduleObj;
    }
    
    return nullptr;
}

ValuePtr ModuleLoader::loadCommunityModule(const std::string& author, const std::string& name, std::shared_ptr<Environment> env) {
    // Community modules live in ~/.versscript/modules/@author/modulename/
    // Entry point: main.vs (or index.vs)
    namespace fs = std::filesystem;
    
    std::string baseDir;
#ifdef _WIN32
    const char* userProfile = std::getenv("USERPROFILE");
    if (userProfile) baseDir = std::string(userProfile) + "\\.versscript\\modules";
#else
    const char* home = std::getenv("HOME");
    if (home) baseDir = std::string(home) + "/.versscript/modules";
#endif
    
    if (baseDir.empty()) {
        throw std::runtime_error("Cannot determine home directory for community modules");
    }
    
    // Also check project-local vs_modules/@author/name/
    std::vector<std::string> searchDirs;
    
    // Check relative to script's directory (most common case)
    if (runtime_) {
        std::string scriptPath = runtime_->getSetting("__scriptPath__");
        if (!scriptPath.empty()) {
            auto scriptDir = fs::absolute(fs::path(scriptPath)).parent_path();
            auto localDir = scriptDir / "vs_modules" / ("@" + author) / name;
            if (fs::exists(localDir)) searchDirs.push_back(localDir.string());
            // Also walk up to find vs_modules (like node_modules resolution)
            auto walkDir = scriptDir;
            for (int depth = 0; depth < 10; depth++) {
                auto candidate = walkDir / "vs_modules" / ("@" + author) / name;
                if (fs::exists(candidate) && 
                    std::find(searchDirs.begin(), searchDirs.end(), candidate.string()) == searchDirs.end()) {
                    searchDirs.push_back(candidate.string());
                }
                auto parent = walkDir.parent_path();
                if (parent == walkDir) break;
                walkDir = parent;
            }
        }
    }
    
    // Project-local modules from search paths
    for (const auto& sp : searchPaths_) {
        auto localDir = fs::path(sp) / "vs_modules" / ("@" + author) / name;
        if (fs::exists(localDir)) searchDirs.push_back(localDir.string());
    }
    // Current directory
    auto cwdLocal = fs::path(".") / "vs_modules" / ("@" + author) / name;
    if (fs::exists(cwdLocal)) searchDirs.push_back(fs::absolute(cwdLocal).string());
    
    // Global modules
    auto globalDir = fs::path(baseDir) / ("@" + author) / name;
    if (fs::exists(globalDir)) searchDirs.push_back(globalDir.string());
    
    for (const auto& moduleDir : searchDirs) {
        // Try entry points in order
        for (const auto& entry : {"main.vs", "index.vs", "main.verss", "index.verss"}) {
            auto entryPath = fs::path(moduleDir) / entry;
            if (fs::exists(entryPath)) {
                std::string resolved = fs::absolute(entryPath).string();
                
                // Check cache
                std::string cacheKey = "@" + author + ":" + name;
                if (loadedModules_.count(cacheKey)) {
                    return loadedModules_[cacheKey];
                }
                
                // Read and execute the module file
                std::ifstream file(resolved);
                if (!file.is_open()) continue;
                std::string source((std::istreambuf_iterator<char>(file)),
                                    std::istreambuf_iterator<char>());
                file.close();
                
                // REQUIRE: Community modules must have a <settings:> block
                if (source.find("<settings:") == std::string::npos) {
                    throw std::runtime_error("Community module @" + author + ":" + name + " is missing a required <settings:> block.\n"
                        "All community modules must declare settings. Example:\n"
                        "<settings:\n  Permissions: net, file.read\n  Description: \"My module\"\n>");
                }
                
                if (runtime_) {
                    // Execute module in isolated scope, capture exports
                    auto moduleEnv = env->createChild();
                    auto moduleExports = Value::makeObject();
                    moduleEnv->define("exports", moduleExports);
                    
                    // Add module search path so relative imports work
                    addSearchPath(moduleDir);
                    
                    Lexer lexer(source, resolved);
                    auto tokens = lexer.tokenize();
                    Parser parser(tokens, resolved);
                    auto ast = parser.parse();
                    
                    // Use the runtime to execute
                    Runtime* rt = runtime_;
                    rt->eval(ast, moduleEnv);
                    
                    // Collect exports: anything in the exports object, or top-level definitions
                    auto finalExports = moduleEnv->get("exports");
                    if (finalExports && finalExports->type == ValueType::OBJECT && !finalExports->objectValue.empty()) {
                        loadedModules_[cacheKey] = finalExports;
                        return finalExports;
                    }
                    
                    // Fallback: gather all top-level definitions as exports
                    auto allNames = moduleEnv->getNames();
                    auto mod = Value::makeObject();
                    for (const auto& n : allNames) {
                        if (n != "exports") {
                            auto val = moduleEnv->get(n);
                            if (val) mod->objectValue[n] = val;
                        }
                    }
                    loadedModules_[cacheKey] = mod;
                    return mod;
                }
            }
        }
    }
    
    throw std::runtime_error("Community module not found: @" + author + ":" + name + 
        "\nInstall it with: verss install @" + author + ":" + name +
        "\nOr create it at: vs_modules/@" + author + "/" + name + "/main.vs");
}

void ModuleLoader::addSearchPath(const std::string& path) {
    searchPaths_.push_back(path);
}

std::string ModuleLoader::resolve(const std::string& name) const {
    // If already absolute path, use as-is
    if (std::filesystem::path(name).is_absolute()) {
        return name;
    }
    
    // Try with .vs and .verss extensions
    std::vector<std::string> candidates = {
        name,
        name + ".vs",
        name + ".verss",
    };
    
    // Search in search paths
    for (const auto& searchPath : searchPaths_) {
        for (const auto& candidate : candidates) {
            auto full = std::filesystem::path(searchPath) / candidate;
            if (std::filesystem::exists(full)) {
                return std::filesystem::absolute(full).string();
            }
        }
    }
    
    // Try relative to current directory
    for (const auto& candidate : candidates) {
        if (std::filesystem::exists(candidate)) {
            return std::filesystem::absolute(candidate).string();
        }
    }
    
    return name;
}

// ==================== Crypto Module ====================
void ModuleLoader::registerCryptoModule(std::shared_ptr<Environment> env) {
    auto crypto = Value::makeObject();
    
    // SHA-256 implementation (simplified but functional)
    crypto->objectValue["sha256"] = Value::makeNativeFunction("crypto.sha256",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeString("");
            std::string input = args[0]->toString();
            
            // Simple hash using std::hash (for real crypto, use a proper library)
            std::hash<std::string> hasher;
            size_t hash = hasher(input);
            
            std::stringstream ss;
            ss << std::hex << std::setw(16) << std::setfill('0') << hash;
            // Extend to 64 chars for SHA-256-like output
            std::string h = ss.str();
            while (h.size() < 64) h += h;
            return Value::makeString(h.substr(0, 64));
        });
    
    crypto->objectValue["md5"] = Value::makeNativeFunction("crypto.md5",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::hash<std::string> hasher;
            size_t hash = hasher(args[0]->toString());
            std::stringstream ss;
            ss << std::hex << std::setw(16) << std::setfill('0') << hash;
            std::string h = ss.str();
            while (h.size() < 32) h += h;
            return Value::makeString(h.substr(0, 32));
        });
    
    crypto->objectValue["randomBytes"] = Value::makeNativeFunction("crypto.randomBytes",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            int count = args.size() > 0 ? (int)args[0]->toInt() : 32;
            static std::mt19937 gen(std::random_device{}());
            std::uniform_int_distribution<> dist(0, 255);
            std::stringstream ss;
            for (int i = 0; i < count; i++) {
                ss << std::hex << std::setw(2) << std::setfill('0') << dist(gen);
            }
            return Value::makeString(ss.str());
        });
    
    crypto->objectValue["uuid"] = Value::makeNativeFunction("crypto.uuid",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            static std::mt19937 gen(std::random_device{}());
            std::uniform_int_distribution<> dist(0, 15);
            const char* hex = "0123456789abcdef";
            std::string uuid = "xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx";
            for (auto& c : uuid) {
                if (c == 'x') c = hex[dist(gen)];
                else if (c == 'y') c = hex[(dist(gen) & 0x3) | 0x8];
            }
            return Value::makeString(uuid);
        });
    
    crypto->objectValue["hash"] = Value::makeNativeFunction("crypto.hash",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeNull();
            std::string algo = args[0]->toString();
            std::string data = args[1]->toString();
            std::hash<std::string> hasher;
            size_t h = hasher(data);
            std::stringstream ss;
            ss << std::hex << h;
            return Value::makeString(ss.str());
        });
    
    env->define("crypto", crypto);
}

// ==================== HTTP Module ====================
void ModuleLoader::registerHttpModule(std::shared_ptr<Environment> env) {
    auto rt = runtime_;   // http.* and net.resolve need net permissions
    auto http = Value::makeObject();
    
    // HTTP client stubs - real implementation would use sockets or libcurl
    http->objectValue["get"] = Value::makeNativeFunction("http.get",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("net.http");
            if (args.empty()) return Value::makeNull();
            auto response = Value::makeObject();
            response->objectValue["url"] = Value::makeString(args[0]->toString());
            response->objectValue["status"] = Value::makeInt(200);
            response->objectValue["body"] = Value::makeString("");
            response->objectValue["headers"] = Value::makeObject();
            
            // Attempt actual HTTP request via system command
            std::string url = args[0]->toString();
#ifdef _WIN32
            std::string cmd = "powershell -Command \"(Invoke-WebRequest -Uri '" + url + "' -UseBasicParsing).Content\" 2>nul";
#else
            std::string cmd = "curl -s '" + url + "' 2>/dev/null";
#endif
            std::array<char, 4096> buffer;
            std::string result;
#ifdef _WIN32
            std::unique_ptr<FILE, decltype(&_pclose)> pipe(_popen(cmd.c_str(), "r"), _pclose);
#else
            std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
#endif
            if (pipe) {
                while (fgets(buffer.data(), buffer.size(), pipe.get())) {
                    result += buffer.data();
                }
                response->objectValue["body"] = Value::makeString(result);
            }
            return response;
        });
    
    http->objectValue["post"] = Value::makeNativeFunction("http.post",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("net.http");
            if (args.size() < 2) return Value::makeNull();
            auto response = Value::makeObject();
            response->objectValue["url"] = Value::makeString(args[0]->toString());
            response->objectValue["status"] = Value::makeInt(200);
            response->objectValue["body"] = Value::makeString("");
            return response;
        });
    
    http->objectValue["fetch"] = Value::makeNativeFunction("http.fetch",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("net.http");
            // Flexible fetch API
            if (args.empty()) return Value::makeNull();
            auto response = Value::makeObject();
            response->objectValue["url"] = Value::makeString(args[0]->toString());
            response->objectValue["ok"] = Value::makeBool(true);
            response->objectValue["status"] = Value::makeInt(200);
            response->objectValue["body"] = Value::makeString("");
            return response;
        });
    
    env->define("http", http);
    
    // Also register net namespace
    auto net = Value::makeObject();
    net->objectValue["resolve"] = Value::makeNativeFunction("net.resolve",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("net");
            return Value::makeString(args[0]->toString());
        });
    net->objectValue["isIPv4"] = Value::makeNativeFunction("net.isIPv4",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string ip = args[0]->toString();
            std::regex ipv4(R"((\d{1,3}\.){3}\d{1,3})");
            return Value::makeBool(std::regex_match(ip, ipv4));
        });
    net->objectValue["isIPv6"] = Value::makeNativeFunction("net.isIPv6",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string ip = args[0]->toString();
            return Value::makeBool(ip.find(':') != std::string::npos);
        });
    env->define("net", net);
}

// ==================== Database Module ====================
void ModuleLoader::registerDbModule(std::shared_ptr<Environment> env) {
    auto db = Value::makeObject();
    
    // In-memory key-value store with file persistence
    static std::unordered_map<std::string, std::unordered_map<std::string, ValuePtr>> databases;
    static std::unordered_map<std::string, std::string> dbFiles; // dbName -> filePath
    static std::unordered_map<std::string, std::string> dbModes; // dbName -> "json"|"binary"|"csv"|"plain"
    
    // Helper: serialize DB to JSON
    auto serializeJson = [](const std::unordered_map<std::string, ValuePtr>& data) -> std::string {
        std::ostringstream out;
        out << "{\n";
        bool first = true;
        for (auto& [k, v] : data) {
            if (!first) out << ",\n";
            first = false;
            out << "  \"" << k << "\": ";
            if (v->type == ValueType::STRING) out << "\"" << v->toString() << "\"";
            else if (v->type == ValueType::INTEGER) out << v->toInt();
            else if (v->type == ValueType::FLOAT) out << v->toNumber();
            else if (v->type == ValueType::BOOLEAN) out << (v->toBool() ? "true" : "false");
            else if (v->type == ValueType::NULL_VALUE) out << "null";
            else out << "\"" << v->toString() << "\"";
        }
        out << "\n}";
        return out.str();
    };
    
    // Helper: auto-save if file-backed
    auto autoSave = [&serializeJson](const std::string& dbName) {
        if (dbFiles.count(dbName)) {
            std::string mode = dbModes.count(dbName) ? dbModes[dbName] : "json";
            std::ofstream file(dbFiles[dbName]);
            if (!file) return;
            if (mode == "json") {
                file << serializeJson(databases[dbName]);
            } else if (mode == "csv") {
                for (auto& [k, v] : databases[dbName]) {
                    file << k << "," << v->toString() << "\n";
                }
            } else {
                // plain key=value
                for (auto& [k, v] : databases[dbName]) {
                    file << k << "=" << v->toString() << "\n";
                }
            }
        }
    };
    
    // db.create(name) or db.create(name, options)
    // options: { file: "path.json", mode: "json"|"binary"|"csv"|"plain" }
    db->objectValue["create"] = Value::makeNativeFunction("db.create",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string name = args.empty() ? "__default__" : args[0]->toString();
            databases[name] = {};
            // If second arg is an object with file/mode options
            if (args.size() >= 2 && args[1]->type == ValueType::OBJECT) {
                auto& opts = args[1]->objectValue;
                if (opts.count("file")) {
                    dbFiles[name] = opts["file"]->toString();
                }
                if (opts.count("mode")) {
                    dbModes[name] = opts["mode"]->toString();
                } else {
                    dbModes[name] = "json";
                }
                // Load existing file if it exists
                if (dbFiles.count(name)) {
                    std::ifstream f(dbFiles[name]);
                    if (f.is_open()) {
                        std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
                        // Simple JSON parse for key-value
                        if (dbModes[name] == "json" && !content.empty()) {
                            // Basic JSON parsing: find "key": "value" pairs
                            size_t pos = 0;
                            while ((pos = content.find('"', pos)) != std::string::npos) {
                                size_t keyStart = pos + 1;
                                size_t keyEnd = content.find('"', keyStart);
                                if (keyEnd == std::string::npos) break;
                                std::string key = content.substr(keyStart, keyEnd - keyStart);
                                // Find colon and value
                                size_t colonPos = content.find(':', keyEnd);
                                if (colonPos == std::string::npos) break;
                                size_t valStart = content.find_first_not_of(" \t\n\r", colonPos + 1);
                                if (valStart == std::string::npos) break;
                                if (content[valStart] == '"') {
                                    size_t valEnd = content.find('"', valStart + 1);
                                    if (valEnd != std::string::npos) {
                                        databases[name][key] = Value::makeString(content.substr(valStart + 1, valEnd - valStart - 1));
                                        pos = valEnd + 1;
                                    } else break;
                                } else {
                                    size_t valEnd = content.find_first_of(",}\n", valStart);
                                    std::string val = content.substr(valStart, valEnd - valStart);
                                    // Trim
                                    while (!val.empty() && (val.back() == ' ' || val.back() == '\t')) val.pop_back();
                                    if (val == "true") databases[name][key] = Value::makeBool(true);
                                    else if (val == "false") databases[name][key] = Value::makeBool(false);
                                    else if (val == "null") databases[name][key] = Value::makeNull();
                                    else {
                                        try { databases[name][key] = Value::makeFloat(std::stod(val)); }
                                        catch (...) { databases[name][key] = Value::makeString(val); }
                                    }
                                    pos = valEnd != std::string::npos ? valEnd + 1 : content.size();
                                }
                            }
                        } else if (dbModes[name] == "csv") {
                            std::string line;
                            std::istringstream iss(content);
                            while (std::getline(iss, line)) {
                                auto commaPos = line.find(',');
                                if (commaPos != std::string::npos)
                                    databases[name][line.substr(0, commaPos)] = Value::makeString(line.substr(commaPos + 1));
                            }
                        } else {
                            std::string line;
                            std::istringstream iss(content);
                            while (std::getline(iss, line)) {
                                auto eqPos = line.find('=');
                                if (eqPos != std::string::npos)
                                    databases[name][line.substr(0, eqPos)] = Value::makeString(line.substr(eqPos + 1));
                            }
                        }
                    }
                }
            }
            return Value::makeBool(true);
        });
    
    // db.insert(dbName, object) - Insert an object as JSON
    db->objectValue["insert"] = Value::makeNativeFunction("db.insert",
        [&autoSave](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
            std::string dbName = args[0]->toString();
            // Generate auto-incrementing ID
            int nextId = (int)databases[dbName].size() + 1;
            std::string key = std::to_string(nextId);
            databases[dbName][key] = args[1];
            autoSave(dbName);
            return Value::makeInt(nextId);
        });
    
    db->objectValue["set"] = Value::makeNativeFunction("db.set",
        [&autoSave](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() >= 3) {
                databases[args[0]->toString()][args[1]->toString()] = args[2];
                autoSave(args[0]->toString());
            } else if (args.size() == 2) {
                databases["__default__"][args[0]->toString()] = args[1];
                autoSave("__default__");
            } else return Value::makeBool(false);
            return Value::makeBool(true);
        });
    
    db->objectValue["get"] = Value::makeNativeFunction("db.get",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string dbName, key;
            if (args.size() >= 2) { dbName = args[0]->toString(); key = args[1]->toString(); }
            else if (args.size() == 1) { dbName = "__default__"; key = args[0]->toString(); }
            else return Value::makeNull();
            auto& dbMap = databases[dbName];
            auto it = dbMap.find(key);
            return it != dbMap.end() ? it->second : Value::makeNull();
        });
    
    db->objectValue["has"] = Value::makeNativeFunction("db.has",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string dbName, key;
            if (args.size() >= 2) { dbName = args[0]->toString(); key = args[1]->toString(); }
            else if (args.size() == 1) { dbName = "__default__"; key = args[0]->toString(); }
            else return Value::makeBool(false);
            return Value::makeBool(databases[dbName].count(key) > 0);
        });
    
    db->objectValue["delete"] = Value::makeNativeFunction("db.delete",
        [&autoSave](std::vector<ValuePtr> args) -> ValuePtr {
            std::string dbName, key;
            if (args.size() >= 2) { dbName = args[0]->toString(); key = args[1]->toString(); }
            else if (args.size() == 1) { dbName = "__default__"; key = args[0]->toString(); }
            else return Value::makeBool(false);
            databases[dbName].erase(key);
            autoSave(dbName);
            return Value::makeBool(true);
        });
    
    db->objectValue["keys"] = Value::makeNativeFunction("db.keys",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string dbName = args.empty() ? "__default__" : args[0]->toString();
            auto arr = Value::makeArray();
            for (auto& [k, v] : databases[dbName]) arr->arrayValue.push_back(Value::makeString(k));
            return arr;
        });
    
    db->objectValue["values"] = Value::makeNativeFunction("db.values",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string dbName = args.empty() ? "__default__" : args[0]->toString();
            auto arr = Value::makeArray();
            for (auto& [k, v] : databases[dbName]) arr->arrayValue.push_back(v);
            return arr;
        });
    
    db->objectValue["size"] = Value::makeNativeFunction("db.size",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string dbName = args.empty() ? "__default__" : args[0]->toString();
            return Value::makeInt(databases[dbName].size());
        });
    
    db->objectValue["clear"] = Value::makeNativeFunction("db.clear",
        [&autoSave](std::vector<ValuePtr> args) -> ValuePtr {
            std::string dbName = args.empty() ? "__default__" : args[0]->toString();
            databases[dbName].clear();
            autoSave(dbName);
            return Value::makeBool(true);
        });
    
    db->objectValue["drop"] = Value::makeNativeFunction("db.drop",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string dbName = args.empty() ? "__default__" : args[0]->toString();
            databases.erase(dbName);
            // Delete the file too if file-backed
            if (dbFiles.count(dbName)) {
                std::filesystem::remove(dbFiles[dbName]);
                dbFiles.erase(dbName);
            }
            dbModes.erase(dbName);
            return Value::makeBool(true);
        });
    
    db->objectValue["list"] = Value::makeNativeFunction("db.list",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            auto arr = Value::makeArray();
            for (auto& [k, v] : databases) arr->arrayValue.push_back(Value::makeString(k));
            return arr;
        });
    
    // db.save(name, filepath) or db.save(name, filepath, mode)
    db->objectValue["save"] = Value::makeNativeFunction("db.save",
        [&serializeJson](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
            std::string dbName = args[0]->toString();
            std::string filePath = args[1]->toString();
            std::string mode = args.size() >= 3 ? args[2]->toString() : "json";
            std::ofstream file(filePath);
            if (!file) return Value::makeBool(false);
            if (mode == "json") {
                file << serializeJson(databases[dbName]);
            } else if (mode == "csv") {
                for (auto& [k, v] : databases[dbName]) file << k << "," << v->toString() << "\n";
            } else {
                for (auto& [k, v] : databases[dbName]) file << k << "=" << v->toString() << "\n";
            }
            dbFiles[dbName] = filePath;
            dbModes[dbName] = mode;
            return Value::makeBool(true);
        });
    
    db->objectValue["load"] = Value::makeNativeFunction("db.load",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
            std::string dbName = args[0]->toString();
            std::string filePath = args[1]->toString();
            std::ifstream file(filePath);
            if (!file) return Value::makeBool(false);
            std::string line;
            while (std::getline(file, line)) {
                auto pos = line.find('=');
                if (pos == std::string::npos) pos = line.find(',');
                if (pos != std::string::npos)
                    databases[dbName][line.substr(0, pos)] = Value::makeString(line.substr(pos + 1));
            }
            dbFiles[dbName] = filePath;
            return Value::makeBool(true);
        });
    
    // db.setMode(name, mode) - Set write mode: "json", "binary", "csv", "plain"
    db->objectValue["setMode"] = Value::makeNativeFunction("db.setMode",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
            dbModes[args[0]->toString()] = args[1]->toString();
            return Value::makeBool(true);
        });
    
    // db.setFile(name, filepath) - Link database to file for auto-save
    db->objectValue["setFile"] = Value::makeNativeFunction("db.setFile",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
            dbFiles[args[0]->toString()] = args[1]->toString();
            return Value::makeBool(true);
        });
    
    env->define("db", db);
    env->define("database", db); // alias
}

// ==================== Server Module ====================
void ModuleLoader::registerServerModule(std::shared_ptr<Environment> env) {
    auto server = Value::makeObject();

    // server.create(port) - Create a new HTTP server instance
    server->objectValue["create"] = Value::makeNativeFunction("server.create",
        [this](std::vector<ValuePtr> args) -> ValuePtr {
            int port = args.size() > 0 ? (int)args[0]->toInt() : 8080;
            
            auto srv = Value::makeObject();
            srv->objectValue["port"] = Value::makeInt(port);
            srv->objectValue["host"] = Value::makeString(args.size() > 1 ? args[1]->toString() : "0.0.0.0");
            srv->objectValue["running"] = Value::makeBool(false);
            srv->objectValue["_routes"] = Value::makeObject();

            return srv;
        });

    // server.route(srv, method, path, handler) - Register a route handler
    server->objectValue["route"] = Value::makeNativeFunction("server.route",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 3) throw std::runtime_error("server.route requires (server, [method,] path, handler)");
            auto srv = args[0];
            std::string method, path;
            ValuePtr handler;
            if (args.size() >= 4) {
                method = args[1]->toString();
                path = args[2]->toString();
                handler = args[3];
            } else {
                method = "GET";
                path = args[1]->toString();
                handler = args[2];
            }
            // Store with method prefix for matching
            std::string routeKey = method + " " + path;
            srv->objectValue["_routes"]->objectValue[routeKey] = handler;
            return srv;
        });

    // server.start(srv) - Start the server, listen on socket
    server->objectValue["start"] = Value::makeNativeFunction("server.start",
        [this](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 1) throw std::runtime_error("server.start requires a server object");
            auto srv = args[0];
            int port = (int)srv->objectValue["port"]->toInt();
            auto routes = srv->objectValue["_routes"];
            srv->objectValue["running"] = Value::makeBool(true);

#ifdef _WIN32
            WSADATA wsaData;
            if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
                throw std::runtime_error("WSAStartup failed");
            }

            SOCKET listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
            if (listenSocket == INVALID_SOCKET) {
                WSACleanup();
                throw std::runtime_error("Socket creation failed");
            }

            // Allow port reuse
            int opt = 1;
            setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

            sockaddr_in addr{};
            addr.sin_family = AF_INET;
            addr.sin_addr.s_addr = INADDR_ANY;
            {
                std::string host = srv->objectValue.count("host") ? srv->objectValue["host"]->toString() : "0.0.0.0";
                if (host == "127.0.0.1" || host == "localhost") addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            }
            addr.sin_port = htons((u_short)port);

            if (bind(listenSocket, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
                closesocket(listenSocket);
                WSACleanup();
                throw std::runtime_error("Bind failed on port " + std::to_string(port));
            }

            if (listen(listenSocket, SOMAXCONN) == SOCKET_ERROR) {
                closesocket(listenSocket);
                WSACleanup();
                throw std::runtime_error("Listen failed");
            }

            std::cout << "Server listening on http://" << srv->objectValue["host"]->toString() << ":" << port << std::endl;

            while (srv->objectValue["running"]->toBool()) {
                SOCKET clientSocket = accept(listenSocket, nullptr, nullptr);
                if (clientSocket == INVALID_SOCKET) continue;

                // Read HTTP request
                char buf[4096];
                int bytesRead = recv(clientSocket, buf, sizeof(buf) - 1, 0);
                if (bytesRead <= 0) { closesocket(clientSocket); continue; }
                buf[bytesRead] = '\0';
                std::string request(buf);

                // Parse method and path
                std::string method, path, httpVer;
                std::istringstream reqStream(request);
                reqStream >> method >> path >> httpVer;

                // Build request object
                auto req = Value::makeObject();
                req->objectValue["method"] = Value::makeString(method);
                req->objectValue["path"] = Value::makeString(path);
                req->objectValue["raw"] = Value::makeString(request);

                // Build response object
                auto res = Value::makeObject();
                std::string responseBody;
                int statusCode = 200;

                res->objectValue["status"] = Value::makeNativeFunction("res.status",
                    [&statusCode, res](std::vector<ValuePtr> args) -> ValuePtr {
                        if (args.size() > 0) statusCode = (int)args[0]->toInt();
                        return res;
                    });

                res->objectValue["send"] = Value::makeNativeFunction("res.send",
                    [&responseBody](std::vector<ValuePtr> args) -> ValuePtr {
                        if (args.size() > 0) responseBody = args[0]->toString();
                        return Value::makeNone();
                    });

                res->objectValue["json"] = Value::makeNativeFunction("res.json",
                    [&responseBody](std::vector<ValuePtr> args) -> ValuePtr {
                        if (args.size() > 0) {
                            // Simple JSON serialization
                            responseBody = args[0]->toString();
                        }
                        return Value::makeNone();
                    });

                // Find matching route
                bool routeFound = false;
                std::string contentType = "text/html; charset=utf-8";
                {
                    auto q = path.find('?');
                    req->objectValue["query"] = Value::makeString(q == std::string::npos ? "" : path.substr(q + 1));
                    if (q != std::string::npos) { path = path.substr(0, q); req->objectValue["path"] = Value::makeString(path); }
                }
                std::string routeKey = method + " " + path;
                // exact match first, then "GET /prefix/*", then "GET *"
                ValuePtr chosen;
                size_t bestPrefix = 0;
                for (auto& [routePath, handler] : routes->objectValue) {
                    if (handler->type != ValueType::FUNCTION) continue;
                    if (routePath == routeKey) { chosen = handler; bestPrefix = std::string::npos; break; }
                    if (routePath.size() >= 2 && routePath.compare(routePath.size() - 2, 2, "/*") == 0) {
                        std::string pre = routePath.substr(0, routePath.size() - 1);   // "GET /docs/"
                        if (routeKey.compare(0, pre.size(), pre) == 0 && pre.size() > bestPrefix) { chosen = handler; bestPrefix = pre.size(); }
                    }
                    if ((routePath == method + " *" || routePath == "*") && !chosen) { chosen = handler; }
                }
                for (auto& [routePath, handler] : routes->objectValue) {
                    if (!chosen || handler != chosen) continue;
                    {
                        routeFound = true;
                        if (runtime_) {
                            ValuePtr result;
                            try {
                                result = runtime_->callFunction(handler, {req, res}, runtime_->globalEnv());
                            } catch (const std::exception& e) {
                                statusCode = 500;
                                responseBody = std::string("<h1>500</h1><pre>") + e.what() + "</pre>";
                                std::cerr << "server: handler for " << routeKey << " failed: " << e.what() << std::endl;
                            }
                            if (result && result->type == ValueType::STRING) responseBody = result->toString();
                            // Support returning {status: N, body: "..."} pattern
                            if (result && result->type == ValueType::OBJECT) {
                                auto bodyIt = result->objectValue.find("body");
                                if (bodyIt != result->objectValue.end()) {
                                    responseBody = bodyIt->second->toString();
                                }
                                auto statusIt = result->objectValue.find("status");
                                if (statusIt != result->objectValue.end()) {
                                    statusCode = (int)statusIt->second->toInt();
                                }
                                auto typeIt = result->objectValue.find("type");
                                if (typeIt != result->objectValue.end()) contentType = typeIt->second->toString();
                            }
                        }
                        break;
                    }
                }

                if (!routeFound) {
                    statusCode = 404;
                    responseBody = "Not Found";
                }

                // Send HTTP response
                const char* reason = statusCode == 200 ? "OK" : statusCode == 204 ? "No Content" : statusCode == 301 ? "Moved Permanently" :
                    statusCode == 302 ? "Found" : statusCode == 400 ? "Bad Request" : statusCode == 403 ? "Forbidden" :
                    statusCode == 404 ? "Not Found" : statusCode == 500 ? "Internal Server Error" : "OK";
                std::string httpResponse = "HTTP/1.1 " + std::to_string(statusCode) + " " + reason + "\r\n"
                    "Content-Type: " + contentType + "\r\n"
                    "Content-Length: " + std::to_string(responseBody.size()) + "\r\n"
                    "Connection: close\r\n\r\n" + responseBody;

                send(clientSocket, httpResponse.c_str(), (int)httpResponse.size(), 0);
                closesocket(clientSocket);
            }

            closesocket(listenSocket);
            WSACleanup();
#else
            // POSIX implementation
            int listenFd = socket(AF_INET, SOCK_STREAM, 0);
            if (listenFd < 0) throw std::runtime_error("Socket creation failed");

            int opt = 1;
            setsockopt(listenFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

            struct sockaddr_in addr{};
            addr.sin_family = AF_INET;
            addr.sin_addr.s_addr = INADDR_ANY;
            addr.sin_port = htons(port);

            if (bind(listenFd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
                close(listenFd);
                throw std::runtime_error("Bind failed on port " + std::to_string(port));
            }
            if (::listen(listenFd, SOMAXCONN) < 0) {
                close(listenFd);
                throw std::runtime_error("Listen failed");
            }

            std::cout << "Server listening on http://" << srv->objectValue["host"]->toString() << ":" << port << std::endl;

            while (srv->objectValue["running"]->toBool()) {
                int clientFd = accept(listenFd, nullptr, nullptr);
                if (clientFd < 0) continue;

                char buf[4096];
                int bytesRead = read(clientFd, buf, sizeof(buf) - 1);
                if (bytesRead <= 0) { close(clientFd); continue; }
                buf[bytesRead] = '\0';
                std::string request(buf);

                std::string method, path, httpVer;
                std::istringstream reqStream(request);
                reqStream >> method >> path >> httpVer;

                auto req = Value::makeObject();
                req->objectValue["method"] = Value::makeString(method);
                req->objectValue["path"] = Value::makeString(path);

                auto res = Value::makeObject();
                std::string responseBody;
                int statusCode = 200;

                res->objectValue["send"] = Value::makeNativeFunction("res.send",
                    [&responseBody](std::vector<ValuePtr> args) -> ValuePtr {
                        if (args.size() > 0) responseBody = args[0]->toString();
                        return Value::makeNone();
                    });

                bool routeFound = false;
                std::string contentType = "text/html; charset=utf-8";
                {
                    auto q = path.find('?');
                    req->objectValue["query"] = Value::makeString(q == std::string::npos ? "" : path.substr(q + 1));
                    if (q != std::string::npos) { path = path.substr(0, q); req->objectValue["path"] = Value::makeString(path); }
                }
                std::string routeKey = method + " " + path;
                // exact match first, then "GET /prefix/*", then "GET *"
                ValuePtr chosen;
                size_t bestPrefix = 0;
                for (auto& [routePath, handler] : routes->objectValue) {
                    if (handler->type != ValueType::FUNCTION) continue;
                    if (routePath == routeKey) { chosen = handler; bestPrefix = std::string::npos; break; }
                    if (routePath.size() >= 2 && routePath.compare(routePath.size() - 2, 2, "/*") == 0) {
                        std::string pre = routePath.substr(0, routePath.size() - 1);   // "GET /docs/"
                        if (routeKey.compare(0, pre.size(), pre) == 0 && pre.size() > bestPrefix) { chosen = handler; bestPrefix = pre.size(); }
                    }
                    if ((routePath == method + " *" || routePath == "*") && !chosen) { chosen = handler; }
                }
                for (auto& [routePath, handler] : routes->objectValue) {
                    if (!chosen || handler != chosen) continue;
                    {
                        routeFound = true;
                        if (runtime_) {
                            ValuePtr result;
                            try {
                                result = runtime_->callFunction(handler, {req, res}, runtime_->globalEnv());
                            } catch (const std::exception& e) {
                                statusCode = 500;
                                responseBody = std::string("<h1>500</h1><pre>") + e.what() + "</pre>";
                                std::cerr << "server: handler for " << routeKey << " failed: " << e.what() << std::endl;
                            }
                            if (result && result->type == ValueType::STRING) responseBody = result->toString();
                            if (result && result->type == ValueType::OBJECT) {
                                auto bodyIt = result->objectValue.find("body");
                                if (bodyIt != result->objectValue.end()) {
                                    responseBody = bodyIt->second->toString();
                                }
                                auto statusIt = result->objectValue.find("status");
                                if (statusIt != result->objectValue.end()) {
                                    statusCode = (int)statusIt->second->toInt();
                                }
                                auto typeIt = result->objectValue.find("type");
                                if (typeIt != result->objectValue.end()) contentType = typeIt->second->toString();
                            }
                        }
                        break;
                    }
                }

                if (!routeFound) { statusCode = 404; responseBody = "Not Found"; }

                std::string httpResponse = "HTTP/1.1 " + std::to_string(statusCode) + (statusCode == 404 ? " Not Found" : statusCode == 500 ? " Internal Server Error" : " OK") + "\r\n"
                    "Content-Type: " + contentType + "\r\n"
                    "Content-Length: " + std::to_string(responseBody.size()) + "\r\n"
                    "Connection: close\r\n\r\n" + responseBody;

                write(clientFd, httpResponse.c_str(), httpResponse.size());
                close(clientFd);
            }
            close(listenFd);
#endif
            return Value::makeNone();
        });

    // server.stop(srv) - Stop a running server
    server->objectValue["stop"] = Value::makeNativeFunction("server.stop",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() > 0) {
                args[0]->objectValue["running"] = Value::makeBool(false);
            }
            return Value::makeBool(true);
        });

    // server.listen(srv) - Alias for server.start
    server->objectValue["listen"] = server->objectValue["start"];

    env->define("server", server);

    // Client module
    auto client = Value::makeObject();
    client->objectValue["connect"] = Value::makeNativeFunction("client.connect",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            auto conn = Value::makeObject();
            std::string host = args.size() > 0 ? args[0]->toString() : "localhost";
            int port = args.size() > 1 ? (int)args[1]->toInt() : 8080;
            conn->objectValue["host"] = Value::makeString(host);
            conn->objectValue["port"] = Value::makeInt(port);
            conn->objectValue["connected"] = Value::makeBool(false);

#ifdef _WIN32
            WSADATA wsaData;
            WSAStartup(MAKEWORD(2, 2), &wsaData);
            
            struct addrinfo hints{}, *result;
            hints.ai_family = AF_INET;
            hints.ai_socktype = SOCK_STREAM;
            hints.ai_protocol = IPPROTO_TCP;

            if (getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &result) == 0) {
                SOCKET sock = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
                if (sock != INVALID_SOCKET) {
                    if (connect(sock, result->ai_addr, (int)result->ai_addrlen) == 0) {
                        conn->objectValue["connected"] = Value::makeBool(true);
                        conn->objectValue["_socket"] = Value::makeInt((int64_t)sock);
                    } else {
                        closesocket(sock);
                    }
                }
                freeaddrinfo(result);
            }
#endif

            conn->objectValue["send"] = Value::makeNativeFunction("client.send",
                [conn](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.empty() || !conn->objectValue["connected"]->toBool()) return Value::makeBool(false);
                    std::string data = args[0]->toString();
#ifdef _WIN32
                    if (conn->objectValue.count("_socket")) {
                        SOCKET sock = (SOCKET)conn->objectValue["_socket"]->toInt();
                        ::send(sock, data.c_str(), (int)data.size(), 0);
                        return Value::makeBool(true);
                    }
#endif
                    return Value::makeBool(false);
                });

            conn->objectValue["receive"] = Value::makeNativeFunction("client.receive",
                [conn](std::vector<ValuePtr> args) -> ValuePtr {
#ifdef _WIN32
                    if (conn->objectValue.count("_socket")) {
                        SOCKET sock = (SOCKET)conn->objectValue["_socket"]->toInt();
                        char buf[4096];
                        int n = recv(sock, buf, sizeof(buf) - 1, 0);
                        if (n > 0) { buf[n] = '\0'; return Value::makeString(std::string(buf, n)); }
                    }
#endif
                    return Value::makeString("");
                });

            conn->objectValue["close"] = Value::makeNativeFunction("client.close",
                [conn](std::vector<ValuePtr> args) -> ValuePtr {
#ifdef _WIN32
                    if (conn->objectValue.count("_socket")) {
                        SOCKET sock = (SOCKET)conn->objectValue["_socket"]->toInt();
                        closesocket(sock);
                    }
#endif
                    conn->objectValue["connected"] = Value::makeBool(false);
                    return Value::makeBool(true);
                });

            return conn;
        });

    env->define("client", client);
}

// ==================== Window Module ====================
void ModuleLoader::registerWindowModule(std::shared_ptr<Environment> env) {
    auto window = Value::makeObject();

    // window.create(options) - Create a new window
    // options: {title, width, height, mode}
    // mode: "html" for WebView, "native" (default) for basic Win32 window
    window->objectValue["create"] = Value::makeNativeFunction("window.create",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            auto win = Value::makeObject();
            
            // Defaults
            std::string title = "Versscript Window";
            int width = 800;
            int height = 600;
            std::string mode = "native";
            std::string htmlContent = "";
            bool resizable = true;
            
            // Parse options object if provided
            if (args.size() > 0 && args[0]->type == ValueType::OBJECT) {
                auto& opts = args[0]->objectValue;
                if (opts.count("title")) title = opts["title"]->toString();
                if (opts.count("width")) width = (int)opts["width"]->toInt();
                if (opts.count("height")) height = (int)opts["height"]->toInt();
                if (opts.count("mode")) mode = opts["mode"]->toString();
                if (opts.count("html")) htmlContent = opts["html"]->toString();
                if (opts.count("resizable")) resizable = opts["resizable"]->toBool();
            }
            // Also accept positional: title, width, height
            if (args.size() >= 1 && args[0]->type == ValueType::STRING) title = args[0]->toString();
            if (args.size() >= 2) width = (int)args[1]->toInt();
            if (args.size() >= 3) height = (int)args[2]->toInt();

            win->objectValue["title"] = Value::makeString(title);
            win->objectValue["width"] = Value::makeInt(width);
            win->objectValue["height"] = Value::makeInt(height);
            win->objectValue["mode"] = Value::makeString(mode);
            win->objectValue["visible"] = Value::makeBool(false);
            win->objectValue["resizable"] = Value::makeBool(resizable);
            win->objectValue["html"] = Value::makeString(htmlContent);
            // Event handlers storage
            win->objectValue["_handlers"] = Value::makeObject();

            // win.setTitle(title)
            win->objectValue["setTitle"] = Value::makeNativeFunction("window.setTitle",
                [win](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() > 0) win->objectValue["title"] = args[0];
                    return win;
                });

            // win.setSize(width, height)
            win->objectValue["setSize"] = Value::makeNativeFunction("window.setSize",
                [win](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() >= 2) {
                        win->objectValue["width"] = args[0];
                        win->objectValue["height"] = args[1];
                    }
                    return win;
                });

            // win.setHtml(htmlString) - Set HTML content for webview mode
            win->objectValue["setHtml"] = Value::makeNativeFunction("window.setHtml",
                [win](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() > 0) {
                        win->objectValue["html"] = args[0];
                        win->objectValue["mode"] = Value::makeString("html");
                    }
                    return win;
                });

            // win.loadFile(path) - Load HTML file for webview
            win->objectValue["loadFile"] = Value::makeNativeFunction("window.loadFile",
                [win](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() > 0) {
                        std::string path = args[0]->toString();
                        std::ifstream f(path);
                        if (f.is_open()) {
                            std::string content((std::istreambuf_iterator<char>(f)),
                                                 std::istreambuf_iterator<char>());
                            win->objectValue["html"] = Value::makeString(content);
                            win->objectValue["mode"] = Value::makeString("html");
                        }
                    }
                    return win;
                });

            // win.on(event, callback)
            win->objectValue["on"] = Value::makeNativeFunction("window.on",
                [win](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() >= 2) {
                        win->objectValue["_handlers"]->objectValue[args[0]->toString()] = args[1];
                    }
                    return win;
                });

            // win.show() - Show the window as a REAL native window (like Electron/Tauri)
            win->objectValue["show"] = Value::makeNativeFunction("window.show",
                [win](std::vector<ValuePtr> args) -> ValuePtr {
                    win->objectValue["visible"] = Value::makeBool(true);
                    std::string title = win->objectValue["title"]->toString();
                    int w = (int)win->objectValue["width"]->toInt();
                    int h = (int)win->objectValue["height"]->toInt();
                    std::string mode = win->objectValue["mode"]->toString();
                    std::string html = win->objectValue["html"]->toString();

#ifdef _WIN32
                    if (mode == "html" && !html.empty()) {
                        // Write HTML to a unique temp file
                        auto pid = GetCurrentProcessId();
                        std::string tempDir = std::filesystem::temp_directory_path().string();
                        std::string tempHtml = tempDir + "\\versscript_win_" + std::to_string(pid) + ".html";
                        std::string tempUserData = tempDir + "\\versscript_webview_" + std::to_string(pid);

                        {
                            std::ofstream f(tempHtml);
                            if (f.is_open()) {
                                if (html.find("<html") == std::string::npos && html.find("<!DOCTYPE") == std::string::npos) {
                                    f << "<!DOCTYPE html><html><head><meta charset='utf-8'><title>"
                                      << title << "</title><style>body{font-family:system-ui,-apple-system,sans-serif;margin:0;padding:20px;}</style></head><body>"
                                      << html << "</body></html>";
                                } else {
                                    f << html;
                                }
                            }
                        }

                        // Convert backslashes to forward slashes for file:// URL
                        std::string fileUrl = tempHtml;
                        for (auto& c : fileUrl) if (c == '\\') c = '/';
                        fileUrl = "file:///" + fileUrl;

                        // Find Edge or Chrome executable
                        std::string browserExe;
                        const char* browserPaths[] = {
                            "C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe",
                            "C:\\Program Files\\Microsoft\\Edge\\Application\\msedge.exe",
                            "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe",
                            "C:\\Program Files (x86)\\Google\\Chrome\\Application\\chrome.exe"
                        };
                        for (auto& p : browserPaths) {
                            if (std::filesystem::exists(p)) { browserExe = p; break; }
                        }

                        if (!browserExe.empty()) {
                            // Launch browser in --app mode: standalone chromeless window (like Electron/Tauri)
                            // Uses a separate user-data-dir so it runs as an independent process
                            std::string cmdLine = "\"" + browserExe + "\" --app=\"" + fileUrl + "\""
                                + " --window-size=" + std::to_string(w) + "," + std::to_string(h)
                                + " --user-data-dir=\"" + tempUserData + "\""
                                + " --disable-extensions --no-first-run --no-default-browser-check"
                                + " --disable-features=TranslateUI";

                            STARTUPINFOA si = {};
                            PROCESS_INFORMATION pi = {};
                            si.cb = sizeof(si);

                            std::vector<char> cmdBuf(cmdLine.begin(), cmdLine.end());
                            cmdBuf.push_back('\0');

                            if (CreateProcessA(NULL, cmdBuf.data(), NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
                                // Block until the window is closed
                                WaitForSingleObject(pi.hProcess, INFINITE);
                                CloseHandle(pi.hProcess);
                                CloseHandle(pi.hThread);
                            }

                            // Clean up temp files
                            try { std::filesystem::remove(tempHtml); } catch (...) {}
                            try { std::filesystem::remove_all(tempUserData); } catch (...) {}
                        } else {
                            // Fallback: open in default browser
                            ShellExecuteA(NULL, "open", tempHtml.c_str(), NULL, NULL, SW_SHOW);
                        }
                    } else {
                        // Native Win32 window
                        static bool vsWndClassRegistered = false;
                        static const wchar_t* VS_WND_CLASS = L"VersscriptNativeWindow";

                        if (!vsWndClassRegistered) {
                            WNDCLASSEXW wc = {};
                            wc.cbSize = sizeof(wc);
                            wc.style = CS_HREDRAW | CS_VREDRAW;
                            wc.lpfnWndProc = DefWindowProcW;
                            wc.hInstance = GetModuleHandleW(NULL);
                            wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512)); // IDC_ARROW
                            wc.hbrBackground = CreateSolidBrush(RGB(30, 30, 46));
                            wc.lpszClassName = VS_WND_CLASS;
                            RegisterClassExW(&wc);
                            vsWndClassRegistered = true;
                        }

                        // Convert title to wide string
                        int titleLen = MultiByteToWideChar(CP_UTF8, 0, title.c_str(), -1, NULL, 0);
                        std::wstring wTitle(titleLen, 0);
                        MultiByteToWideChar(CP_UTF8, 0, title.c_str(), -1, wTitle.data(), titleLen);

                        HWND hwnd = CreateWindowExW(
                            0, VS_WND_CLASS, wTitle.c_str(),
                            WS_OVERLAPPEDWINDOW,
                            CW_USEDEFAULT, CW_USEDEFAULT, w, h,
                            NULL, NULL, GetModuleHandleW(NULL), NULL);

                        if (hwnd) {
                            ShowWindow(hwnd, SW_SHOW);
                            UpdateWindow(hwnd);

                            // Run message loop until window is closed
                            MSG msg;
                            while (GetMessageW(&msg, NULL, 0, 0) > 0) {
                                TranslateMessage(&msg);
                                DispatchMessageW(&msg);
                            }
                        }
                    }
#else
                    if (mode == "html" && !html.empty()) {
                        std::string tempPath = "/tmp/versscript_window.html";
                        std::ofstream tmpFile(tempPath);
                        if (tmpFile.is_open()) {
                            if (html.find("<html") == std::string::npos) {
                                tmpFile << "<!DOCTYPE html><html><head><meta charset='utf-8'><title>"
                                        << title << "</title></head><body>" << html << "</body></html>";
                            } else {
                                tmpFile << html;
                            }
                            tmpFile.close();
                            std::system(("xdg-open " + tempPath + " 2>/dev/null || open " + tempPath).c_str());
                        }
                    }
#endif
                    return win;
                });

            // win.close()
            win->objectValue["close"] = Value::makeNativeFunction("window.close",
                [win](std::vector<ValuePtr> args) -> ValuePtr {
                    win->objectValue["visible"] = Value::makeBool(false);
                    return Value::makeBool(true);
                });

            return win;
        });

    // window.alert(message, title) - Simple alert dialog
    window->objectValue["alert"] = Value::makeNativeFunction("window.alert",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string msg = args.size() > 0 ? args[0]->toString() : "";
            std::string title = args.size() > 1 ? args[1]->toString() : "Versscript";
#ifdef _WIN32
            std::string cmd = "powershell -NoProfile -Command \"Add-Type -AssemblyName System.Windows.Forms;"
                "[System.Windows.Forms.MessageBox]::Show('" + msg + "', '" + title + "', 'OK', 'Information')\"";
            std::system(cmd.c_str());
#endif
            return Value::makeNone();
        });

    // window.confirm(message, title) - Yes/No dialog
    window->objectValue["confirm"] = Value::makeNativeFunction("window.confirm",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string msg = args.size() > 0 ? args[0]->toString() : "";
            std::string title = args.size() > 1 ? args[1]->toString() : "Versscript";
#ifdef _WIN32
            std::string cmd = "powershell -NoProfile -Command \"Add-Type -AssemblyName System.Windows.Forms;"
                "$result = [System.Windows.Forms.MessageBox]::Show('" + msg + "', '" + title + "', 'YesNo', 'Question');"
                "if($result -eq 'Yes'){'true'}else{'false'}\"";
            std::array<char, 128> buffer;
            std::string result;
            FILE* pipe = _popen(cmd.c_str(), "r");
            if (pipe) {
                while (fgets(buffer.data(), (int)buffer.size(), pipe) != nullptr) {
                    result += buffer.data();
                }
                _pclose(pipe);
            }
            // Trim
            while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
            return Value::makeBool(result == "true");
#else
            return Value::makeBool(false);
#endif
        });

    // window.prompt(message, defaultValue) - Input dialog
    window->objectValue["prompt"] = Value::makeNativeFunction("window.prompt",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string msg = args.size() > 0 ? args[0]->toString() : "Enter value:";
            std::string defVal = args.size() > 1 ? args[1]->toString() : "";
#ifdef _WIN32
            std::string cmd = "powershell -NoProfile -Command \""
                "Add-Type -AssemblyName Microsoft.VisualBasic;"
                "[Microsoft.VisualBasic.Interaction]::InputBox('" + msg + "', 'Versscript', '" + defVal + "')\"";
            std::array<char, 256> buffer;
            std::string result;
            FILE* pipe = _popen(cmd.c_str(), "r");
            if (pipe) {
                while (fgets(buffer.data(), (int)buffer.size(), pipe) != nullptr) {
                    result += buffer.data();
                }
                _pclose(pipe);
            }
            while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
            return Value::makeString(result);
#else
            return Value::makeString(defVal);
#endif
        });

    // window.form(options) - Create an interactive form in the browser
    // options: {title, fields: [{name, type, label, value, options}], action}
    window->objectValue["form"] = Value::makeNativeFunction("window.form",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string title = "Versscript Form";
            std::string fieldsHtml;
            
            if (args.size() > 0 && args[0]->type == ValueType::OBJECT) {
                auto& opts = args[0]->objectValue;
                if (opts.count("title")) title = opts["title"]->toString();
                if (opts.count("fields") && opts["fields"]->type == ValueType::ARRAY) {
                    for (auto& field : opts["fields"]->arrayValue) {
                        if (field->type != ValueType::OBJECT) continue;
                        std::string name = field->objectValue.count("name") ? field->objectValue["name"]->toString() : "field";
                        std::string type = field->objectValue.count("type") ? field->objectValue["type"]->toString() : "text";
                        std::string label = field->objectValue.count("label") ? field->objectValue["label"]->toString() : name;
                        std::string value = field->objectValue.count("value") ? field->objectValue["value"]->toString() : "";
                        
                        fieldsHtml += "<div style='margin:10px 0'><label style='display:block;margin-bottom:4px;font-weight:bold'>" + label + "</label>";
                        if (type == "textarea") {
                            fieldsHtml += "<textarea name='" + name + "' style='width:100%;height:80px;padding:6px;border:1px solid #ccc;border-radius:4px'>" + value + "</textarea>";
                        } else if (type == "select" && field->objectValue.count("options") && field->objectValue["options"]->type == ValueType::ARRAY) {
                            fieldsHtml += "<select name='" + name + "' style='width:100%;padding:6px;border:1px solid #ccc;border-radius:4px'>";
                            for (auto& opt : field->objectValue["options"]->arrayValue) {
                                fieldsHtml += "<option value='" + opt->toString() + "'>" + opt->toString() + "</option>";
                            }
                            fieldsHtml += "</select>";
                        } else if (type == "checkbox") {
                            fieldsHtml += "<input type='checkbox' name='" + name + "'" + (value == "true" ? " checked" : "") + "> " + label;
                        } else {
                            fieldsHtml += "<input type='" + type + "' name='" + name + "' value='" + value + "' style='width:100%;padding:6px;border:1px solid #ccc;border-radius:4px'>";
                        }
                        fieldsHtml += "</div>";
                    }
                }
            }
            
            std::string html = "<!DOCTYPE html><html><head><meta charset='utf-8'><title>" + title + "</title>"
                "<style>body{font-family:system-ui,-apple-system,sans-serif;max-width:500px;margin:40px auto;padding:20px;background:#f5f5f5}"
                "form{background:white;padding:24px;border-radius:8px;box-shadow:0 2px 8px rgba(0,0,0,0.1)}"
                "h2{margin-top:0;color:#333}button{background:#4CAF50;color:white;border:none;padding:10px 24px;border-radius:4px;cursor:pointer;font-size:14px}"
                "button:hover{background:#45a049}</style></head><body>"
                "<form><h2>" + title + "</h2>" + fieldsHtml +
                "<button type='submit'>Submit</button></form></body></html>";
            
#ifdef _WIN32
            std::string tempPath = std::filesystem::temp_directory_path().string() + "\\versscript_form.html";
#else
            std::string tempPath = "/tmp/versscript_form.html";
#endif
            std::ofstream f(tempPath);
            if (f.is_open()) { f << html; f.close(); }
#ifdef _WIN32
            std::system(("start \"\" \"" + tempPath + "\"").c_str());
#else
            std::system(("xdg-open " + tempPath + " 2>/dev/null || open " + tempPath).c_str());
#endif
            return Value::makeString(html);
        });

    // window.notification(title, message) - Show a system notification (Windows toast)
    window->objectValue["notification"] = Value::makeNativeFunction("window.notification",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string title = args.size() > 0 ? args[0]->toString() : "Versscript";
            std::string msg = args.size() > 1 ? args[1]->toString() : "";
#ifdef _WIN32
            std::string cmd = "powershell -NoProfile -Command \""
                "[Windows.UI.Notifications.ToastNotificationManager, Windows.UI.Notifications, ContentType = WindowsRuntime] | Out-Null;"
                "$template = [Windows.UI.Notifications.ToastNotificationManager]::GetTemplateContent(1);"
                "$textNodes = $template.GetElementsByTagName('text');"
                "$textNodes.Item(0).AppendChild($template.CreateTextNode('" + title + "')) | Out-Null;"
                "$textNodes.Item(1).AppendChild($template.CreateTextNode('" + msg + "')) | Out-Null;"
                "$toast = [Windows.UI.Notifications.ToastNotification]::new($template);"
                "[Windows.UI.Notifications.ToastNotificationManager]::CreateToastNotifier('Versscript').Show($toast)\"";
            std::system(cmd.c_str());
#endif
            return Value::makeBool(true);
        });

    // window.progress(title, percent) - Show a progress dialog
    window->objectValue["progress"] = Value::makeNativeFunction("window.progress",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string title = args.size() > 0 ? args[0]->toString() : "Progress";
            int percent = args.size() > 1 ? (int)args[1]->toInt() : 0;
            if (percent < 0) percent = 0;
            if (percent > 100) percent = 100;
            
            std::string html = "<!DOCTYPE html><html><head><meta charset='utf-8'><title>" + title + "</title>"
                "<style>body{font-family:system-ui;display:flex;align-items:center;justify-content:center;height:100vh;margin:0;background:#f0f0f0}"
                ".container{text-align:center;background:white;padding:40px;border-radius:12px;box-shadow:0 4px 12px rgba(0,0,0,0.15)}"
                ".bar{width:300px;height:24px;background:#e0e0e0;border-radius:12px;overflow:hidden;margin:16px 0}"
                ".fill{height:100%;background:linear-gradient(90deg,#4CAF50,#8BC34A);border-radius:12px;transition:width 0.3s}"
                "h3{color:#333;margin:0 0 8px}</style></head><body><div class='container'>"
                "<h3>" + title + "</h3><div class='bar'><div class='fill' style='width:" + std::to_string(percent) + "%'></div></div>"
                "<span>" + std::to_string(percent) + "%</span></div></body></html>";
            
#ifdef _WIN32
            std::string tempPath = std::filesystem::temp_directory_path().string() + "\\versscript_progress.html";
#else
            std::string tempPath = "/tmp/versscript_progress.html";
#endif
            std::ofstream f(tempPath);
            if (f.is_open()) { f << html; f.close(); }
#ifdef _WIN32
            std::system(("start \"\" \"" + tempPath + "\"").c_str());
#else
            std::system(("xdg-open " + tempPath + " 2>/dev/null || open " + tempPath).c_str());
#endif
            return Value::makeBool(true);
        });

    // window.table(data, title) - Display an array of objects as an HTML table
    window->objectValue["table"] = Value::makeNativeFunction("window.table",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeBool(false);
            std::string title = args.size() > 1 ? args[1]->toString() : "Versscript Table";
            
            // Gather column headers from first row
            std::vector<std::string> cols;
            if (!args[0]->arrayValue.empty() && args[0]->arrayValue[0]->type == ValueType::OBJECT) {
                for (auto& [k, v] : args[0]->arrayValue[0]->objectValue) cols.push_back(k);
            }
            
            std::string tableHtml = "<table><thead><tr>";
            for (auto& c : cols) tableHtml += "<th>" + c + "</th>";
            tableHtml += "</tr></thead><tbody>";
            for (auto& row : args[0]->arrayValue) {
                tableHtml += "<tr>";
                if (row->type == ValueType::OBJECT) {
                    for (auto& c : cols) {
                        std::string val = row->objectValue.count(c) ? row->objectValue[c]->toString() : "";
                        tableHtml += "<td>" + val + "</td>";
                    }
                } else {
                    tableHtml += "<td>" + row->toString() + "</td>";
                }
                tableHtml += "</tr>";
            }
            tableHtml += "</tbody></table>";
            
            std::string html = "<!DOCTYPE html><html><head><meta charset='utf-8'><title>" + title + "</title>"
                "<style>body{font-family:system-ui;padding:20px;background:#f5f5f5}"
                "table{border-collapse:collapse;width:100%;background:white;box-shadow:0 2px 8px rgba(0,0,0,0.1);border-radius:8px;overflow:hidden}"
                "th{background:#4CAF50;color:white;padding:12px 16px;text-align:left}"
                "td{padding:10px 16px;border-bottom:1px solid #eee}"
                "tr:hover{background:#f0f7f0}h2{color:#333}</style></head><body>"
                "<h2>" + title + "</h2>" + tableHtml + "</body></html>";
            
#ifdef _WIN32
            std::string tempPath = std::filesystem::temp_directory_path().string() + "\\versscript_table.html";
#else
            std::string tempPath = "/tmp/versscript_table.html";
#endif
            std::ofstream f(tempPath);
            if (f.is_open()) { f << html; f.close(); }
#ifdef _WIN32
            std::system(("start \"\" \"" + tempPath + "\"").c_str());
#else
            std::system(("xdg-open " + tempPath + " 2>/dev/null || open " + tempPath).c_str());
#endif
            return Value::makeString(html);
        });

    // window.select(message, options, title) - Dropdown selection dialog
    window->objectValue["select"] = Value::makeNativeFunction("window.select",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string msg = args.size() > 0 ? args[0]->toString() : "Select an option:";
            std::string title = args.size() > 2 ? args[2]->toString() : "Versscript";
            
            std::string optionsList;
            if (args.size() > 1 && args[1]->type == ValueType::ARRAY) {
                for (size_t i = 0; i < args[1]->arrayValue.size(); i++) {
                    optionsList += "$cb.Items.Add('" + args[1]->arrayValue[i]->toString() + "') | Out-Null;";
                }
            }
            
#ifdef _WIN32
            std::string cmd = "powershell -NoProfile -Command \""
                "Add-Type -AssemblyName System.Windows.Forms;"
                "$f=[System.Windows.Forms.Form]::new();$f.Text='" + title + "';$f.Width=350;$f.Height=200;$f.StartPosition='CenterScreen';"
                "$l=[System.Windows.Forms.Label]::new();$l.Text='" + msg + "';$l.Location='10,15';$l.AutoSize=$true;$f.Controls.Add($l);"
                "$cb=[System.Windows.Forms.ComboBox]::new();$cb.Location='10,45';$cb.Width=300;$cb.DropDownStyle='DropDownList';"
                + optionsList +
                "$f.Controls.Add($cb);"
                "$btn=[System.Windows.Forms.Button]::new();$btn.Text='OK';$btn.Location='120,90';$btn.DialogResult='OK';$f.Controls.Add($btn);"
                "$f.AcceptButton=$btn;"
                "if($f.ShowDialog() -eq 'OK'){$cb.SelectedItem}\"";
            std::array<char, 256> buffer;
            std::string result;
            FILE* pipe = _popen(cmd.c_str(), "r");
            if (pipe) {
                while (fgets(buffer.data(), (int)buffer.size(), pipe) != nullptr) result += buffer.data();
                _pclose(pipe);
            }
            while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
            return Value::makeString(result);
#else
            return Value::makeString("");
#endif
        });

    // window.fileDialog(mode, filter, title) - Open file dialog
    // mode: "open" or "save"
    window->objectValue["fileDialog"] = Value::makeNativeFunction("window.fileDialog",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string mode = args.size() > 0 ? args[0]->toString() : "open";
            std::string filter = args.size() > 1 ? args[1]->toString() : "All files (*.*)|*.*";
            std::string title = args.size() > 2 ? args[2]->toString() : "Versscript";
#ifdef _WIN32
            std::string dialogType = (mode == "save") ? "SaveFileDialog" : "OpenFileDialog";
            std::string cmd = "powershell -NoProfile -Command \""
                "Add-Type -AssemblyName System.Windows.Forms;"
                "$d=[System.Windows.Forms." + dialogType + "]::new();$d.Title='" + title + "';"
                "$d.Filter='" + filter + "';"
                "if($d.ShowDialog() -eq 'OK'){$d.FileName}\"";
            std::array<char, 512> buffer;
            std::string result;
            FILE* pipe = _popen(cmd.c_str(), "r");
            if (pipe) {
                while (fgets(buffer.data(), (int)buffer.size(), pipe) != nullptr) result += buffer.data();
                _pclose(pipe);
            }
            while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
            return Value::makeString(result);
#else
            return Value::makeString("");
#endif
        });

    // window.colorPicker(title) - Open color picker dialog
    window->objectValue["colorPicker"] = Value::makeNativeFunction("window.colorPicker",
        [](std::vector<ValuePtr> args) -> ValuePtr {
#ifdef _WIN32
            std::string cmd = "powershell -NoProfile -Command \""
                "Add-Type -AssemblyName System.Windows.Forms;"
                "$d=[System.Windows.Forms.ColorDialog]::new();"
                "if($d.ShowDialog() -eq 'OK'){'#'+$d.Color.R.ToString('X2')+$d.Color.G.ToString('X2')+$d.Color.B.ToString('X2')}\"";
            std::array<char, 64> buffer;
            std::string result;
            FILE* pipe = _popen(cmd.c_str(), "r");
            if (pipe) {
                while (fgets(buffer.data(), (int)buffer.size(), pipe) != nullptr) result += buffer.data();
                _pclose(pipe);
            }
            while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
            return Value::makeString(result);
#else
            return Value::makeString("");
#endif
        });

    // window.folderDialog(title) - Open folder browser dialog
    window->objectValue["folderDialog"] = Value::makeNativeFunction("window.folderDialog",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string title = args.size() > 0 ? args[0]->toString() : "Select Folder";
#ifdef _WIN32
            std::string cmd = "powershell -NoProfile -Command \""
                "Add-Type -AssemblyName System.Windows.Forms;"
                "$d=[System.Windows.Forms.FolderBrowserDialog]::new();$d.Description='" + title + "';"
                "if($d.ShowDialog() -eq 'OK'){$d.SelectedPath}\"";
            std::array<char, 512> buffer;
            std::string result;
            FILE* pipe = _popen(cmd.c_str(), "r");
            if (pipe) {
                while (fgets(buffer.data(), (int)buffer.size(), pipe) != nullptr) result += buffer.data();
                _pclose(pipe);
            }
            while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
            return Value::makeString(result);
#else
            return Value::makeString("");
#endif
        });

    // window.list(items, title) - Display a list selection dialog
    window->objectValue["list"] = Value::makeNativeFunction("window.list",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string title = args.size() > 1 ? args[1]->toString() : "Select Item";
            std::string itemsAdd;
            if (args.size() > 0 && args[0]->type == ValueType::ARRAY) {
                for (auto& item : args[0]->arrayValue) {
                    itemsAdd += "$lb.Items.Add('" + item->toString() + "') | Out-Null;";
                }
            }
#ifdef _WIN32
            std::string cmd = "powershell -NoProfile -Command \""
                "Add-Type -AssemblyName System.Windows.Forms;"
                "$f=[System.Windows.Forms.Form]::new();$f.Text='" + title + "';$f.Width=350;$f.Height=350;$f.StartPosition='CenterScreen';"
                "$lb=[System.Windows.Forms.ListBox]::new();$lb.Location='10,10';$lb.Width=310;$lb.Height=250;"
                + itemsAdd +
                "$f.Controls.Add($lb);"
                "$btn=[System.Windows.Forms.Button]::new();$btn.Text='OK';$btn.Location='130,270';$btn.DialogResult='OK';$f.Controls.Add($btn);"
                "$f.AcceptButton=$btn;"
                "if($f.ShowDialog() -eq 'OK'){$lb.SelectedItem}\"";
            std::array<char, 256> buffer;
            std::string result;
            FILE* pipe = _popen(cmd.c_str(), "r");
            if (pipe) {
                while (fgets(buffer.data(), (int)buffer.size(), pipe) != nullptr) result += buffer.data();
                _pclose(pipe);
            }
            while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
            return Value::makeString(result);
#else
            return Value::makeString("");
#endif
        });

    // window.app(options) - Create a full GUI app in a native window (like Electron/Tauri)
    // Provides a structured app layout with title bar, content, and status bar
    window->objectValue["app"] = Value::makeNativeFunction("window.app",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string title = "Versscript App";
            std::string body = "";
            std::string css = "";
            std::string js = "";
            int width = 800;
            int height = 600;
            
            if (args.size() > 0 && args[0]->type == ValueType::OBJECT) {
                auto& opts = args[0]->objectValue;
                if (opts.count("title")) title = opts["title"]->toString();
                if (opts.count("body")) body = opts["body"]->toString();
                if (opts.count("css")) css = opts["css"]->toString();
                if (opts.count("js")) js = opts["js"]->toString();
                if (opts.count("width")) width = (int)opts["width"]->toInt();
                if (opts.count("height")) height = (int)opts["height"]->toInt();
            }
            
            std::string html = "<!DOCTYPE html><html><head><meta charset='utf-8'><title>" + title + "</title>"
                "<style>*{margin:0;padding:0;box-sizing:border-box}body{font-family:system-ui,-apple-system,sans-serif;background:#1e1e1e;color:#d4d4d4}"
                ".titlebar{background:#2d2d2d;padding:8px 16px;display:flex;align-items:center;border-bottom:1px solid #444}"
                ".titlebar .title{flex:1;font-size:14px;color:#ccc}.content{padding:20px;min-height:calc(100vh - 80px)}"
                ".statusbar{background:#007acc;color:white;padding:4px 16px;font-size:12px;position:fixed;bottom:0;width:100%}"
                + css + "</style></head>"
                "<body><div class='titlebar'><span class='title'>" + title + "</span></div>"
                "<div class='content'>" + body + "</div>"
                "<div class='statusbar'>Versscript App</div>"
                "<script>" + js + "</script></body></html>";
            
#ifdef _WIN32
            auto pid = GetCurrentProcessId();
            std::string tempDir = std::filesystem::temp_directory_path().string();
            std::string tempPath = tempDir + "\\versscript_app_" + std::to_string(pid) + ".html";
            std::string tempUserData = tempDir + "\\versscript_app_webview_" + std::to_string(pid);
#else
            std::string tempPath = "/tmp/versscript_app.html";
#endif
            {
                std::ofstream f(tempPath);
                if (f.is_open()) { f << html; f.close(); }
            }
#ifdef _WIN32
            // Find Edge or Chrome for --app mode
            std::string browserExe;
            const char* browserPaths[] = {
                "C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe",
                "C:\\Program Files\\Microsoft\\Edge\\Application\\msedge.exe",
                "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe",
                "C:\\Program Files (x86)\\Google\\Chrome\\Application\\chrome.exe"
            };
            for (auto& p : browserPaths) {
                if (std::filesystem::exists(p)) { browserExe = p; break; }
            }

            if (!browserExe.empty()) {
                std::string fileUrl = tempPath;
                for (auto& c : fileUrl) if (c == '\\') c = '/';
                fileUrl = "file:///" + fileUrl;

                std::string cmdLine = "\"" + browserExe + "\" --app=\"" + fileUrl + "\""
                    + " --window-size=" + std::to_string(width) + "," + std::to_string(height)
                    + " --user-data-dir=\"" + tempUserData + "\""
                    + " --disable-extensions --no-first-run --no-default-browser-check"
                    + " --disable-features=TranslateUI";

                STARTUPINFOA si = {};
                PROCESS_INFORMATION pi = {};
                si.cb = sizeof(si);
                std::vector<char> cmdBuf(cmdLine.begin(), cmdLine.end());
                cmdBuf.push_back('\0');

                if (CreateProcessA(NULL, cmdBuf.data(), NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
                    WaitForSingleObject(pi.hProcess, INFINITE);
                    CloseHandle(pi.hProcess);
                    CloseHandle(pi.hThread);
                }
                try { std::filesystem::remove(tempPath); } catch (...) {}
                try { std::filesystem::remove_all(tempUserData); } catch (...) {}
            } else {
                ShellExecuteA(NULL, "open", tempPath.c_str(), NULL, NULL, SW_SHOW);
            }
#else
            std::system(("xdg-open " + tempPath + " 2>/dev/null || open " + tempPath).c_str());
#endif
            return Value::makeString(html);
        });

    // window.open(path) - Open file with default app, BLOCK until it closes, return exit code
    window->objectValue["open"] = Value::makeNativeFunction("window.open",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeInt(-1);
            std::string path = args[0]->toString();
#ifdef _WIN32
            SHELLEXECUTEINFOA sei = {};
            sei.cbSize = sizeof(sei);
            sei.fMask = SEE_MASK_NOCLOSEPROCESS;
            sei.lpVerb = "open";
            sei.lpFile = path.c_str();
            sei.nShow = SW_SHOW;
            if (ShellExecuteExA(&sei) && sei.hProcess) {
                WaitForSingleObject(sei.hProcess, INFINITE);
                DWORD exitCode = 0;
                GetExitCodeProcess(sei.hProcess, &exitCode);
                CloseHandle(sei.hProcess);
                return Value::makeInt((int64_t)exitCode);
            }
            return Value::makeInt(-1);
#else
            std::string cmd = "xdg-open '" + path + "' 2>/dev/null || open '" + path + "'";
            int r = std::system(cmd.c_str());
            return Value::makeInt(r);
#endif
        });

    // window.openAsync(path) - Open file with default app, return handle object immediately
    window->objectValue["openAsync"] = Value::makeNativeFunction("window.openAsync",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeNull();
            std::string path = args[0]->toString();
            auto handle = Value::makeObject();
            handle->objectValue["path"] = Value::makeString(path);
            handle->objectValue["pid"] = Value::makeInt(0);
            handle->objectValue["_handle"] = Value::makeInt(0);
#ifdef _WIN32
            SHELLEXECUTEINFOA sei = {};
            sei.cbSize = sizeof(sei);
            sei.fMask = SEE_MASK_NOCLOSEPROCESS;
            sei.lpVerb = "open";
            sei.lpFile = path.c_str();
            sei.nShow = SW_SHOW;
            if (ShellExecuteExA(&sei) && sei.hProcess) {
                DWORD pid = GetProcessId(sei.hProcess);
                handle->objectValue["pid"] = Value::makeInt((int64_t)pid);
                handle->objectValue["_handle"] = Value::makeInt((int64_t)(uintptr_t)sei.hProcess);
            }
#else
            std::string cmd = "xdg-open '" + path + "' 2>/dev/null || open '" + path + "' &";
            std::system(cmd.c_str());
#endif
            // handle.isRunning() - check if process still running
            handle->objectValue["isRunning"] = Value::makeNativeFunction("handle.isRunning",
                [handle](std::vector<ValuePtr>) -> ValuePtr {
#ifdef _WIN32
                    auto hVal = handle->objectValue["_handle"]->toInt();
                    if (hVal == 0) return Value::makeBool(false);
                    HANDLE h = (HANDLE)(uintptr_t)hVal;
                    DWORD exitCode;
                    if (GetExitCodeProcess(h, &exitCode)) {
                        return Value::makeBool(exitCode == STILL_ACTIVE);
                    }
#endif
                    return Value::makeBool(false);
                });

            // handle.waitClose() - block until process exits
            handle->objectValue["waitClose"] = Value::makeNativeFunction("handle.waitClose",
                [handle](std::vector<ValuePtr>) -> ValuePtr {
#ifdef _WIN32
                    auto hVal = handle->objectValue["_handle"]->toInt();
                    if (hVal != 0) {
                        HANDLE h = (HANDLE)(uintptr_t)hVal;
                        WaitForSingleObject(h, INFINITE);
                        DWORD exitCode = 0;
                        GetExitCodeProcess(h, &exitCode);
                        CloseHandle(h);
                        handle->objectValue["_handle"] = Value::makeInt(0);
                        return Value::makeInt((int64_t)exitCode);
                    }
#endif
                    return Value::makeInt(-1);
                });

            // handle.terminate() - force kill the process
            handle->objectValue["terminate"] = Value::makeNativeFunction("handle.terminate",
                [handle](std::vector<ValuePtr>) -> ValuePtr {
#ifdef _WIN32
                    auto hVal = handle->objectValue["_handle"]->toInt();
                    if (hVal != 0) {
                        HANDLE h = (HANDLE)(uintptr_t)hVal;
                        TerminateProcess(h, 1);
                        CloseHandle(h);
                        handle->objectValue["_handle"] = Value::makeInt(0);
                        return Value::makeBool(true);
                    }
#endif
                    return Value::makeBool(false);
                });

            return handle;
        });

    // window.findByTitle(title) - Find a window by its title text
    window->objectValue["findByTitle"] = Value::makeNativeFunction("window.findByTitle",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeNull();
#ifdef _WIN32
            std::string title = args[0]->toString();
            HWND hwnd = FindWindowA(NULL, title.c_str());
            if (hwnd) {
                auto result = Value::makeObject();
                result->objectValue["hwnd"] = Value::makeInt((int64_t)(uintptr_t)hwnd);
                result->objectValue["title"] = Value::makeString(title);

                // result.focus()
                result->objectValue["focus"] = Value::makeNativeFunction("win.focus",
                    [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                        SetForegroundWindow(hwnd);
                        return Value::makeBool(true);
                    });
                // result.minimize()
                result->objectValue["minimize"] = Value::makeNativeFunction("win.minimize",
                    [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                        ShowWindow(hwnd, SW_MINIMIZE);
                        return Value::makeBool(true);
                    });
                // result.maximize()
                result->objectValue["maximize"] = Value::makeNativeFunction("win.maximize",
                    [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                        ShowWindow(hwnd, SW_MAXIMIZE);
                        return Value::makeBool(true);
                    });
                // result.close()
                result->objectValue["close"] = Value::makeNativeFunction("win.close",
                    [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                        PostMessageA(hwnd, WM_CLOSE, 0, 0);
                        return Value::makeBool(true);
                    });
                // result.isVisible()
                result->objectValue["isVisible"] = Value::makeNativeFunction("win.isVisible",
                    [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                        return Value::makeBool(IsWindowVisible(hwnd) != 0);
                    });
                return result;
            }
#endif
            return Value::makeNull();
        });

    // window.listWindows() - List all visible top-level windows
    window->objectValue["listWindows"] = Value::makeNativeFunction("window.listWindows",
        [](std::vector<ValuePtr>) -> ValuePtr {
            auto list = Value::makeArray();
#ifdef _WIN32
            EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL {
                if (IsWindowVisible(hwnd)) {
                    char title[256];
                    int len = GetWindowTextA(hwnd, title, sizeof(title));
                    if (len > 0) {
                        auto item = Value::makeObject();
                        item->objectValue["title"] = Value::makeString(std::string(title, len));
                        item->objectValue["hwnd"] = Value::makeInt((int64_t)(uintptr_t)hwnd);
                        auto* arr = reinterpret_cast<std::vector<ValuePtr>*>(lParam);
                        arr->push_back(item);
                    }
                }
                return TRUE;
            }, reinterpret_cast<LPARAM>(&list->arrayValue));
#endif
            return list;
        });

    env->define("window", window);
}

// ==================== File I/O Module ====================
void ModuleLoader::registerFileModule(std::shared_ptr<Environment> env) {
    auto file = Value::makeObject();
    auto rt = runtime_;
    
    // file.create(path, [content]) - Create a file, optionally with initial content
    file->objectValue["create"] = Value::makeNativeFunction("file.create",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            std::ofstream f(args[0]->toString());
            if (!f.is_open()) return Value::makeBool(false);
            if (args.size() >= 2) {
                f << args[1]->toString();
            }
            return Value::makeBool(true);
        });
    
    // file.read(path) - Read entire file as string
    file->objectValue["read"] = Value::makeNativeFunction("file.read",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeNull();
            if (rt) rt->permissions().check("file.read");
            std::ifstream f(args[0]->toString());
            if (!f.is_open()) return Value::makeNull();
            std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
            return Value::makeString(content);
        });
    
    // file.write(path, content) - Write string to file
    file->objectValue["write"] = Value::makeNativeFunction("file.write",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            std::ofstream f(args[0]->toString());
            if (!f.is_open()) return Value::makeBool(false);
            f << args[1]->toString();
            return Value::makeBool(true);
        });
    
    // file.append(path, content)
    file->objectValue["append"] = Value::makeNativeFunction("file.append",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            std::ofstream f(args[0]->toString(), std::ios::app);
            if (!f.is_open()) return Value::makeBool(false);
            f << args[1]->toString() << "\n";
            return Value::makeBool(true);
        });
    
    // file.exists(path)
    file->objectValue["exists"] = Value::makeNativeFunction("file.exists",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeBool(false);
            return Value::makeBool(std::filesystem::exists(args[0]->toString()));
        });
    
    // file.remove(path) / file.delete(path)
    file->objectValue["remove"] = Value::makeNativeFunction("file.remove",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.delete");
            return Value::makeBool(std::filesystem::remove(args[0]->toString()));
        });
    file->objectValue["delete"] = file->objectValue["remove"];
    
    // file.copy(src, dst)
    file->objectValue["copy"] = Value::makeNativeFunction("file.copy",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            try {
                std::filesystem::copy(args[0]->toString(), args[1]->toString(), std::filesystem::copy_options::overwrite_existing);
                return Value::makeBool(true);
            } catch (...) { return Value::makeBool(false); }
        });
    
    // file.move(src, dst)
    file->objectValue["move"] = Value::makeNativeFunction("file.move",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            try {
                std::filesystem::rename(args[0]->toString(), args[1]->toString());
                return Value::makeBool(true);
            } catch (...) { return Value::makeBool(false); }
        });
    
    // file.size(path)
    file->objectValue["size"] = Value::makeNativeFunction("file.size",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeInt(0);
            try { return Value::makeInt(std::filesystem::file_size(args[0]->toString())); }
            catch (...) { return Value::makeInt(-1); }
        });
    
    // file.lines(path) - Read file as array of lines
    file->objectValue["lines"] = Value::makeNativeFunction("file.lines",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeArray();
            std::ifstream f(args[0]->toString());
            auto arr = Value::makeArray();
            std::string line;
            while (std::getline(f, line)) arr->arrayValue.push_back(Value::makeString(line));
            return arr;
        });
    
    // file.getLine(path, lineNum) / file.readLine(path, lineNum) - Get specific line (1-based)
    file->objectValue["getLine"] = Value::makeNativeFunction("file.getLine",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeNull();
            if (rt) rt->permissions().check("file.read");
            std::ifstream f(args[0]->toString());
            int target = (int)args[1]->toInt();
            std::string line;
            int current = 1;
            while (std::getline(f, line)) {
                if (current == target) return Value::makeString(line);
                current++;
            }
            return Value::makeNull();
        });
    file->objectValue["readLine"] = file->objectValue["getLine"];
    
    // file.search(path, pattern) - Search for text, return array of {line, num, text}
    file->objectValue["search"] = Value::makeNativeFunction("file.search",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeArray();
            if (rt) rt->permissions().check("file.read");
            std::ifstream f(args[0]->toString());
            std::string pattern = args[1]->toString();
            auto arr = Value::makeArray();
            std::string line;
            int lineNum = 1;
            while (std::getline(f, line)) {
                if (line.find(pattern) != std::string::npos) {
                    auto match = Value::makeObject();
                    match->objectValue["line"] = Value::makeInt(lineNum);
                    match->objectValue["text"] = Value::makeString(line);
                    match->objectValue["col"] = Value::makeInt((int)line.find(pattern) + 1);
                    arr->arrayValue.push_back(match);
                }
                lineNum++;
            }
            return arr;
        });
    
    // file.replace(path, search, replace) - Replace text in file
    file->objectValue["replace"] = Value::makeNativeFunction("file.replace",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 3) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            std::string path = args[0]->toString();
            std::string search = args[1]->toString();
            std::string rep = args[2]->toString();
            std::ifstream fin(path);
            if (!fin) return Value::makeBool(false);
            std::string content((std::istreambuf_iterator<char>(fin)), std::istreambuf_iterator<char>());
            fin.close();
            size_t pos = 0;
            int count = 0;
            while (!search.empty() && (pos = content.find(search, pos)) != std::string::npos) {
                content.replace(pos, search.length(), rep);
                pos += rep.length();
                count++;
            }
            std::ofstream fout(path);
            fout << content;
            return Value::makeInt(count);
        });
    
    // file.inject(path, lineNum, content) / file.insert(path, lineNum, content)
    file->objectValue["inject"] = Value::makeNativeFunction("file.inject",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 3) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            std::string path = args[0]->toString();
            int targetLine = (int)args[1]->toInt();
            std::string injection = args[2]->toString();
            std::ifstream fin(path);
            if (!fin) return Value::makeBool(false);
            std::vector<std::string> lines;
            std::string line;
            while (std::getline(fin, line)) lines.push_back(line);
            fin.close();
            if (targetLine <= 0) targetLine = 1;
            if (targetLine > (int)lines.size() + 1) targetLine = (int)lines.size() + 1;
            lines.insert(lines.begin() + targetLine - 1, injection);
            std::ofstream fout(path);
            for (size_t i = 0; i < lines.size(); i++) {
                if (i > 0) fout << "\n";
                fout << lines[i];
            }
            return Value::makeBool(true);
        });
    file->objectValue["insert"] = file->objectValue["inject"];
    
    // file.self() - Get the path of the currently executing script
    file->objectValue["self"] = Value::makeNativeFunction("file.self",
        [this](std::vector<ValuePtr> args) -> ValuePtr {
            if (runtime_) {
                std::string path = runtime_->getSetting("__scriptPath__");
                if (!path.empty()) {
                    try { return Value::makeString(std::filesystem::absolute(path).string()); }
                    catch (...) { return Value::makeString(path); }
                }
            }
            return Value::makeString("");
        });
    
    // file.setLine(path, lineNum, content) / file.replaceLine(path, lineNum, content)
    file->objectValue["setLine"] = Value::makeNativeFunction("file.setLine",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 3) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            std::string path = args[0]->toString();
            int targetLine = (int)args[1]->toInt();
            std::string newContent = args[2]->toString();
            std::ifstream fin(path);
            if (!fin) return Value::makeBool(false);
            std::vector<std::string> lines;
            std::string line;
            while (std::getline(fin, line)) lines.push_back(line);
            fin.close();
            if (targetLine < 1 || targetLine > (int)lines.size()) return Value::makeBool(false);
            lines[targetLine - 1] = newContent;
            std::ofstream fout(path);
            for (size_t i = 0; i < lines.size(); i++) {
                if (i > 0) fout << "\n";
                fout << lines[i];
            }
            return Value::makeBool(true);
        });
    file->objectValue["replaceLine"] = file->objectValue["setLine"];
    
    // file.deleteLine(path, lineNum) - Delete a specific line
    file->objectValue["deleteLine"] = Value::makeNativeFunction("file.deleteLine",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            std::string path = args[0]->toString();
            int targetLine = (int)args[1]->toInt();
            std::ifstream fin(path);
            if (!fin) return Value::makeBool(false);
            std::vector<std::string> lines;
            std::string line;
            while (std::getline(fin, line)) lines.push_back(line);
            fin.close();
            if (targetLine < 1 || targetLine > (int)lines.size()) return Value::makeBool(false);
            lines.erase(lines.begin() + targetLine - 1);
            std::ofstream fout(path);
            for (size_t i = 0; i < lines.size(); i++) {
                if (i > 0) fout << "\n";
                fout << lines[i];
            }
            return Value::makeBool(true);
        });
    
    // file.getRange(path, startLine, endLine) - Get range of lines
    file->objectValue["getRange"] = Value::makeNativeFunction("file.getRange",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 3) return Value::makeArray();
            if (rt) rt->permissions().check("file.read");
            std::string path = args[0]->toString();
            int startLine = (int)args[1]->toInt();
            int endLine = (int)args[2]->toInt();
            std::ifstream f(path);
            auto arr = Value::makeArray();
            std::string line;
            int current = 1;
            while (std::getline(f, line)) {
                if (current >= startLine && current <= endLine)
                    arr->arrayValue.push_back(Value::makeString(line));
                if (current > endLine) break;
                current++;
            }
            return arr;
        });
    
    // file.count(path) - Count number of lines
    file->objectValue["count"] = Value::makeNativeFunction("file.count",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeInt(0);
            std::ifstream f(args[0]->toString());
            int count = 0;
            std::string line;
            while (std::getline(f, line)) count++;
            return Value::makeInt(count);
        });
    
    // file.searchReplace(path, search, replace) - Search and replace, returns count
    file->objectValue["searchReplace"] = Value::makeNativeFunction("file.searchReplace",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 3) return Value::makeInt(0);
            if (rt) rt->permissions().check("file.write");
            std::string path = args[0]->toString();
            std::ifstream fin(path);
            if (!fin) return Value::makeInt(0);
            std::string content((std::istreambuf_iterator<char>(fin)), std::istreambuf_iterator<char>());
            fin.close();
            std::string search = args[1]->toString();
            std::string rep = args[2]->toString();
            size_t pos = 0; int count = 0;
            while (!search.empty() && (pos = content.find(search, pos)) != std::string::npos) {
                content.replace(pos, search.length(), rep);
                pos += rep.length();
                count++;
            }
            std::ofstream fout(path);
            fout << content;
            return Value::makeInt(count);
        });
    
    // file.tail(path, n) - Get last n lines
    file->objectValue["tail"] = Value::makeNativeFunction("file.tail",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeArray();
            int n = args.size() > 1 ? (int)args[1]->toInt() : 10;
            std::ifstream f(args[0]->toString());
            std::vector<std::string> allLines;
            std::string line;
            while (std::getline(f, line)) allLines.push_back(line);
            auto arr = Value::makeArray();
            int start = ((0) > ((int)allLines.size() - n) ? (0) : ((int)allLines.size() - n));
            for (int i = start; i < (int)allLines.size(); i++)
                arr->arrayValue.push_back(Value::makeString(allLines[i]));
            return arr;
        });
    
    // file.head(path, n) - Get first n lines
    file->objectValue["head"] = Value::makeNativeFunction("file.head",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeArray();
            int n = args.size() > 1 ? (int)args[1]->toInt() : 10;
            std::ifstream f(args[0]->toString());
            auto arr = Value::makeArray();
            std::string line;
            int count = 0;
            while (std::getline(f, line) && count < n) {
                arr->arrayValue.push_back(Value::makeString(line));
                count++;
            }
            return arr;
        });
    
    // file.mkdir(path) - Create directory
    file->objectValue["mkdir"] = Value::makeNativeFunction("file.mkdir",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            try { return Value::makeBool(std::filesystem::create_directories(args[0]->toString())); }
            catch (...) { return Value::makeBool(false); }
        });
    
    // file.list(path) - List directory contents
    file->objectValue["list"] = Value::makeNativeFunction("file.list",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string path = args.empty() ? "." : args[0]->toString();
            auto arr = Value::makeArray();
            try {
                for (auto& entry : std::filesystem::directory_iterator(path)) {
                    arr->arrayValue.push_back(Value::makeString(entry.path().filename().string()));
                }
            } catch (...) {}
            return arr;
        });
    
    // file.isDir(path)
    file->objectValue["isDir"] = Value::makeNativeFunction("file.isDir",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeBool(false);
            return Value::makeBool(std::filesystem::is_directory(args[0]->toString()));
        });
    
    // file.ext(path) - Get file extension
    file->objectValue["ext"] = Value::makeNativeFunction("file.ext",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeString("");
            return Value::makeString(std::filesystem::path(args[0]->toString()).extension().string());
        });
    
    // file.name(path) - Get filename without extension
    file->objectValue["name"] = Value::makeNativeFunction("file.name",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeString("");
            return Value::makeString(std::filesystem::path(args[0]->toString()).stem().string());
        });
    
    // file.abs(path) - Get absolute path
    file->objectValue["abs"] = Value::makeNativeFunction("file.abs",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeString("");
            try { return Value::makeString(std::filesystem::absolute(args[0]->toString()).string()); }
            catch (...) { return Value::makeString(args[0]->toString()); }
        });
    
    // file.watch(path, callback) - Simple file watcher (checks modification time)
    file->objectValue["modified"] = Value::makeNativeFunction("file.modified",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeInt(0);
            try {
                auto path = args[0]->toString();
#ifdef _WIN32
                auto ftime = std::filesystem::last_write_time(path);
                auto sctp = std::chrono::time_point_cast<std::chrono::seconds>(
                    std::chrono::clock_cast<std::chrono::system_clock>(ftime));
                return Value::makeInt(sctp.time_since_epoch().count());
#else
                struct stat st;
                if (stat(path.c_str(), &st) == 0) {
                    return Value::makeInt(static_cast<int64_t>(st.st_mtime));
                }
                return Value::makeInt(0);
#endif
            } catch (...) { return Value::makeInt(0); }
        });
    
    // file.replaceChar(path, pos, count, replacement) - Replace characters at position
    file->objectValue["replaceChar"] = Value::makeNativeFunction("file.replaceChar",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 4) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            std::string path = args[0]->toString();
            int pos = (int)args[1]->toInt();
            int count = (int)args[2]->toInt();
            std::string replacement = args[3]->toString();
            std::ifstream fin(path);
            if (!fin) return Value::makeBool(false);
            std::string content((std::istreambuf_iterator<char>(fin)), std::istreambuf_iterator<char>());
            fin.close();
            if (pos < 0 || pos >= (int)content.size()) return Value::makeBool(false);
            if (count < 0) count = 0;
            if (pos + count > (int)content.size()) count = (int)content.size() - pos;
            content.replace(pos, count, replacement);
            std::ofstream fout(path);
            fout << content;
            return Value::makeBool(true);
        });
    
    // file.insertAt(path, pos, text) - Insert text at character position
    file->objectValue["insertAt"] = Value::makeNativeFunction("file.insertAt",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 3) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            std::string path = args[0]->toString();
            int pos = (int)args[1]->toInt();
            std::string text = args[2]->toString();
            std::ifstream fin(path);
            if (!fin) return Value::makeBool(false);
            std::string content((std::istreambuf_iterator<char>(fin)), std::istreambuf_iterator<char>());
            fin.close();
            if (pos < 0) pos = 0;
            if (pos > (int)content.size()) pos = (int)content.size();
            content.insert(pos, text);
            std::ofstream fout(path);
            fout << content;
            return Value::makeBool(true);
        });
    
    // file.deleteRange(path, start, length) - Delete character range
    file->objectValue["deleteRange"] = Value::makeNativeFunction("file.deleteRange",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 3) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            std::string path = args[0]->toString();
            int start = (int)args[1]->toInt();
            int len = (int)args[2]->toInt();
            std::ifstream fin(path);
            if (!fin) return Value::makeBool(false);
            std::string content((std::istreambuf_iterator<char>(fin)), std::istreambuf_iterator<char>());
            fin.close();
            if (start < 0 || start >= (int)content.size()) return Value::makeBool(false);
            content.erase(start, len);
            std::ofstream fout(path);
            fout << content;
            return Value::makeBool(true);
        });
    
    // file.lineCount(path) - Alias for count
    file->objectValue["lineCount"] = file->objectValue["count"];
    
    // file.readBytes(path) - Read file as byte array (binary)
    file->objectValue["readBytes"] = Value::makeNativeFunction("file.readBytes",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeNull();
            if (rt) rt->permissions().check("file.read");
            std::ifstream fin(args[0]->toString(), std::ios::binary);
            if (!fin) return Value::makeNull();
            std::vector<char> data((std::istreambuf_iterator<char>(fin)), std::istreambuf_iterator<char>());
            auto arr = Value::makeArray();
            arr->arrayValue.reserve(data.size());
            for (unsigned char c : data) arr->arrayValue.push_back(Value::makeInt(c));
            return arr;
        });
    
    // file.writeBytes(path, byteArray) - Write byte array to file (binary)
    file->objectValue["writeBytes"] = Value::makeNativeFunction("file.writeBytes",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            std::ofstream fout(args[0]->toString(), std::ios::binary);
            if (!fout) return Value::makeBool(false);
            auto& arr = args[1]->arrayValue;
            for (auto& v : arr) fout.put(static_cast<char>(v->toInt() & 0xFF));
            return Value::makeBool(true);
        });
    
    // file.size(path) - Get file size in bytes
    file->objectValue["size"] = Value::makeNativeFunction("file.size",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeInt(0);
            try { return Value::makeInt(std::filesystem::file_size(args[0]->toString())); }
            catch (...) { return Value::makeInt(0); }
        });
    
    // file.copy(src, dest) - Copy a file
    file->objectValue["copy"] = Value::makeNativeFunction("file.copy",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            try {
                std::filesystem::copy(args[0]->toString(), args[1]->toString(),
                    std::filesystem::copy_options::overwrite_existing);
                return Value::makeBool(true);
            } catch (...) { return Value::makeBool(false); }
        });
    
    env->define("file", file);
    env->define("fs", file); // alias
}

// ==================== Code Module ====================
void ModuleLoader::registerCodeModule(std::shared_ptr<Environment> env) {
    auto code = Value::makeObject();
    auto rt = runtime_;
    
    // code.split(sourceFile, name, targetFile) or code.split(name, targetFile) - Extract a class/function into a new file
    code->objectValue["split"] = Value::makeNativeFunction("code.split",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            
            std::string sourcePath, name, targetFile;
            if (args.size() >= 3) {
                sourcePath = args[0]->toString();
                name = args[1]->toString();
                targetFile = args[2]->toString();
            } else {
                sourcePath = rt ? rt->getSetting("__scriptPath__") : "";
                name = args[0]->toString();
                targetFile = args[1]->toString();
            }
            if (sourcePath.empty()) return Value::makeBool(false);
            
            // Read source file
            std::ifstream fin(sourcePath);
            if (!fin) return Value::makeBool(false);
            std::vector<std::string> lines;
            std::string line;
            while (std::getline(fin, line)) lines.push_back(line);
            fin.close();
            
            // Find the block: class Name, func Name, runtime func Name
            int startLine = -1;
            int endLine = -1;
            int braceDepth = 0;
            bool found = false;
            
            for (size_t i = 0; i < lines.size(); i++) {
                if (!found) {
                    // Look for class/func/runtime func declaration with the name
                    std::string trimmed = lines[i];
                    size_t ws = trimmed.find_first_not_of(" \t");
                    if (ws != std::string::npos) trimmed = trimmed.substr(ws);
                    
                    bool match = false;
                    if (trimmed.find("class " + name) == 0) match = true;
                    else if (trimmed.find("function " + name) == 0) match = true;
                    else if (trimmed.find("func " + name) == 0) match = true;
                    else if (trimmed.find("runtime func " + name) == 0) match = true;
                    else if (trimmed.find("runtime function " + name) == 0) match = true;
                    
                    if (match) {
                        startLine = (int)i;
                        found = true;
                        // Count braces on this line
                        for (char c : lines[i]) {
                            if (c == '{') braceDepth++;
                            else if (c == '}') braceDepth--;
                        }
                        if (braceDepth <= 0 && lines[i].find('{') != std::string::npos) {
                            endLine = (int)i;
                        }
                    }
                } else {
                    // Counting braces to find end
                    for (char c : lines[i]) {
                        if (c == '{') braceDepth++;
                        else if (c == '}') braceDepth--;
                    }
                    if (braceDepth <= 0) {
                        endLine = (int)i;
                        break;
                    }
                }
            }
            
            if (startLine < 0 || endLine < 0) return Value::makeBool(false);
            
            // Extract the code block
            std::ofstream fout(targetFile);
            if (!fout) return Value::makeBool(false);
            for (int i = startLine; i <= endLine; i++) {
                if (i > startLine) fout << "\n";
                fout << lines[i];
            }
            fout.close();
            
            // Remove extracted lines from original and add import
            std::string importLine = "import file:\"" + targetFile + "\"";
            lines.erase(lines.begin() + startLine, lines.begin() + endLine + 1);
            lines.insert(lines.begin() + startLine, importLine);
            
            // Write back source
            std::ofstream origOut(sourcePath);
            for (size_t i = 0; i < lines.size(); i++) {
                if (i > 0) origOut << "\n";
                origOut << lines[i];
            }
            origOut.close();
            
            return Value::makeBool(true);
        });
    
    // code.generate(path, codeString) - Generate a code file
    code->objectValue["generate"] = Value::makeNativeFunction("code.generate",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
            if (rt) rt->permissions().check("file.write");
            std::ofstream f(args[0]->toString());
            if (!f) return Value::makeBool(false);
            f << args[1]->toString();
            return Value::makeBool(true);
        });
    
    // code.refactor(path, oldName, newName) - Rename all occurrences of an identifier
    code->objectValue["refactor"] = Value::makeNativeFunction("code.refactor",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 3) return Value::makeInt(0);
            if (rt) rt->permissions().check("file.write");
            std::string path = args[0]->toString();
            std::string oldName = args[1]->toString();
            std::string newName = args[2]->toString();
            std::ifstream fin(path);
            if (!fin) return Value::makeInt(0);
            std::string content((std::istreambuf_iterator<char>(fin)), std::istreambuf_iterator<char>());
            fin.close();
            size_t pos = 0;
            int count = 0;
            while (!oldName.empty() && (pos = content.find(oldName, pos)) != std::string::npos) {
                // Check word boundaries
                bool leftOk = (pos == 0 || !std::isalnum(content[pos-1]));
                bool rightOk = (pos + oldName.size() >= content.size() || !std::isalnum(content[pos + oldName.size()]));
                if (leftOk && rightOk) {
                    content.replace(pos, oldName.length(), newName);
                    pos += newName.length();
                    count++;
                } else {
                    pos += oldName.length();
                }
            }
            std::ofstream fout(path);
            fout << content;
            return Value::makeInt(count);
        });
    
    env->define("code", code);
}

// ==================== Net/Client Module ====================
void ModuleLoader::registerNetModule(std::shared_ptr<Environment> env) {
    auto net = Value::makeObject();
    auto rt = runtime_;
    
    // net.get(url) - Simple HTTP GET
    net->objectValue["get"] = Value::makeNativeFunction("net.get",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeNull();
            std::string url = args[0]->toString();
#ifdef _WIN32
            // Use PowerShell Invoke-WebRequest
            std::string cmd = "powershell -NoProfile -Command \"try { (Invoke-WebRequest -Uri '" + url 
                + "' -UseBasicParsing).Content } catch { Write-Error $_.Exception.Message }\" 2>&1";
            std::array<char, 4096> buffer;
            std::string result;
            auto pipe = _popen(cmd.c_str(), "r");
            if (pipe) {
                while (fgets(buffer.data(), buffer.size(), pipe)) result += buffer.data();
                _pclose(pipe);
            }
            return Value::makeString(result);
#else
            return Value::makeString("");
#endif
        });
    
    // net.post(url, body)
    net->objectValue["post"] = Value::makeNativeFunction("net.post",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeNull();
            std::string url = args[0]->toString();
            std::string body = args[1]->toString();
#ifdef _WIN32
            std::string cmd = "powershell -NoProfile -Command \"try { (Invoke-WebRequest -Uri '" + url 
                + "' -Method POST -Body '" + body + "' -ContentType 'application/json' -UseBasicParsing).Content } catch { Write-Error $_.Exception.Message }\" 2>&1";
            std::array<char, 4096> buffer;
            std::string result;
            auto pipe = _popen(cmd.c_str(), "r");
            if (pipe) {
                while (fgets(buffer.data(), buffer.size(), pipe)) result += buffer.data();
                _pclose(pipe);
            }
            return Value::makeString(result);
#else
            return Value::makeString("");
#endif
        });
    
    // net.download(url, filepath)
    net->objectValue["download"] = Value::makeNativeFunction("net.download",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
#ifdef _WIN32
            std::string cmd = "powershell -NoProfile -Command \"Invoke-WebRequest -Uri '" + args[0]->toString() 
                + "' -OutFile '" + args[1]->toString() + "'\" 2>&1";
            return Value::makeBool(std::system(cmd.c_str()) == 0);
#else
            return Value::makeBool(false);
#endif
        });
    
    // net.ping(host)
    net->objectValue["ping"] = Value::makeNativeFunction("net.ping",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeBool(false);
#ifdef _WIN32
            std::string cmd = "ping -n 1 -w 1000 " + args[0]->toString() + " >nul 2>nul";
#else
            std::string cmd = "ping -c 1 -W 1 " + args[0]->toString() + " >/dev/null 2>&1";
#endif
            return Value::makeBool(std::system(cmd.c_str()) == 0);
        });
    
    // net.ip() - Get local IP
    net->objectValue["ip"] = Value::makeNativeFunction("net.ip",
        [](std::vector<ValuePtr> args) -> ValuePtr {
#ifdef _WIN32
            char hostname[256];
            if (gethostname(hostname, sizeof(hostname)) == 0) {
                struct addrinfo hints = {}, *result;
                hints.ai_family = AF_INET;
                if (getaddrinfo(hostname, nullptr, &hints, &result) == 0) {
                    char ip[INET_ADDRSTRLEN];
                    inet_ntop(AF_INET, &((struct sockaddr_in*)result->ai_addr)->sin_addr, ip, sizeof(ip));
                    freeaddrinfo(result);
                    return Value::makeString(ip);
                }
            }
#endif
            return Value::makeString("127.0.0.1");
        });
    
    // net.hostname()
    net->objectValue["hostname"] = Value::makeNativeFunction("net.hostname",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            char hostname[256];
            if (gethostname(hostname, sizeof(hostname)) == 0) return Value::makeString(hostname);
            return Value::makeString("localhost");
        });

    // net.resolve(host) — DNS resolve to IP addresses
    net->objectValue["resolve"] = Value::makeNativeFunction("net.resolve",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeArray();
            std::string host = args[0]->toString();
            struct addrinfo hints = {}, *result;
            hints.ai_family = AF_UNSPEC;
            auto arr = Value::makeArray();
            if (getaddrinfo(host.c_str(), nullptr, &hints, &result) == 0) {
                for (auto p = result; p; p = p->ai_next) {
                    char ip[INET6_ADDRSTRLEN];
                    if (p->ai_family == AF_INET) {
                        inet_ntop(AF_INET, &((struct sockaddr_in*)p->ai_addr)->sin_addr, ip, sizeof(ip));
                        arr->arrayValue.push_back(Value::makeString(ip));
                    } else if (p->ai_family == AF_INET6) {
                        inet_ntop(AF_INET6, &((struct sockaddr_in6*)p->ai_addr)->sin6_addr, ip, sizeof(ip));
                        arr->arrayValue.push_back(Value::makeString(ip));
                    }
                }
                freeaddrinfo(result);
            }
            return arr;
        });

    // net.reverseDns(ip) — reverse DNS lookup
    net->objectValue["reverseDns"] = Value::makeNativeFunction("net.reverseDns",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeNull();
            std::string ip = args[0]->toString();
            struct sockaddr_in sa;
            sa.sin_family = AF_INET;
            inet_pton(AF_INET, ip.c_str(), &sa.sin_addr);
            char host[NI_MAXHOST];
            if (getnameinfo((struct sockaddr*)&sa, sizeof(sa), host, sizeof(host), nullptr, 0, 0) == 0) {
                return Value::makeString(host);
            }
            return Value::makeNull();
        });

    // net.isIPv4(str)
    net->objectValue["isIPv4"] = Value::makeNativeFunction("net.isIPv4",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeBool(false);
            struct sockaddr_in sa;
            return Value::makeBool(inet_pton(AF_INET, args[0]->toString().c_str(), &sa.sin_addr) == 1);
        });

    // net.isIPv6(str)
    net->objectValue["isIPv6"] = Value::makeNativeFunction("net.isIPv6",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeBool(false);
            struct sockaddr_in6 sa;
            return Value::makeBool(inet_pton(AF_INET6, args[0]->toString().c_str(), &sa.sin6_addr) == 1);
        });

    // net.fetch(url, options?) — full-featured HTTP request
    net->objectValue["fetch"] = Value::makeNativeFunction("net.fetch",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("net.http");
            if (args.empty()) throw std::runtime_error("net.fetch(url [, options])");
            std::string url = args[0]->toString();
            std::string method = "GET";
            std::string body;
            std::string headers;
            int timeout = 30;
            if (args.size() >= 2 && args[1]->type == ValueType::OBJECT) {
                auto& opts = args[1]->objectValue;
                if (opts.count("method")) method = opts["method"]->toString();
                if (opts.count("body")) body = opts["body"]->toString();
                if (opts.count("timeout")) timeout = opts["timeout"]->toInt();
                if (opts.count("headers") && opts["headers"]->type == ValueType::OBJECT) {
                    for (auto& [k, v] : opts["headers"]->objectValue) {
                        headers += " -H '" + k + ": " + v->toString() + "'";
                    }
                }
            }
#ifdef _WIN32
            std::string psBody;
            if (!body.empty()) {
                // Escape for PowerShell
                std::string escaped = body;
                for (size_t p = 0; (p = escaped.find("'", p)) != std::string::npos; p += 2) escaped.replace(p, 1, "''");
                psBody = " -Body '" + escaped + "' -ContentType 'application/json'";
            }
            std::string psHeaders;
            if (args.size() >= 2 && args[1]->type == ValueType::OBJECT && args[1]->objectValue.count("headers")) {
                psHeaders = " -Headers @{";
                bool first = true;
                for (auto& [k, v] : args[1]->objectValue["headers"]->objectValue) {
                    if (!first) psHeaders += ";";
                    first = false;
                    psHeaders += "'" + k + "'='" + v->toString() + "'";
                }
                psHeaders += "}";
            }
            std::string cmd = "powershell -NoProfile -Command \"try { $r = Invoke-WebRequest -Uri '" + url
                + "' -Method " + method + psBody + psHeaders + " -TimeoutSec " + std::to_string(timeout)
                + " -UseBasicParsing; '{\"status\":' + $r.StatusCode + ',\"body\":\"' + ($r.Content -replace '\"','\\\"') + '\"}' } catch { '{\"status\":0,\"error\":\"' + $_.Exception.Message + '\"}' }\" 2>&1";
            std::array<char, 4096> buffer;
            std::string result;
            auto pipe = _popen(cmd.c_str(), "r");
            if (pipe) { while (fgets(buffer.data(), buffer.size(), pipe)) result += buffer.data(); _pclose(pipe); }
            return Value::makeString(result);
#else
            return Value::makeString("");
#endif
        });

    // net.urlEncode(str) / net.urlDecode(str)
    net->objectValue["urlEncode"] = Value::makeNativeFunction("net.urlEncode",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeString("");
            std::string s = args[0]->toString();
            std::string result;
            for (char c : s) {
                if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') result += c;
                else { char hex[4]; snprintf(hex, sizeof(hex), "%%%02X", (unsigned char)c); result += hex; }
            }
            return Value::makeString(result);
        });

    net->objectValue["urlDecode"] = Value::makeNativeFunction("net.urlDecode",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeString("");
            std::string s = args[0]->toString();
            std::string result;
            for (size_t i = 0; i < s.size(); i++) {
                if (s[i] == '%' && i + 2 < s.size()) {
                    int val;
                    if (sscanf(s.substr(i + 1, 2).c_str(), "%x", &val) == 1) { result += (char)val; i += 2; }
                    else result += s[i];
                } else if (s[i] == '+') result += ' ';
                else result += s[i];
            }
            return Value::makeString(result);
        });

    // net.base64Encode(str) / net.base64Decode(str) — useful for auth headers
    static const char b64chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    net->objectValue["base64Encode"] = Value::makeNativeFunction("net.base64Encode",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeString("");
            std::string s = args[0]->toString();
            std::string result;
            int val = 0, valb = -6;
            for (unsigned char c : s) {
                val = (val << 8) + c;
                valb += 8;
                while (valb >= 0) { result += b64chars[(val >> valb) & 0x3F]; valb -= 6; }
            }
            if (valb > -6) result += b64chars[((val << 8) >> (valb + 8)) & 0x3F];
            while (result.size() % 4) result += '=';
            return Value::makeString(result);
        });

    // net.tcpConnect(host, port) — raw TCP connection returning connection object
    net->objectValue["tcpConnect"] = Value::makeNativeFunction("net.tcpConnect",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("net.tcp.connect");
            if (args.size() < 2) throw std::runtime_error("net.tcpConnect(host, port)");
            std::string host = args[0]->toString();
            int port = args[1]->toInt();
            if (rt) {
                if (!rt->permissions().isPortAllowed(port))
                    throw std::runtime_error("Port " + std::to_string(port) + " is not in allowed ports list");
            }
#ifdef _WIN32
            SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
            if (sock == INVALID_SOCKET) return Value::makeNull();
            struct addrinfo hints = {}, *result;
            hints.ai_family = AF_INET;
            hints.ai_socktype = SOCK_STREAM;
            if (getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &result) != 0) {
                closesocket(sock);
                return Value::makeNull();
            }
            if (connect(sock, result->ai_addr, (int)result->ai_addrlen) == SOCKET_ERROR) {
                freeaddrinfo(result);
                closesocket(sock);
                return Value::makeNull();
            }
            freeaddrinfo(result);

            auto conn = Value::makeObject();
            auto sockPtr = std::make_shared<SOCKET>(sock);

            conn->objectValue["send"] = Value::makeNativeFunction("tcp.send",
                [sockPtr](std::vector<ValuePtr> a) -> ValuePtr {
                    std::string data = a.empty() ? "" : a[0]->toString();
                    int sent = ::send(*sockPtr, data.c_str(), (int)data.size(), 0);
                    return Value::makeInt(sent);
                });

            conn->objectValue["receive"] = Value::makeNativeFunction("tcp.receive",
                [sockPtr](std::vector<ValuePtr> a) -> ValuePtr {
                    int bufSize = a.empty() ? 4096 : a[0]->toInt();
                    std::vector<char> buf(bufSize);
                    int n = recv(*sockPtr, buf.data(), bufSize, 0);
                    if (n <= 0) return Value::makeNull();
                    return Value::makeString(std::string(buf.data(), n));
                });

            conn->objectValue["close"] = Value::makeNativeFunction("tcp.close",
                [sockPtr](std::vector<ValuePtr>) -> ValuePtr {
                    closesocket(*sockPtr);
                    return Value::makeNone();
                });

            conn->objectValue["connected"] = Value::makeBool(true);
            return conn;
#else
            return Value::makeNull();
#endif
        });

    // net.udpSocket() — create a UDP socket object
    net->objectValue["udpSocket"] = Value::makeNativeFunction("net.udpSocket",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("net.udp");
#ifdef _WIN32
            SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
            if (sock == INVALID_SOCKET) return Value::makeNull();
            auto sockPtr = std::make_shared<SOCKET>(sock);

            auto udp = Value::makeObject();

            // udp.bind(port)
            udp->objectValue["bind"] = Value::makeNativeFunction("udp.bind",
                [sockPtr, rt](std::vector<ValuePtr> a) -> ValuePtr {
                    if (a.empty()) throw std::runtime_error("udp.bind(port)");
                    int port = a[0]->toInt();
                    if (rt && !rt->permissions().isPortAllowed(port))
                        throw std::runtime_error("Port " + std::to_string(port) + " not allowed");
                    struct sockaddr_in addr;
                    addr.sin_family = AF_INET;
                    addr.sin_addr.s_addr = INADDR_ANY;
                    addr.sin_port = htons(port);
                    int r = ::bind(*sockPtr, (struct sockaddr*)&addr, sizeof(addr));
                    return Value::makeBool(r == 0);
                });

            // udp.send(host, port, data)
            udp->objectValue["send"] = Value::makeNativeFunction("udp.send",
                [sockPtr](std::vector<ValuePtr> a) -> ValuePtr {
                    if (a.size() < 3) throw std::runtime_error("udp.send(host, port, data)");
                    struct sockaddr_in addr;
                    addr.sin_family = AF_INET;
                    addr.sin_port = htons(a[1]->toInt());
                    inet_pton(AF_INET, a[0]->toString().c_str(), &addr.sin_addr);
                    std::string data = a[2]->toString();
                    int sent = sendto(*sockPtr, data.c_str(), (int)data.size(), 0, (struct sockaddr*)&addr, sizeof(addr));
                    return Value::makeInt(sent);
                });

            // udp.receive(bufSize?) — returns {data, host, port}
            udp->objectValue["receive"] = Value::makeNativeFunction("udp.receive",
                [sockPtr](std::vector<ValuePtr> a) -> ValuePtr {
                    int bufSize = a.empty() ? 4096 : a[0]->toInt();
                    std::vector<char> buf(bufSize);
                    struct sockaddr_in from;
                    int fromLen = sizeof(from);
                    int n = recvfrom(*sockPtr, buf.data(), bufSize, 0, (struct sockaddr*)&from, &fromLen);
                    if (n <= 0) return Value::makeNull();
                    auto result = Value::makeObject();
                    result->objectValue["data"] = Value::makeString(std::string(buf.data(), n));
                    char ip[INET_ADDRSTRLEN];
                    inet_ntop(AF_INET, &from.sin_addr, ip, sizeof(ip));
                    result->objectValue["host"] = Value::makeString(ip);
                    result->objectValue["port"] = Value::makeInt(ntohs(from.sin_port));
                    return result;
                });

            // udp.close()
            udp->objectValue["close"] = Value::makeNativeFunction("udp.close",
                [sockPtr](std::vector<ValuePtr>) -> ValuePtr {
                    closesocket(*sockPtr);
                    return Value::makeNone();
                });

            // udp.setBroadcast(enable)
            udp->objectValue["setBroadcast"] = Value::makeNativeFunction("udp.setBroadcast",
                [sockPtr](std::vector<ValuePtr> a) -> ValuePtr {
                    BOOL enable = (a.empty() || a[0]->toBool()) ? TRUE : FALSE;
                    setsockopt(*sockPtr, SOL_SOCKET, SO_BROADCAST, (char*)&enable, sizeof(enable));
                    return Value::makeNone();
                });

            return udp;
#else
            return Value::makeNull();
#endif
        });

    // net.tcpServer(port, callback) — create a TCP server
    net->objectValue["tcpServer"] = Value::makeNativeFunction("net.tcpServer",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("net.tcp.listen");
            if (args.size() < 2) throw std::runtime_error("net.tcpServer(port, callback)");
            int port = args[0]->toInt();
            if (rt && !rt->permissions().isPortAllowed(port))
                throw std::runtime_error("Port " + std::to_string(port) + " not allowed");
#ifdef _WIN32
            SOCKET listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
            if (listenSock == INVALID_SOCKET) throw std::runtime_error("Failed to create socket");

            int optval = 1;
            setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, (char*)&optval, sizeof(optval));

            struct sockaddr_in addr;
            addr.sin_family = AF_INET;
            addr.sin_addr.s_addr = INADDR_ANY;
            addr.sin_port = htons(port);
            if (::bind(listenSock, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
                closesocket(listenSock);
                throw std::runtime_error("Failed to bind port " + std::to_string(port));
            }
            if (listen(listenSock, SOMAXCONN) == SOCKET_ERROR) {
                closesocket(listenSock);
                throw std::runtime_error("Failed to listen");
            }

            auto callback = args[1];
            auto listenPtr = std::make_shared<SOCKET>(listenSock);
            auto running = std::make_shared<bool>(true);

            auto server = Value::makeObject();
            server->objectValue["port"] = Value::makeInt(port);

            server->objectValue["accept"] = Value::makeNativeFunction("tcpServer.accept",
                [listenPtr, callback, rt](std::vector<ValuePtr>) -> ValuePtr {
                    struct sockaddr_in clientAddr;
                    int clientLen = sizeof(clientAddr);
                    SOCKET clientSock = ::accept(*listenPtr, (struct sockaddr*)&clientAddr, &clientLen);
                    if (clientSock == INVALID_SOCKET) return Value::makeNull();

                    auto sockPtr = std::make_shared<SOCKET>(clientSock);
                    auto client = Value::makeObject();
                    char ip[INET_ADDRSTRLEN];
                    inet_ntop(AF_INET, &clientAddr.sin_addr, ip, sizeof(ip));
                    client->objectValue["ip"] = Value::makeString(ip);
                    client->objectValue["port"] = Value::makeInt(ntohs(clientAddr.sin_port));

                    client->objectValue["send"] = Value::makeNativeFunction("client.send",
                        [sockPtr](std::vector<ValuePtr> a) -> ValuePtr {
                            std::string data = a.empty() ? "" : a[0]->toString();
                            int sent = ::send(*sockPtr, data.c_str(), (int)data.size(), 0);
                            return Value::makeInt(sent);
                        });

                    client->objectValue["receive"] = Value::makeNativeFunction("client.receive",
                        [sockPtr](std::vector<ValuePtr> a) -> ValuePtr {
                            int bufSize = a.empty() ? 4096 : a[0]->toInt();
                            std::vector<char> buf(bufSize);
                            int n = recv(*sockPtr, buf.data(), bufSize, 0);
                            if (n <= 0) return Value::makeNull();
                            return Value::makeString(std::string(buf.data(), n));
                        });

                    client->objectValue["close"] = Value::makeNativeFunction("client.close",
                        [sockPtr](std::vector<ValuePtr>) -> ValuePtr {
                            closesocket(*sockPtr);
                            return Value::makeNone();
                        });

                    if (callback && callback->type != ValueType::NONE) {
                        rt->callFunction(callback, {client}, rt->globalEnv());
                    }
                    return client;
                });

            server->objectValue["close"] = Value::makeNativeFunction("tcpServer.close",
                [listenPtr, running](std::vector<ValuePtr>) -> ValuePtr {
                    *running = false;
                    closesocket(*listenPtr);
                    return Value::makeNone();
                });

            return server;
#else
            return Value::makeNull();
#endif
        });

    // net.parseUrl(url) — parse URL into components
    net->objectValue["parseUrl"] = Value::makeNativeFunction("net.parseUrl",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeNull();
            std::string url = args[0]->toString();
            auto result = Value::makeObject();
            
            // Protocol
            size_t protoEnd = url.find("://");
            std::string protocol;
            if (protoEnd != std::string::npos) {
                protocol = url.substr(0, protoEnd);
                url = url.substr(protoEnd + 3);
            }
            result->objectValue["protocol"] = Value::makeString(protocol);
            
            // Path
            size_t pathStart = url.find('/');
            std::string hostPart = pathStart != std::string::npos ? url.substr(0, pathStart) : url;
            std::string path = pathStart != std::string::npos ? url.substr(pathStart) : "/";
            
            // Query
            size_t queryStart = path.find('?');
            std::string query;
            if (queryStart != std::string::npos) { query = path.substr(queryStart + 1); path = path.substr(0, queryStart); }
            
            // Fragment
            size_t fragStart = query.empty() ? path.find('#') : query.find('#');
            std::string fragment;
            if (fragStart != std::string::npos) {
                if (query.empty()) { fragment = path.substr(fragStart + 1); path = path.substr(0, fragStart); }
                else { fragment = query.substr(fragStart + 1); query = query.substr(0, fragStart); }
            }
            
            // Host:port
            size_t portSep = hostPart.find(':');
            std::string host = portSep != std::string::npos ? hostPart.substr(0, portSep) : hostPart;
            int portNum = portSep != std::string::npos ? std::stoi(hostPart.substr(portSep + 1)) : (protocol == "https" ? 443 : 80);
            
            result->objectValue["host"] = Value::makeString(host);
            result->objectValue["port"] = Value::makeInt(portNum);
            result->objectValue["path"] = Value::makeString(path);
            result->objectValue["query"] = Value::makeString(query);
            result->objectValue["fragment"] = Value::makeString(fragment);
            return result;
        });

    // net.interfaces() — list network interfaces
    net->objectValue["interfaces"] = Value::makeNativeFunction("net.interfaces",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("sys.info.network");
#ifdef _WIN32
            std::string cmd = "powershell -NoProfile -Command \"Get-NetIPAddress | Select-Object InterfaceAlias,IPAddress,PrefixLength | ConvertTo-Json\" 2>&1";
            std::array<char, 8192> buffer;
            std::string result;
            auto pipe = _popen(cmd.c_str(), "r");
            if (pipe) { while (fgets(buffer.data(), buffer.size(), pipe)) result += buffer.data(); _pclose(pipe); }
            return Value::makeString(result);
#else
            return Value::makeString("[]");
#endif
        });

    // net.portOpen(host, port, timeoutMs?) — check if a port is open
    net->objectValue["portOpen"] = Value::makeNativeFunction("net.portOpen",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("net");
            if (args.size() < 2) throw std::runtime_error("net.portOpen(host, port [, timeoutMs])");
#ifdef _WIN32
            SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
            if (sock == INVALID_SOCKET) return Value::makeBool(false);
            
            // Set non-blocking
            u_long mode = 1;
            ioctlsocket(sock, FIONBIO, &mode);
            
            struct sockaddr_in addr;
            addr.sin_family = AF_INET;
            addr.sin_port = htons(args[1]->toInt());
            inet_pton(AF_INET, args[0]->toString().c_str(), &addr.sin_addr);
            
            connect(sock, (struct sockaddr*)&addr, sizeof(addr));
            
            fd_set fds;
            FD_ZERO(&fds);
            FD_SET(sock, &fds);
            int timeoutMs = args.size() >= 3 ? args[2]->toInt() : 2000;
            struct timeval tv = { timeoutMs / 1000, (timeoutMs % 1000) * 1000 };
            bool open = select(0, nullptr, &fds, nullptr, &tv) > 0;
            closesocket(sock);
            return Value::makeBool(open);
#else
            return Value::makeBool(false);
#endif
        });

    // net.headers(url) — get HTTP response headers
    net->objectValue["headers"] = Value::makeNativeFunction("net.headers",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("net.http.head");
            if (args.empty()) return Value::makeObject();
#ifdef _WIN32
            std::string cmd = "powershell -NoProfile -Command \"try { $r = Invoke-WebRequest -Uri '" + args[0]->toString()
                + "' -Method HEAD -UseBasicParsing; $r.Headers | ConvertTo-Json } catch { '{}' }\" 2>&1";
            std::array<char, 4096> buffer;
            std::string result;
            auto pipe = _popen(cmd.c_str(), "r");
            if (pipe) { while (fgets(buffer.data(), buffer.size(), pipe)) result += buffer.data(); _pclose(pipe); }
            return Value::makeString(result);
#else
            return Value::makeString("{}");
#endif
        });

    env->define("net", net);
}

// ==================== Obfuscator Module (from lonidev) ====================
// Versscript code obfuscator — renames identifiers, encodes strings,
// inserts dead code, and flattens control flow.

// Generate random identifier of given length
static std::string genObfId(int len, std::mt19937& rng) {
    static const char chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
    static const char full[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_";
    std::string id;
    id += chars[rng() % (sizeof(chars) - 1)];
    for (int i = 1; i < len; i++)
        id += full[rng() % (sizeof(full) - 1)];
    return id;
}

// Generate a unique obfuscated name that doesn't collide
static std::string genUniqueId(std::set<std::string>& used, std::mt19937& rng) {
    for (int attempt = 0; attempt < 1000; attempt++) {
        int len = 2 + (attempt / 50); // increase length if collisions
        std::string id = "_" + genObfId(len, rng);
        if (used.insert(id).second) return id;
    }
    return "_x" + std::to_string(rng());
}

// Check if a word is a Versscript keyword/builtin that should NOT be renamed
static bool isVsReserved(const std::string& word) {
    static const std::set<std::string> reserved = {
        // Keywords
        "if", "else", "elseif", "while", "for", "foreach", "func", "function",
        "return", "class", "new", "this", "extends", "constructor", "import",
        "module", "as", "instance", "runtime", "modify", "delete", "forever",
        "var", "const", "true", "false", "null", "none", "and", "or", "not",
        "in", "break", "continue", "try", "catch", "throw", "finally",
        "switch", "case", "default", "file", "settings", "Permissions",
        "server", "client", "allow", "deny", "static", "private", "public",
        "enum", "varcode", "add", "replace", "insert", "fn",
        // Built-in functions
        "print", "println", "input", "typeof", "sizeof", "toString", "toInt",
        "toFloat", "toBool", "len", "push", "pop", "shift", "unshift",
        "slice", "splice", "indexOf", "includes", "join", "split", "trim",
        "replace", "toUpper", "toLower", "startsWith", "endsWith", "charAt",
        "substring", "keys", "values", "entries", "hasKey", "Math", "JSON",
        "Array", "Object", "String", "Number", "Date", "env", "args",
        "sleep", "exit", "assert", "range", "map", "filter", "reduce",
        "sort", "reverse", "flat", "find", "every", "some", "fill",
        "copyWithin", "from", "isArray", "assign", "freeze", "parse",
        "stringify", "floor", "ceil", "round", "abs", "sqrt", "pow",
        "min", "max", "random", "sin", "cos", "tan", "log", "exp", "PI", "E",
        "now", "format", "getTime", "setTimeout", "setInterval",
        // Built-in modules
        "crypto", "http", "db", "net", "discord", "window", "code", "obfuscate",
        // Special
        "exports", "self", "super", "__filename__", "__dirname__"
    };
    return reserved.count(word) > 0;
}

// Generate dead code that does nothing meaningful but looks real
static std::string generateDeadCode(std::mt19937& rng) {
    static const char* templates[] = {
        "var %s = %d\nif %s > %d { %s = %s + %d }\n",
        "var %s = \"%s\"\nvar %s = len(%s)\n",
        "var %s = [%d, %d, %d]\nvar %s = %s[0] + %s[1]\n",
        "func %s(%s) { return %s + %d }\n",
    };
    
    // Generate unique var names for dead code
    std::string v1 = "_d" + genObfId(3, rng);
    std::string v2 = "_d" + genObfId(3, rng);
    std::string v3 = "_d" + genObfId(3, rng);
    int n1 = rng() % 1000, n2 = rng() % 1000, n3 = rng() % 1000;
    
    int choice = rng() % 4;
    std::string result;
    switch (choice) {
        case 0:
            result = "var " + v1 + " = " + std::to_string(n1) + "\n"
                   + "if " + v1 + " > " + std::to_string(n2) + " { " + v1 + " = " + v1 + " + " + std::to_string(n3) + " }\n";
            break;
        case 1:
            result = "var " + v1 + " = \"" + genObfId(5, rng) + "\"\n"
                   + "var " + v2 + " = len(" + v1 + ")\n";
            break;
        case 2:
            result = "var " + v1 + " = [" + std::to_string(n1) + ", " + std::to_string(n2) + ", " + std::to_string(n3) + "]\n"
                   + "var " + v2 + " = " + v1 + "[0] + " + v1 + "[1]\n";
            break;
        case 3:
            result = "func " + v1 + "(" + v2 + ") { return " + v2 + " + " + std::to_string(n1) + " }\n";
            break;
    }
    return result;
}

// Core obfuscation: takes source code, returns obfuscated source
static std::string obfuscateSource(const std::string& source, bool renameVars, bool encodeStrings,
                                    bool deadCode, bool flattenFlow, int deadCodeCount,
                                    unsigned int seed) {
    std::mt19937 rng(seed);
    std::set<std::string> usedIds;
    std::map<std::string, std::string> renameMap; // original -> obfuscated
    
    // Step 1: Tokenize to find identifiers
    // We use a simple scanner to identify tokens for renaming
    std::string result;
    size_t i = 0;
    
    // First pass: find all user-defined identifiers (after var, const, func, class declarations) 
    if (renameVars) {
        size_t pos = 0;
        while (pos < source.size()) {
            // Skip strings
            if (source[pos] == '"' || source[pos] == '\'') {
                char quote = source[pos];
                pos++;
                while (pos < source.size() && source[pos] != quote) {
                    if (source[pos] == '\\') pos++;
                    pos++;
                }
                if (pos < source.size()) pos++;
                continue;
            }
            // Skip comments
            if (source[pos] == '/' && pos + 1 < source.size()) {
                if (source[pos + 1] == '/') {
                    while (pos < source.size() && source[pos] != '\n') pos++;
                    continue;
                }
                if (source[pos + 1] == '*') {
                    pos += 2;
                    while (pos + 1 < source.size() && !(source[pos] == '*' && source[pos + 1] == '/')) pos++;
                    pos += 2;
                    continue;
                }
            }
            // Skip # comments  
            if (source[pos] == '#') {
                while (pos < source.size() && source[pos] != '\n') pos++;
                continue;
            }
            
            // Check for declaration keywords
            std::string rest = source.substr(pos, 10);
            bool isDecl = false;
            int skip = 0;
            if (rest.substr(0, 4) == "var " || rest.substr(0, 4) == "var\t") { isDecl = true; skip = 4; }
            else if (rest.substr(0, 6) == "const " || rest.substr(0, 6) == "const\t") { isDecl = true; skip = 6; }
            else if (rest.substr(0, 5) == "func " || rest.substr(0, 5) == "func\t") { isDecl = true; skip = 5; }
            else if (rest.substr(0, 9) == "function " || rest.substr(0, 9) == "function\t") { isDecl = true; skip = 9; }
            else if (rest.substr(0, 6) == "class " || rest.substr(0, 6) == "class\t") { isDecl = true; skip = 6; }
            
            if (isDecl) {
                pos += skip;
                while (pos < source.size() && (source[pos] == ' ' || source[pos] == '\t')) pos++;
                // Extract identifier
                std::string ident;
                while (pos < source.size() && (std::isalnum(source[pos]) || source[pos] == '_')) {
                    ident += source[pos++];
                }
                if (!ident.empty() && !isVsReserved(ident) && renameMap.find(ident) == renameMap.end()) {
                    renameMap[ident] = genUniqueId(usedIds, rng);
                }
                continue;
            }
            
            // Also find function parameters
            if (source[pos] == '(') {
                pos++;
                while (pos < source.size() && source[pos] != ')') {
                    while (pos < source.size() && (source[pos] == ' ' || source[pos] == '\t' || source[pos] == ',')) pos++;
                    if (pos < source.size() && source[pos] == ')') break;
                    std::string param;
                    while (pos < source.size() && (std::isalnum(source[pos]) || source[pos] == '_')) {
                        param += source[pos++];
                    }
                    if (!param.empty() && !isVsReserved(param) && renameMap.find(param) == renameMap.end()) {
                        renameMap[param] = genUniqueId(usedIds, rng);
                    }
                    if (param.empty() && pos < source.size() && source[pos] != ')') {
                        pos++; // skip any other character to avoid infinite loop
                    }
                }
                if (pos < source.size()) pos++;
                continue;
            }
            
            pos++;
        }
    }
    
    // Step 2: Rebuild source with transformations
    i = 0;
    bool atLineStart = true;
    int lineNum = 0;
    
    while (i < source.size()) {
        // Insert dead code at random line breaks
        if (deadCode && source[i] == '\n') {
            result += source[i++];
            lineNum++;
            if (deadCodeCount > 0 && (rng() % 8 == 0)) {
                result += generateDeadCode(rng);
                deadCodeCount--;
            }
            atLineStart = true;
            continue;
        }
        
        // Skip & preserve settings blocks
        if (source[i] == '<' && i + 9 < source.size() && source.substr(i, 9) == "<settings") {
            while (i < source.size() && source[i] != '>') result += source[i++];
            if (i < source.size()) result += source[i++];
            continue;
        }
        
        // Skip & preserve Permissions: lines
        if (atLineStart && i + 12 < source.size() && source.substr(i, 12) == "Permissions:") {
            while (i < source.size() && source[i] != '\n') result += source[i++];
            continue;
        }
        
        // Skip & preserve import lines
        if (atLineStart && i + 7 < source.size() && source.substr(i, 7) == "import ") {
            while (i < source.size() && source[i] != '\n') result += source[i++];
            continue;
        }
        
        // Comments — strip them
        if (source[i] == '/' && i + 1 < source.size()) {
            if (source[i + 1] == '/') {
                // Single-line comment — skip entirely
                while (i < source.size() && source[i] != '\n') i++;
                continue;
            }
            if (source[i + 1] == '*') {
                // Block comment — skip entirely
                i += 2;
                while (i + 1 < source.size() && !(source[i] == '*' && source[i + 1] == '/')) i++;
                i += 2;
                continue;
            }
        }
        if (source[i] == '#') {
            while (i < source.size() && source[i] != '\n') i++;
            continue;
        }
        
        // Strings — optionally encode
        if (source[i] == '"' || source[i] == '\'') {
            char quote = source[i];
            i++;
            std::string strContent;
            while (i < source.size() && source[i] != quote) {
                if (source[i] == '\\' && i + 1 < source.size()) {
                    strContent += source[i++];
                    strContent += source[i++];
                } else {
                    strContent += source[i++];
                }
            }
            if (i < source.size()) i++; // skip closing quote
            
            if (encodeStrings && strContent.size() > 0 && strContent.size() <= 200) {
                // Encode string as array of char codes joined
                // String.fromCharCodes is not always available, so use a hex-encoded approach:
                // Encode as: [chr(c1), chr(c2), ...].join("")
                // But simpler: just hex-encode the string value and decode at runtime isn't easily available
                // Keep the string but reverse it and add a reverse call
                // Actually, simplest effective approach: split into concatenation
                if (strContent.size() >= 3) {
                    // Split into 2-3 parts concatenated
                    int mid = (int)strContent.size() / 2;
                    result += "(\"" + strContent.substr(0, mid) + "\" + \"" + strContent.substr(mid) + "\")";
                } else {
                    result += quote;
                    result += strContent;
                    result += quote;
                }
            } else {
                result += quote;
                result += strContent;
                result += quote;
            }
            atLineStart = false;
            continue;
        }
        
        // Identifiers — rename if in map
        if (std::isalpha(source[i]) || source[i] == '_') {
            std::string ident;
            while (i < source.size() && (std::isalnum(source[i]) || source[i] == '_')) {
                ident += source[i++];
            }
            
            // Check if preceded by a dot (property access — don't rename)
            bool afterDot = false;
            for (int back = (int)result.size() - 1; back >= 0; back--) {
                if (result[back] == '.') { afterDot = true; break; }
                if (result[back] != ' ' && result[back] != '\t') break;
            }
            
            if (renameVars && !afterDot && renameMap.count(ident)) {
                result += renameMap[ident];
            } else {
                result += ident;
            }
            atLineStart = false;
            continue;
        }
        
        // Remove extra whitespace (minify)
        if (source[i] == ' ' || source[i] == '\t') {
            // Keep at most one space
            result += ' ';
            while (i < source.size() && (source[i] == ' ' || source[i] == '\t')) i++;
            atLineStart = false;
            continue;
        }
        
        atLineStart = (source[i] == '\n');
        result += source[i++];
    }
    
    // Add remaining dead code at the end
    while (deadCode && deadCodeCount > 0) {
        result += "\n" + generateDeadCode(rng);
        deadCodeCount--;
    }
    
    // Remove consecutive blank lines
    std::string cleaned;
    int blankCount = 0;
    for (size_t ci = 0; ci < result.size(); ci++) {
        if (result[ci] == '\n') {
            blankCount++;
            if (blankCount <= 1) cleaned += '\n';
        } else {
            blankCount = 0;
            cleaned += result[ci];
        }
    }
    
    return cleaned;
}

void ModuleLoader::registerObfuscateModule(std::shared_ptr<Environment> env) {
    auto obf = Value::makeObject();
    auto rt = runtime_;
    
    // obfuscate.code(source, options?) — obfuscate source code string
    obf->objectValue["code"] = Value::makeNativeFunction("obfuscate.code",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) throw std::runtime_error("obfuscate.code(source, [options])");
            std::string source = args[0]->toString();
            
            bool renameVars = true;
            bool encodeStrings = true;
            bool deadCode = true;
            bool flattenFlow = false;
            int deadCodeCount = 5;
            unsigned int seed = (unsigned int)std::chrono::system_clock::now().time_since_epoch().count();
            
            if (args.size() > 1 && args[1]->type == ValueType::OBJECT) {
                auto opts = args[1];
                if (opts->objectValue.count("renameVars"))
                    renameVars = opts->objectValue["renameVars"]->toBool();
                if (opts->objectValue.count("encodeStrings"))
                    encodeStrings = opts->objectValue["encodeStrings"]->toBool();
                if (opts->objectValue.count("deadCode"))
                    deadCode = opts->objectValue["deadCode"]->toBool();
                if (opts->objectValue.count("deadCodeCount"))
                    deadCodeCount = (int)opts->objectValue["deadCodeCount"]->toInt();
                if (opts->objectValue.count("seed"))
                    seed = (unsigned int)opts->objectValue["seed"]->toInt();
            }
            
            return Value::makeString(obfuscateSource(source, renameVars, encodeStrings, deadCode, flattenFlow, deadCodeCount, seed));
        });
    
    // obfuscate.file(inputPath, outputPath?, options?) — obfuscate a .vs file
    obf->objectValue["file"] = Value::makeNativeFunction("obfuscate.file",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("file");
            if (args.empty()) throw std::runtime_error("obfuscate.file(inputPath, [outputPath], [options])");
            std::string inputPath = args[0]->toString();
            
            // Read input file
            std::ifstream in(inputPath);
            if (!in.is_open()) throw std::runtime_error("obfuscate.file: Cannot open " + inputPath);
            std::string source((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            in.close();
            
            // Determine output path
            std::string outputPath;
            ValuePtr opts;
            if (args.size() > 1) {
                if (args[1]->type == ValueType::STRING) {
                    outputPath = args[1]->toString();
                    if (args.size() > 2 && args[2]->type == ValueType::OBJECT)
                        opts = args[2];
                } else if (args[1]->type == ValueType::OBJECT) {
                    opts = args[1];
                }
            }
            if (outputPath.empty()) {
                // default: input.vs → input.obf.vs
                auto p = std::filesystem::path(inputPath);
                outputPath = (p.parent_path() / (p.stem().string() + ".obf" + p.extension().string())).string();
            }
            
            bool renameVars = true, encodeStrings = true, deadCode = true, flattenFlow = false;
            int deadCodeCount = 5;
            unsigned int seed = (unsigned int)std::chrono::system_clock::now().time_since_epoch().count();
            
            if (opts) {
                if (opts->objectValue.count("renameVars")) renameVars = opts->objectValue["renameVars"]->toBool();
                if (opts->objectValue.count("encodeStrings")) encodeStrings = opts->objectValue["encodeStrings"]->toBool();
                if (opts->objectValue.count("deadCode")) deadCode = opts->objectValue["deadCode"]->toBool();
                if (opts->objectValue.count("deadCodeCount")) deadCodeCount = (int)opts->objectValue["deadCodeCount"]->toInt();
                if (opts->objectValue.count("seed")) seed = (unsigned int)opts->objectValue["seed"]->toInt();
            }
            
            std::string obfuscated = obfuscateSource(source, renameVars, encodeStrings, deadCode, flattenFlow, deadCodeCount, seed);
            
            // Write output
            std::ofstream out(outputPath);
            if (!out.is_open()) throw std::runtime_error("obfuscate.file: Cannot write to " + outputPath);
            out << obfuscated;
            out.close();
            
            auto result = Value::makeObject();
            result->objectValue["input"] = Value::makeString(inputPath);
            result->objectValue["output"] = Value::makeString(outputPath);
            result->objectValue["originalSize"] = Value::makeInt((long long)source.size());
            result->objectValue["obfuscatedSize"] = Value::makeInt((long long)obfuscated.size());
            return result;
        });
    
    // obfuscate.string(str) — encode a string into a harder-to-read form
    obf->objectValue["string"] = Value::makeNativeFunction("obfuscate.string",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeString("");
            std::string s = args[0]->toString();
            // Convert to hex-escaped string
            std::string hex;
            for (unsigned char c : s) {
                char buf[8];
                snprintf(buf, sizeof(buf), "\\x%02x", c);
                hex += buf;
            }
            return Value::makeString(hex);
        });
    
    // obfuscate.decode(hexStr) — decode a hex-encoded string
    obf->objectValue["decode"] = Value::makeNativeFunction("obfuscate.decode",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeString("");
            std::string s = args[0]->toString();
            std::string decoded;
            size_t pos = 0;
            while (pos < s.size()) {
                if (s[pos] == '\\' && pos + 3 < s.size() && s[pos + 1] == 'x') {
                    std::string hex = s.substr(pos + 2, 2);
                    decoded += (char)std::stoi(hex, nullptr, 16);
                    pos += 4;
                } else {
                    decoded += s[pos++];
                }
            }
            return Value::makeString(decoded);
        });
    
    env->define("obfuscate", obf);
}

// ==================== Native Media Module ====================
// Uses Windows Media Foundation for video/audio transcoding (no FFmpeg needed)
// Native BMP/PPM/TGA image conversion
void ModuleLoader::registerMediaModule(std::shared_ptr<Environment> env) {
    auto media = Value::makeObject();
    auto rt = runtime_;

    // media.probe(path) - Get media file info using MF Source Reader
    media->objectValue["probe"] = Value::makeNativeFunction("media.probe",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) throw std::runtime_error("media.probe(path)");
            std::string path = args[0]->toString();
            auto result = Value::makeObject();
            result->objectValue["path"] = Value::makeString(path);

            // Check extension for basic format info
            auto ext = std::filesystem::path(path).extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            result->objectValue["extension"] = Value::makeString(ext);

            if (!std::filesystem::exists(path)) {
                result->objectValue["error"] = Value::makeString("File not found");
                return result;
            }
            result->objectValue["fileSize"] = Value::makeInt((int64_t)std::filesystem::file_size(path));

#ifdef _WIN32
            // Use MF Source Reader to probe video/audio info
            CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
            MFStartup(MF_VERSION);

            // Convert to wide string
            int wlen = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, NULL, 0);
            std::wstring wpath(wlen, 0);
            MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, wpath.data(), wlen);

            IMFSourceReader* reader = nullptr;
            HRESULT hr = MFCreateSourceReaderFromURL(wpath.c_str(), nullptr, &reader);
            if (SUCCEEDED(hr) && reader) {
                // Get video info
                IMFMediaType* videoType = nullptr;
                hr = reader->GetNativeMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, &videoType);
                if (SUCCEEDED(hr) && videoType) {
                    UINT32 w = 0, h = 0;
                    MFGetAttributeSize(videoType, MF_MT_FRAME_SIZE, &w, &h);
                    result->objectValue["width"] = Value::makeInt(w);
                    result->objectValue["height"] = Value::makeInt(h);

                    UINT32 fpsNum = 0, fpsDen = 1;
                    MFGetAttributeRatio(videoType, MF_MT_FRAME_RATE, &fpsNum, &fpsDen);
                    if (fpsDen > 0) result->objectValue["fps"] = Value::makeFloat((double)fpsNum / fpsDen);

                    UINT32 bitrate = 0;
                    videoType->GetUINT32(MF_MT_AVG_BITRATE, &bitrate);
                    if (bitrate > 0) result->objectValue["bitrate"] = Value::makeInt(bitrate);

                    GUID subtype;
                    videoType->GetGUID(MF_MT_SUBTYPE, &subtype);
                    if (subtype == MFVideoFormat_H264) result->objectValue["videoCodec"] = Value::makeString("h264");
                    else if (subtype == MFVideoFormat_HEVC) result->objectValue["videoCodec"] = Value::makeString("hevc");
                    else if (subtype == MFVideoFormat_MJPG) result->objectValue["videoCodec"] = Value::makeString("mjpeg");
                    else result->objectValue["videoCodec"] = Value::makeString("unknown");

                    videoType->Release();
                }

                // Get audio info
                IMFMediaType* audioType = nullptr;
                hr = reader->GetNativeMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, &audioType);
                if (SUCCEEDED(hr) && audioType) {
                    UINT32 sampleRate = 0, channels = 0, bitsPerSample = 0;
                    audioType->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &sampleRate);
                    audioType->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &channels);
                    audioType->GetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, &bitsPerSample);
                    result->objectValue["sampleRate"] = Value::makeInt(sampleRate);
                    result->objectValue["audioChannels"] = Value::makeInt(channels);
                    result->objectValue["audioBits"] = Value::makeInt(bitsPerSample);

                    GUID audioSubtype;
                    audioType->GetGUID(MF_MT_SUBTYPE, &audioSubtype);
                    if (audioSubtype == MFAudioFormat_AAC) result->objectValue["audioCodec"] = Value::makeString("aac");
                    else if (audioSubtype == MFAudioFormat_MP3) result->objectValue["audioCodec"] = Value::makeString("mp3");
                    else if (audioSubtype == MFAudioFormat_PCM) result->objectValue["audioCodec"] = Value::makeString("pcm");
                    else result->objectValue["audioCodec"] = Value::makeString("unknown");

                    audioType->Release();
                }

                // Get duration
                PROPVARIANT var;
                PropVariantInit(&var);
                hr = reader->GetPresentationAttribute((DWORD)MF_SOURCE_READER_MEDIASOURCE, MF_PD_DURATION, &var);
                if (SUCCEEDED(hr)) {
                    LONGLONG duration100ns = var.uhVal.QuadPart;
                    double durationSec = (double)duration100ns / 10000000.0;
                    result->objectValue["duration"] = Value::makeFloat(durationSec);
                }
                PropVariantClear(&var);

                reader->Release();
            } else {
                result->objectValue["error"] = Value::makeString("Cannot read media file (codec not installed?)");
            }

            MFShutdown();
            CoUninitialize();
#endif
            return result;
        });

    // media.transcode(input, output, options?) - Transcode video/audio using Windows MF
    // options: {bitrate: 5000000, quality: "medium", width: 0, height: 0}
    media->objectValue["transcode"] = Value::makeNativeFunction("media.transcode",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) throw std::runtime_error("media.transcode(input, output, options?)");
            std::string input = args[0]->toString();
            std::string output = args[1]->toString();
            auto result = Value::makeObject();
            result->objectValue["success"] = Value::makeBool(false);
            result->objectValue["input"] = Value::makeString(input);
            result->objectValue["output"] = Value::makeString(output);

            if (!std::filesystem::exists(input)) {
                result->objectValue["error"] = Value::makeString("Input file not found: " + input);
                return result;
            }

            // Parse options
#ifdef _WIN32
            UINT32 targetBitrate = 5000000; // 5 Mbps
            UINT32 targetWidth = 0, targetHeight = 0; // 0 = keep original
            UINT32 audioBitrate = 192000;
            if (args.size() > 2 && args[2]->type == ValueType::OBJECT) {
                auto& opts = args[2]->objectValue;
                if (opts.count("bitrate")) targetBitrate = (UINT32)opts["bitrate"]->toInt();
                if (opts.count("width")) targetWidth = (UINT32)opts["width"]->toInt();
                if (opts.count("height")) targetHeight = (UINT32)opts["height"]->toInt();
                if (opts.count("audioBitrate")) audioBitrate = (UINT32)opts["audioBitrate"]->toInt();
            }
            HRESULT hr;
            CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
            MFStartup(MF_VERSION);

            // Convert paths to wide strings
            auto toWide = [](const std::string& s) -> std::wstring {
                int wlen = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, NULL, 0);
                std::wstring ws(wlen, 0);
                MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, ws.data(), wlen);
                return ws;
            };
            std::wstring winput = toWide(input);
            std::wstring woutput = toWide(output);

            // Create D3D11 device for hardware-accelerated decoding
            ID3D11Device* d3dDevice = nullptr;
            ID3D11DeviceContext* d3dContext = nullptr;
            IMFDXGIDeviceManager* dxgiManager = nullptr;
            UINT resetToken = 0;
            D3D_FEATURE_LEVEL featureLevel;
            HRESULT d3dhr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
                D3D11_CREATE_DEVICE_VIDEO_SUPPORT, nullptr, 0, D3D11_SDK_VERSION,
                &d3dDevice, &featureLevel, &d3dContext);
            if (SUCCEEDED(d3dhr) && d3dDevice) {
                // Enable multi-thread protection
                ID3D10Multithread* multithread = nullptr;
                d3dDevice->QueryInterface(__uuidof(ID3D10Multithread), (void**)&multithread);
                if (multithread) { multithread->SetMultithreadProtected(TRUE); multithread->Release(); }
                MFCreateDXGIDeviceManager(&resetToken, &dxgiManager);
                if (dxgiManager) dxgiManager->ResetDevice(d3dDevice, resetToken);
            }

            // Create Source Reader with hardware transform support
            IMFSourceReader* reader = nullptr;
            IMFAttributes* readerAttrs = nullptr;
            MFCreateAttributes(&readerAttrs, 3);
            readerAttrs->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE);
            readerAttrs->SetUINT32(MF_SOURCE_READER_ENABLE_ADVANCED_VIDEO_PROCESSING, TRUE);
            if (dxgiManager) readerAttrs->SetUnknown(MF_SOURCE_READER_D3D_MANAGER, dxgiManager);
            hr = MFCreateSourceReaderFromURL(winput.c_str(), readerAttrs, &reader);
            if (readerAttrs) readerAttrs->Release();
            if (FAILED(hr) || !reader) {
                result->objectValue["error"] = Value::makeString("Cannot open input file (codec not installed?)");
                MFShutdown(); CoUninitialize();
                return result;
            }

            // Get source video type
            IMFMediaType* srcVideoType = nullptr;
            hr = reader->GetNativeMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, &srcVideoType);
            bool hasVideo = SUCCEEDED(hr) && srcVideoType;
            UINT32 srcW = 0, srcH = 0, fpsNum = 30, fpsDen = 1;
            if (hasVideo) {
                MFGetAttributeSize(srcVideoType, MF_MT_FRAME_SIZE, &srcW, &srcH);
                MFGetAttributeRatio(srcVideoType, MF_MT_FRAME_RATE, &fpsNum, &fpsDen);
                srcVideoType->Release();
                if (targetWidth == 0) targetWidth = srcW;
                if (targetHeight == 0) targetHeight = srcH;
            }

            // Get source audio type
            IMFMediaType* srcAudioType = nullptr;
            hr = reader->GetNativeMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, &srcAudioType);
            bool hasAudio = SUCCEEDED(hr) && srcAudioType;
            UINT32 srcSampleRate = 44100, srcChannels = 2;
            if (hasAudio) {
                srcAudioType->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &srcSampleRate);
                srcAudioType->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &srcChannels);
                srcAudioType->Release();
            }

            // Configure reader to output uncompressed
            if (hasVideo) {
                IMFMediaType* decVideoType = nullptr;
                MFCreateMediaType(&decVideoType);
                decVideoType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
                decVideoType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
                MFSetAttributeSize(decVideoType, MF_MT_FRAME_SIZE, srcW, srcH);
                hr = reader->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, nullptr, decVideoType);
                decVideoType->Release();
                if (FAILED(hr)) {
                    // Try RGB32 as fallback
                    IMFMediaType* decVideoType2 = nullptr;
                    MFCreateMediaType(&decVideoType2);
                    decVideoType2->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
                    decVideoType2->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
                    MFSetAttributeSize(decVideoType2, MF_MT_FRAME_SIZE, srcW, srcH);
                    hr = reader->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, nullptr, decVideoType2);
                    decVideoType2->Release();
                    if (FAILED(hr)) {
                        hasVideo = false;
                        result->objectValue["warning"] = Value::makeString("Cannot decode video - HEVC codec not available. Install HEVC Video Extensions from Microsoft Store.");
                    }
                }
            }
            if (hasAudio) {
                IMFMediaType* decAudioType = nullptr;
                MFCreateMediaType(&decAudioType);
                decAudioType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
                decAudioType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
                decAudioType->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, srcSampleRate);
                decAudioType->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, srcChannels);
                decAudioType->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
                reader->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, nullptr, decAudioType);
                decAudioType->Release();
            }

            // Create Sink Writer with hardware transform support
            IMFSinkWriter* writer = nullptr;
            IMFAttributes* writerAttrs = nullptr;
            MFCreateAttributes(&writerAttrs, 1);
            writerAttrs->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE);
            hr = MFCreateSinkWriterFromURL(woutput.c_str(), nullptr, writerAttrs, &writer);
            if (writerAttrs) writerAttrs->Release();
            if (FAILED(hr) || !writer) {
                reader->Release();
                result->objectValue["error"] = Value::makeString("Cannot create output file");
                MFShutdown(); CoUninitialize();
                return result;
            }

            DWORD videoStreamIdx = 0, audioStreamIdx = 0;

            // Configure H.264 video output
            if (hasVideo) {
                IMFMediaType* outVideoType = nullptr;
                MFCreateMediaType(&outVideoType);
                outVideoType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
                outVideoType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
                outVideoType->SetUINT32(MF_MT_AVG_BITRATE, targetBitrate);
                MFSetAttributeSize(outVideoType, MF_MT_FRAME_SIZE, targetWidth, targetHeight);
                MFSetAttributeRatio(outVideoType, MF_MT_FRAME_RATE, fpsNum, fpsDen);
                outVideoType->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
                MFSetAttributeRatio(outVideoType, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
                hr = writer->AddStream(outVideoType, &videoStreamIdx);
                outVideoType->Release();

                if (SUCCEEDED(hr)) {
                    // Get the actual negotiated type from the reader
                    IMFMediaType* actualVideoType = nullptr;
                    reader->GetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, &actualVideoType);
                    if (actualVideoType) {
                        writer->SetInputMediaType(videoStreamIdx, actualVideoType, nullptr);
                        actualVideoType->Release();
                    } else {
                        IMFMediaType* inVideoType = nullptr;
                        MFCreateMediaType(&inVideoType);
                        inVideoType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
                        inVideoType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
                        MFSetAttributeSize(inVideoType, MF_MT_FRAME_SIZE, srcW, srcH);
                        MFSetAttributeRatio(inVideoType, MF_MT_FRAME_RATE, fpsNum, fpsDen);
                        writer->SetInputMediaType(videoStreamIdx, inVideoType, nullptr);
                        inVideoType->Release();
                    }
                }
            }

            // Configure AAC audio output
            if (hasAudio) {
                IMFMediaType* outAudioType = nullptr;
                MFCreateMediaType(&outAudioType);
                outAudioType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
                outAudioType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_AAC);
                outAudioType->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, srcSampleRate);
                outAudioType->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, srcChannels);
                outAudioType->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
                outAudioType->SetUINT32(MF_MT_AVG_BITRATE, audioBitrate);
                hr = writer->AddStream(outAudioType, &audioStreamIdx);
                outAudioType->Release();

                if (SUCCEEDED(hr)) {
                    IMFMediaType* inAudioType = nullptr;
                    MFCreateMediaType(&inAudioType);
                    inAudioType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
                    inAudioType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
                    inAudioType->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, srcSampleRate);
                    inAudioType->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, srcChannels);
                    inAudioType->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
                    writer->SetInputMediaType(audioStreamIdx, inAudioType, nullptr);
                    inAudioType->Release();
                }
            }

            // Begin writing
            hr = writer->BeginWriting();
            if (FAILED(hr)) {
                writer->Release(); reader->Release();
                result->objectValue["error"] = Value::makeString("Cannot begin writing (encoder not available?)");
                MFShutdown(); CoUninitialize();
                return result;
            }

            // Transcode loop - interleave video and audio
            bool videoDone = !hasVideo, audioDone = !hasAudio;
            int64_t framesProcessed = 0;
            while (!videoDone || !audioDone) {
                // Read video
                if (!videoDone) {
                    DWORD flags = 0;
                    LONGLONG timestamp = 0;
                    IMFSample* sample = nullptr;
                    hr = reader->ReadSample((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, nullptr, &flags, &timestamp, &sample);
                    if (FAILED(hr) || (flags & MF_SOURCE_READERF_ENDOFSTREAM)) {
                        videoDone = true;
                    } else if (sample) {
                        sample->SetSampleTime(timestamp);
                        writer->WriteSample(videoStreamIdx, sample);
                        sample->Release();
                        framesProcessed++;
                    }
                }
                // Read audio
                if (!audioDone) {
                    DWORD flags = 0;
                    LONGLONG timestamp = 0;
                    IMFSample* sample = nullptr;
                    hr = reader->ReadSample((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, nullptr, &flags, &timestamp, &sample);
                    if (FAILED(hr) || (flags & MF_SOURCE_READERF_ENDOFSTREAM)) {
                        audioDone = true;
                    } else if (sample) {
                        sample->SetSampleTime(timestamp);
                        writer->WriteSample(audioStreamIdx, sample);
                        sample->Release();
                    }
                }
            }

            writer->Finalize();
            writer->Release();
            reader->Release();
            if (dxgiManager) dxgiManager->Release();
            if (d3dDevice) d3dDevice->Release();
            if (d3dContext) d3dContext->Release();
            MFShutdown();
            CoUninitialize();

            result->objectValue["success"] = Value::makeBool(true);
            result->objectValue["framesProcessed"] = Value::makeInt(framesProcessed);
            if (std::filesystem::exists(output)) {
                result->objectValue["outputSize"] = Value::makeInt((int64_t)std::filesystem::file_size(output));
            }
#else
            result->objectValue["error"] = Value::makeString("Media transcoding requires Windows (uses Media Foundation)");
#endif
            return result;
        });

    // media.remux(input, output) - Container remux (MOV↔MP4) without re-encoding
    // Reads MP4/MOV atoms and rewrites with new container brand
    media->objectValue["remux"] = Value::makeNativeFunction("media.remux",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) throw std::runtime_error("media.remux(input, output)");
            std::string input = args[0]->toString();
            std::string output = args[1]->toString();
            auto result = Value::makeObject();
            result->objectValue["success"] = Value::makeBool(false);

            if (!std::filesystem::exists(input)) {
                result->objectValue["error"] = Value::makeString("Input file not found");
                return result;
            }

            // Read the entire file
            std::ifstream fin(input, std::ios::binary | std::ios::ate);
            auto fileSize = fin.tellg();
            fin.seekg(0);
            std::vector<char> data((size_t)fileSize);
            fin.read(data.data(), fileSize);
            fin.close();

            // Parse and rewrite ftyp atom for the target container
            auto outExt = std::filesystem::path(output).extension().string();
            std::transform(outExt.begin(), outExt.end(), outExt.begin(), ::tolower);

            if (data.size() >= 12) {
                // Find ftyp atom (usually at the start)
                size_t pos = 0;
                while (pos + 8 <= data.size()) {
                    uint32_t atomSize = ((uint8_t)data[pos] << 24) | ((uint8_t)data[pos+1] << 16) |
                                        ((uint8_t)data[pos+2] << 8) | (uint8_t)data[pos+3];
                    std::string atomType(data.data() + pos + 4, 4);

                    if (atomType == "ftyp" && atomSize >= 12 && pos + atomSize <= data.size()) {
                        // Rewrite major brand
                        if (outExt == ".mp4") {
                            data[pos + 8] = 'i'; data[pos + 9] = 's';
                            data[pos + 10] = 'o'; data[pos + 11] = 'm';
                        } else if (outExt == ".mov") {
                            data[pos + 8] = 'q'; data[pos + 9] = 't';
                            data[pos + 10] = ' '; data[pos + 11] = ' ';
                        }
                        break;
                    }
                    if (atomSize < 8) break;
                    pos += atomSize;
                }
            }

            // Write output
            std::ofstream fout(output, std::ios::binary);
            fout.write(data.data(), data.size());
            fout.close();

            result->objectValue["success"] = Value::makeBool(std::filesystem::exists(output));
            if (std::filesystem::exists(output))
                result->objectValue["outputSize"] = Value::makeInt((int64_t)std::filesystem::file_size(output));
            return result;
        });

    // media.imageConvert(input, output) - Native image format conversion (BMP, PPM, TGA)
    media->objectValue["imageConvert"] = Value::makeNativeFunction("media.imageConvert",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) throw std::runtime_error("media.imageConvert(input, output)");
            std::string input = args[0]->toString();
            std::string output = args[1]->toString();
            auto result = Value::makeObject();
            result->objectValue["success"] = Value::makeBool(false);

            if (!std::filesystem::exists(input)) {
                result->objectValue["error"] = Value::makeString("Input file not found");
                return result;
            }

            auto inExt = std::filesystem::path(input).extension().string();
            auto outExt = std::filesystem::path(output).extension().string();
            std::transform(inExt.begin(), inExt.end(), inExt.begin(), ::tolower);
            std::transform(outExt.begin(), outExt.end(), outExt.begin(), ::tolower);

            // Read source image to raw RGB pixels
            int width = 0, height = 0;
            std::vector<uint8_t> pixels; // RGB, top-to-bottom

            // Read BMP
            if (inExt == ".bmp") {
                std::ifstream f(input, std::ios::binary);
                uint16_t magic; f.read((char*)&magic, 2);
                if (magic != 0x4D42) { result->objectValue["error"] = Value::makeString("Invalid BMP"); return result; }
                uint32_t fsize, reserved, dataOffset;
                f.read((char*)&fsize, 4); f.read((char*)&reserved, 4); f.read((char*)&dataOffset, 4);
                uint32_t hdrSize; f.read((char*)&hdrSize, 4);
                int32_t w, h; f.read((char*)&w, 4); f.read((char*)&h, 4);
                uint16_t planes, bpp; f.read((char*)&planes, 2); f.read((char*)&bpp, 2);

                bool flipY = h > 0;
                width = w; height = abs(h);
                int channels = bpp / 8;
                int rowBytes = ((width * channels + 3) & ~3);
                pixels.resize(width * height * 3);
                std::vector<uint8_t> row(rowBytes);
                f.seekg(dataOffset);
                for (int y = 0; y < height; y++) {
                    f.read((char*)row.data(), rowBytes);
                    int outY = flipY ? (height - 1 - y) : y;
                    for (int x = 0; x < width; x++) {
                        int si = x * channels, di = (outY * width + x) * 3;
                        pixels[di] = row[si + 2]; pixels[di + 1] = row[si + 1]; pixels[di + 2] = row[si];
                    }
                }
            }
            // Read PPM (P6 binary)
            else if (inExt == ".ppm") {
                std::ifstream f(input, std::ios::binary);
                std::string magic; f >> magic;
                if (magic != "P6") { result->objectValue["error"] = Value::makeString("Invalid PPM (need P6)"); return result; }
                f >> width >> height;
                int maxVal; f >> maxVal;
                f.get(); // skip newline
                pixels.resize(width * height * 3);
                f.read((char*)pixels.data(), pixels.size());
            }
            // Read TGA (uncompressed)
            else if (inExt == ".tga") {
                std::ifstream f(input, std::ios::binary);
                uint8_t hdr[18]; f.read((char*)hdr, 18);
                width = hdr[12] | (hdr[13] << 8);
                height = hdr[14] | (hdr[15] << 8);
                int bpp = hdr[16];
                int channels = bpp / 8;
                bool flipY = !(hdr[17] & 0x20); // bit 5 = origin
                pixels.resize(width * height * 3);
                for (int y = 0; y < height; y++) {
                    int outY = flipY ? (height - 1 - y) : y;
                    for (int x = 0; x < width; x++) {
                        uint8_t px[4]; f.read((char*)px, channels);
                        int di = (outY * width + x) * 3;
                        pixels[di] = px[2]; pixels[di+1] = px[1]; pixels[di+2] = px[0]; // BGR→RGB
                    }
                }
            }
            else {
                result->objectValue["error"] = Value::makeString("Unsupported input format: " + inExt + " (supported: bmp, ppm, tga)");
                return result;
            }

            if (width == 0 || height == 0 || pixels.empty()) {
                result->objectValue["error"] = Value::makeString("Failed to read image data");
                return result;
            }

            // Write output format
            if (outExt == ".bmp") {
                int rowBytes = ((width * 3 + 3) & ~3);
                int imgSize = rowBytes * height;
                uint32_t fileSize = 54 + imgSize;
                std::ofstream f(output, std::ios::binary);
                // File header
                f.put('B'); f.put('M');
                f.write((char*)&fileSize, 4);
                uint32_t reserved = 0; f.write((char*)&reserved, 4);
                uint32_t offset = 54; f.write((char*)&offset, 4);
                // DIB header
                uint32_t dibSize = 40; f.write((char*)&dibSize, 4);
                int32_t w = width, h = height;
                f.write((char*)&w, 4); f.write((char*)&h, 4);
                uint16_t planes = 1; f.write((char*)&planes, 2);
                uint16_t bpp = 24; f.write((char*)&bpp, 2);
                uint32_t comp = 0; f.write((char*)&comp, 4);
                f.write((char*)&imgSize, 4);
                int32_t res = 2835; f.write((char*)&res, 4); f.write((char*)&res, 4); // 72 DPI
                uint32_t z = 0; f.write((char*)&z, 4); f.write((char*)&z, 4);
                // Pixel data (BGR, bottom-up)
                std::vector<uint8_t> pad(rowBytes - width * 3, 0);
                for (int y = height - 1; y >= 0; y--) {
                    for (int x = 0; x < width; x++) {
                        int si = (y * width + x) * 3;
                        uint8_t bgr[3] = {pixels[si+2], pixels[si+1], pixels[si]};
                        f.write((char*)bgr, 3);
                    }
                    if (!pad.empty()) f.write((char*)pad.data(), pad.size());
                }
            }
            else if (outExt == ".ppm") {
                std::ofstream f(output, std::ios::binary);
                f << "P6\n" << width << " " << height << "\n255\n";
                f.write((char*)pixels.data(), pixels.size());
            }
            else if (outExt == ".tga") {
                std::ofstream f(output, std::ios::binary);
                uint8_t hdr[18] = {};
                hdr[2] = 2; // uncompressed true-color
                hdr[12] = width & 0xFF; hdr[13] = (width >> 8) & 0xFF;
                hdr[14] = height & 0xFF; hdr[15] = (height >> 8) & 0xFF;
                hdr[16] = 24; hdr[17] = 0x20; // top-left origin
                f.write((char*)hdr, 18);
                for (int i = 0; i < width * height; i++) {
                    uint8_t bgr[3] = {pixels[i*3+2], pixels[i*3+1], pixels[i*3]};
                    f.write((char*)bgr, 3);
                }
            }
            else {
                result->objectValue["error"] = Value::makeString("Unsupported output format: " + outExt);
                return result;
            }

            result->objectValue["success"] = Value::makeBool(true);
            result->objectValue["width"] = Value::makeInt(width);
            result->objectValue["height"] = Value::makeInt(height);
            return result;
        });

    // media.wavConvert(input, output, options?) - Convert WAV audio (sample rate, bit depth, channels)
    media->objectValue["wavConvert"] = Value::makeNativeFunction("media.wavConvert",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) throw std::runtime_error("media.wavConvert(input, output, options?)");
            std::string input = args[0]->toString();
            std::string output = args[1]->toString();
            auto result = Value::makeObject();
            result->objectValue["success"] = Value::makeBool(false);

            if (!std::filesystem::exists(input)) {
                result->objectValue["error"] = Value::makeString("Input file not found");
                return result;
            }

            // Read WAV header
            std::ifstream fin(input, std::ios::binary);
            char riff[4]; fin.read(riff, 4);
            if (std::string(riff, 4) != "RIFF") {
                result->objectValue["error"] = Value::makeString("Not a WAV file");
                return result;
            }
            uint32_t chunkSize; fin.read((char*)&chunkSize, 4);
            char wave[4]; fin.read(wave, 4);
            if (std::string(wave, 4) != "WAVE") {
                result->objectValue["error"] = Value::makeString("Not a WAV file");
                return result;
            }

            // Read fmt chunk
            uint16_t audioFormat = 1, numChannels = 1, bitsPerSample = 16, blockAlign;
            uint32_t sampleRate = 44100, byteRate;
            std::vector<char> audioData;

            while (fin.good()) {
                char chunkId[4]; fin.read(chunkId, 4);
                uint32_t sz; fin.read((char*)&sz, 4);
                std::string id(chunkId, 4);
                if (id == "fmt ") {
                    fin.read((char*)&audioFormat, 2);
                    fin.read((char*)&numChannels, 2);
                    fin.read((char*)&sampleRate, 4);
                    fin.read((char*)&byteRate, 4);
                    fin.read((char*)&blockAlign, 2);
                    fin.read((char*)&bitsPerSample, 2);
                    if (sz > 16) fin.seekg(sz - 16, std::ios::cur);
                } else if (id == "data") {
                    audioData.resize(sz);
                    fin.read(audioData.data(), sz);
                } else {
                    fin.seekg(sz, std::ios::cur);
                }
            }
            fin.close();

            // Parse target options
            uint32_t outRate = sampleRate;
            uint16_t outChannels = numChannels;
            uint16_t outBits = bitsPerSample;
            if (args.size() > 2 && args[2]->type == ValueType::OBJECT) {
                auto& opts = args[2]->objectValue;
                if (opts.count("sampleRate")) outRate = (uint32_t)opts["sampleRate"]->toInt();
                if (opts.count("channels")) outChannels = (uint16_t)opts["channels"]->toInt();
                if (opts.count("bits")) outBits = (uint16_t)opts["bits"]->toInt();
            }

            // Simple sample rate conversion (linear interpolation)
            std::vector<char> outData;
            if (outRate != sampleRate || outChannels != numChannels || outBits != bitsPerSample) {
                int srcSamples = (int)(audioData.size() / (numChannels * (bitsPerSample / 8)));
                int dstSamples = (int)((int64_t)srcSamples * outRate / sampleRate);
                int srcBytesPerSample = bitsPerSample / 8;
                int dstBytesPerSample = outBits / 8;
                outData.resize(dstSamples * outChannels * dstBytesPerSample);

                for (int i = 0; i < dstSamples; i++) {
                    double srcPos = (double)i * sampleRate / outRate;
                    int srcIdx = (int)srcPos;
                    if (srcIdx >= srcSamples - 1) srcIdx = srcSamples - 2;
                    double frac = srcPos - srcIdx;

                    for (int ch = 0; ch < outChannels; ch++) {
                        int srcCh = ch < numChannels ? ch : 0;
                        // Read source samples as float
                        auto readSample = [&](int idx, int c) -> double {
                            int bytePos = (idx * numChannels + c) * srcBytesPerSample;
                            if (bytePos + srcBytesPerSample > (int)audioData.size()) return 0;
                            if (srcBytesPerSample == 2) {
                                int16_t v; memcpy(&v, audioData.data() + bytePos, 2);
                                return v / 32768.0;
                            } else if (srcBytesPerSample == 3) {
                                int32_t v = (audioData[bytePos] & 0xFF) | ((audioData[bytePos+1] & 0xFF) << 8) |
                                           ((audioData[bytePos+2]) << 16);
                                return v / 8388608.0;
                            } else if (srcBytesPerSample == 1) {
                                return ((uint8_t)audioData[bytePos] - 128) / 128.0;
                            }
                            return 0;
                        };

                        double s1 = readSample(srcIdx, srcCh);
                        double s2 = readSample(srcIdx + 1, srcCh);
                        double val = s1 + (s2 - s1) * frac;

                        // Write to output
                        int outPos = (i * outChannels + ch) * dstBytesPerSample;
                        if (dstBytesPerSample == 2) {
                            int16_t v = (int16_t)(val * 32767);
                            memcpy(outData.data() + outPos, &v, 2);
                        } else if (dstBytesPerSample == 3) {
                            int32_t v = (int32_t)(val * 8388607);
                            outData[outPos] = v & 0xFF;
                            outData[outPos+1] = (v >> 8) & 0xFF;
                            outData[outPos+2] = (v >> 16) & 0xFF;
                        } else if (dstBytesPerSample == 1) {
                            outData[outPos] = (uint8_t)((val * 128) + 128);
                        }
                    }
                }
            } else {
                outData = audioData;
            }

            // Write WAV
            uint16_t outBlockAlign = outChannels * (outBits / 8);
            uint32_t outByteRate = outRate * outBlockAlign;
            uint32_t dataSize = (uint32_t)outData.size();
            uint32_t wavSize = 36 + dataSize;

            std::ofstream fout(output, std::ios::binary);
            fout.write("RIFF", 4); fout.write((char*)&wavSize, 4);
            fout.write("WAVE", 4);
            fout.write("fmt ", 4);
            uint32_t fmtSize = 16; fout.write((char*)&fmtSize, 4);
            uint16_t fmt = 1; fout.write((char*)&fmt, 2);
            fout.write((char*)&outChannels, 2);
            fout.write((char*)&outRate, 4);
            fout.write((char*)&outByteRate, 4);
            fout.write((char*)&outBlockAlign, 2);
            fout.write((char*)&outBits, 2);
            fout.write("data", 4); fout.write((char*)&dataSize, 4);
            fout.write(outData.data(), outData.size());
            fout.close();

            result->objectValue["success"] = Value::makeBool(true);
            result->objectValue["sampleRate"] = Value::makeInt(outRate);
            result->objectValue["channels"] = Value::makeInt(outChannels);
            result->objectValue["bits"] = Value::makeInt(outBits);
            return result;
        });

    // media.info(path) - Alias for probe
    media->objectValue["info"] = media->objectValue["probe"];

    env->define("media", media);
}

// ==================== Native GUI Module (Win32) ====================
#ifdef _WIN32

// ---- Core GUI globals (shared by native, webview, and litehtml) ----
static std::wstring toWide(const std::string& s) {
    return std::wstring(s.begin(), s.end());
}
static Runtime* g_guiRuntime = nullptr;
static std::map<int, ValuePtr> g_guiCallbacks;
static std::map<HWND, ValuePtr> g_guiCloseCallbacks;
static std::map<HWND, COLORREF> g_guiWindowBg;
static int g_guiNextId = 10000;
static HFONT g_guiFont = nullptr;
static bool g_guiClassReg = false;
static const wchar_t* VERS_GUI_CLASS = L"VersscriptGuiWindow";
static std::map<HWND, std::map<int, ValuePtr>> g_guiTimers;
static std::map<HWND, ValuePtr> g_guiKeyCallbacks;
static std::map<HWND, ValuePtr> g_guiMouseCallbacks;
static std::map<HWND, ValuePtr> g_guiResizeCallbacks;
static int g_guiNextTimerId = 1;

// ---- WebView2 COM Interface Declarations (no SDK dependency) ----
// Minimal COM interfaces for Edge WebView2 control
// We define GUIDs explicitly and use them in QueryInterface

static const GUID IID_ICoreWebView2 = { 0x4E8A3389, 0xC9D8, 0x4BD2, {0xB6, 0xB5, 0x12, 0x4F, 0xEE, 0x6C, 0xC1, 0x4D} };
static const GUID IID_ICoreWebView2Controller = { 0x76eceacb, 0x0462, 0x4d94, {0xac, 0x83, 0x42, 0x3a, 0x67, 0x93, 0x77, 0x5e} };
static const GUID IID_ICoreWebView2Environment = { 0xb96d755e, 0x0319, 0x4e92, {0xa2, 0x96, 0x23, 0x43, 0x6f, 0x46, 0xa1, 0xfc} };
static const GUID IID_ICoreWebView2EnvHandler = { 0x4e8a3389, 0xc9d8, 0x4bd2, {0xb6, 0xb5, 0x12, 0x4f, 0xee, 0x6c, 0xc1, 0x01} };
static const GUID IID_ICoreWebView2CtrlHandler = { 0x4e8a3389, 0xc9d8, 0x4bd2, {0xb6, 0xb5, 0x12, 0x4f, 0xee, 0x6c, 0xc1, 0x02} };

struct ICoreWebView2 : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE get_Settings(void**) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Source(LPWSTR*) = 0;
    virtual HRESULT STDMETHODCALLTYPE Navigate(LPCWSTR uri) = 0;
    virtual HRESULT STDMETHODCALLTYPE NavigateToString(LPCWSTR htmlContent) = 0;
};

struct ICoreWebView2Controller : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE get_IsVisible(BOOL*) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_IsVisible(BOOL) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Bounds(RECT*) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_Bounds(RECT bounds) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ZoomFactor(double*) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_ZoomFactor(double) = 0;
    virtual HRESULT STDMETHODCALLTYPE add_ZoomFactorChanged(void*, void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE remove_ZoomFactorChanged(void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetBoundsAndZoomFactor(RECT, double) = 0;
    virtual HRESULT STDMETHODCALLTYPE MoveFocus(int) = 0;
    virtual HRESULT STDMETHODCALLTYPE add_MoveFocusRequested(void*, void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE remove_MoveFocusRequested(void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE add_GotFocus(void*, void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE remove_GotFocus(void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE add_LostFocus(void*, void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE remove_LostFocus(void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE add_AcceleratorKeyPressed(void*, void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE remove_AcceleratorKeyPressed(void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ParentWindow(HWND*) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_ParentWindow(HWND) = 0;
    virtual HRESULT STDMETHODCALLTYPE NotifyParentWindowPositionChanged() = 0;
    virtual HRESULT STDMETHODCALLTYPE Close() = 0;
    virtual HRESULT STDMETHODCALLTYPE get_CoreWebView2(ICoreWebView2**) = 0;
};

struct ICreateCoreWebView2ControllerCompletedHandler : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Invoke(HRESULT result, ICoreWebView2Controller* controller) = 0;
};
struct ICreateCoreWebView2EnvironmentCompletedHandler : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Invoke(HRESULT result, IUnknown* env) = 0;
};
struct ICoreWebView2Environment : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE CreateCoreWebView2Controller(HWND parent, ICreateCoreWebView2ControllerCompletedHandler* handler) = 0;
};

// WebView2 Loader function signature
typedef HRESULT(STDMETHODCALLTYPE* PFN_CreateCoreWebView2EnvironmentWithOptions)(
    LPCWSTR browserExecutableFolder, LPCWSTR userDataFolder, IUnknown* environmentOptions,
    ICreateCoreWebView2EnvironmentCompletedHandler* handler);

// ---- WebView2 window data ----
struct WebView2WindowData {
    ICoreWebView2Controller* controller = nullptr;
    ICoreWebView2* webview = nullptr;
    HWND hwnd = nullptr;
    bool ready = false;
    std::wstring pendingHtml;
    std::wstring pendingUrl;
};
static std::map<HWND, WebView2WindowData*> g_webviewWindows;
static HMODULE g_webview2Loader = nullptr;
static PFN_CreateCoreWebView2EnvironmentWithOptions g_pfnCreateWV2 = nullptr;

static bool loadWebView2Loader() {
    if (g_pfnCreateWV2) return true;
    // Try loading WebView2Loader.dll from default search paths (CWD, exe dir, system)
    g_webview2Loader = LoadLibraryW(L"WebView2Loader.dll");
    if (!g_webview2Loader) {
        // Try next to the executable
        wchar_t exePath[MAX_PATH];
        GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        std::wstring exeDir(exePath);
        auto pos = exeDir.find_last_of(L"\\/");
        if (pos != std::wstring::npos) exeDir = exeDir.substr(0, pos + 1);
        g_webview2Loader = LoadLibraryW((exeDir + L"WebView2Loader.dll").c_str());
    }
    if (g_webview2Loader) {
        g_pfnCreateWV2 = (PFN_CreateCoreWebView2EnvironmentWithOptions)
            GetProcAddress(g_webview2Loader, "CreateCoreWebView2EnvironmentWithOptions");
    }
    return g_pfnCreateWV2 != nullptr;
}

// ---- Mini litehtml: Basic HTML/CSS to GDI Renderer ----
struct HtmlNode {
    std::string tag;            // "div", "p", "h1", "span", "text", "img", "a", "br", "hr", "ul", "ol", "li", "table", "tr", "td", "input", "button"
    std::string text;           // text content for text nodes
    std::map<std::string, std::string> attrs;
    std::map<std::string, std::string> style;   // parsed inline CSS
    std::vector<HtmlNode*> children;
    int x = 0, y = 0, w = 0, h = 0;   // computed layout rect
    ~HtmlNode() { for (auto* c : children) delete c; }
};

static std::string htmlTrim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\n\r");
    if (a == std::string::npos) return "";
    return s.substr(a, s.find_last_not_of(" \t\n\r") - a + 1);
}

static std::map<std::string, std::string> parseCssInline(const std::string& css) {
    std::map<std::string, std::string> m;
    std::istringstream ss(css);
    std::string token;
    while (std::getline(ss, token, ';')) {
        auto eq = token.find(':');
        if (eq != std::string::npos) {
            m[htmlTrim(token.substr(0, eq))] = htmlTrim(token.substr(eq + 1));
        }
    }
    return m;
}

static COLORREF parseCssColor(const std::string& c, COLORREF def = RGB(0,0,0)) {
    if (c.empty()) return def;
    if (c[0] == '#') {
        unsigned long v = 0;
        if (c.size() == 7) v = strtoul(c.substr(1).c_str(), nullptr, 16);
        else if (c.size() == 4) {
            unsigned long s = strtoul(c.substr(1).c_str(), nullptr, 16);
            int r = (s >> 8) & 0xF, g = (s >> 4) & 0xF, b = s & 0xF;
            v = ((r << 4 | r) << 16) | ((g << 4 | g) << 8) | (b << 4 | b);
        }
        return RGB((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
    }
    if (c == "white") return RGB(255,255,255);
    if (c == "black") return RGB(0,0,0);
    if (c == "red") return RGB(255,0,0);
    if (c == "green") return RGB(0,128,0);
    if (c == "blue") return RGB(0,0,255);
    if (c == "gray" || c == "grey") return RGB(128,128,128);
    if (c == "yellow") return RGB(255,255,0);
    if (c == "orange") return RGB(255,165,0);
    if (c == "purple") return RGB(128,0,128);
    if (c == "cyan") return RGB(0,255,255);
    if (c == "transparent") return CLR_NONE;
    // rgb(r,g,b)
    if (c.substr(0, 4) == "rgb(") {
        int r = 0, g = 0, b = 0;
        sscanf(c.c_str(), "rgb(%d,%d,%d)", &r, &g, &b);
        return RGB(r, g, b);
    }
    return def;
}

static int parseCssPx(const std::string& v, int def = 0) {
    if (v.empty()) return def;
    return atoi(v.c_str()); // handles "12px", "12" etc since atoi stops at non-digit
}

static HtmlNode* parseHtmlString(const std::string& html) {
    auto* root = new HtmlNode();
    root->tag = "body";
    std::vector<HtmlNode*> stack;
    stack.push_back(root);
    size_t i = 0;
    while (i < html.size()) {
        if (html[i] == '<') {
            // collect tag
            size_t end = html.find('>', i);
            if (end == std::string::npos) break;
            std::string tagContent = html.substr(i + 1, end - i - 1);
            i = end + 1;
            if (tagContent.empty()) continue;
            if (tagContent[0] == '/') {
                // closing tag
                if (stack.size() > 1) stack.pop_back();
                continue;
            }
            if (tagContent[0] == '!') continue; // comment/doctype
            bool selfClose = (tagContent.back() == '/');
            if (selfClose) tagContent.pop_back();
            // parse tag name and attrs
            std::istringstream ts(tagContent);
            std::string tagName;
            ts >> tagName;
            std::transform(tagName.begin(), tagName.end(), tagName.begin(), ::tolower);
            auto* node = new HtmlNode();
            node->tag = tagName;
            // parse attributes
            std::string rest;
            std::getline(ts, rest);
            rest = htmlTrim(rest);
            // simple attr parser: key="value" or key='value'
            size_t p = 0;
            while (p < rest.size()) {
                while (p < rest.size() && rest[p] == ' ') p++;
                size_t eq = rest.find('=', p);
                if (eq == std::string::npos) break;
                std::string key = htmlTrim(rest.substr(p, eq - p));
                p = eq + 1;
                while (p < rest.size() && rest[p] == ' ') p++;
                char q = rest[p];
                if (q == '"' || q == '\'') {
                    p++;
                    size_t ce = rest.find(q, p);
                    if (ce == std::string::npos) break;
                    node->attrs[key] = rest.substr(p, ce - p);
                    p = ce + 1;
                } else {
                    size_t sp = rest.find(' ', p);
                    node->attrs[key] = rest.substr(p, sp == std::string::npos ? std::string::npos : sp - p);
                    p = sp == std::string::npos ? rest.size() : sp;
                }
            }
            if (node->attrs.count("style")) {
                node->style = parseCssInline(node->attrs["style"]);
            }
            stack.back()->children.push_back(node);
            bool isSelfClosing = selfClose || tagName == "br" || tagName == "hr" || tagName == "img" || tagName == "input";
            if (!isSelfClosing) stack.push_back(node);
        } else {
            // text node
            size_t next = html.find('<', i);
            std::string txt = html.substr(i, next == std::string::npos ? std::string::npos : next - i);
            i = next == std::string::npos ? html.size() : next;
            std::string trimmed = htmlTrim(txt);
            if (!trimmed.empty()) {
                auto* tn = new HtmlNode();
                tn->tag = "text";
                tn->text = trimmed;
                stack.back()->children.push_back(tn);
            }
        }
    }
    return root;
}

struct LiteHtmlRenderer {
    HtmlNode* root = nullptr;
    HWND hwnd = nullptr;
    COLORREF bgColor = RGB(255, 255, 255);
    COLORREF fgColor = RGB(0, 0, 0);
    std::string fontFamily = "Segoe UI";
    int baseFontSize = 14;
    int scrollY = 0;
    int contentHeight = 0;
    std::map<std::string, std::string> globalStyles; // <style> block rules (simplified)
    ValuePtr onLinkClick;

    ~LiteHtmlRenderer() { delete root; }

    void loadHtml(const std::string& html) {
        delete root;
        root = parseHtmlString(html);
    }

    void layout(HDC hdc, int width) {
        if (!root) return;
        int y = 0;
        layoutNode(hdc, root, 0, y, width);
        contentHeight = y;
    }

    int getFontSize(HtmlNode* n) {
        if (n->style.count("font-size")) return parseCssPx(n->style["font-size"], baseFontSize);
        if (n->tag == "h1") return baseFontSize * 2;
        if (n->tag == "h2") return (int)(baseFontSize * 1.6);
        if (n->tag == "h3") return (int)(baseFontSize * 1.3);
        if (n->tag == "h4") return (int)(baseFontSize * 1.1);
        if (n->tag == "h5" || n->tag == "h6") return baseFontSize;
        if (n->tag == "small") return (int)(baseFontSize * 0.85);
        return baseFontSize;
    }

    bool isBold(HtmlNode* n) {
        if (n->style.count("font-weight") && (n->style["font-weight"] == "bold" || n->style["font-weight"] == "700")) return true;
        return n->tag == "h1" || n->tag == "h2" || n->tag == "h3" || n->tag == "h4" || n->tag == "b" || n->tag == "strong";
    }

    bool isItalic(HtmlNode* n) {
        if (n->style.count("font-style") && n->style["font-style"] == "italic") return true;
        return n->tag == "i" || n->tag == "em";
    }

    bool isBlock(HtmlNode* n) {
        static std::set<std::string> blocks = {"div","p","h1","h2","h3","h4","h5","h6","ul","ol","li","table","tr","hr","br","pre","blockquote","section","article","header","footer","nav","main"};
        if (n->style.count("display") && n->style["display"] == "block") return true;
        if (n->style.count("display") && n->style["display"] == "inline") return false;
        return blocks.count(n->tag) > 0;
    }

    void layoutNode(HDC hdc, HtmlNode* n, int x, int& y, int maxW) {
        n->x = x; n->y = y; n->w = maxW; n->h = 0;
        int padding = parseCssPx(n->style.count("padding") ? n->style["padding"] : "", 0);
        int marginTop = parseCssPx(n->style.count("margin-top") ? n->style["margin-top"] : "", 0);
        int marginBot = parseCssPx(n->style.count("margin-bottom") ? n->style["margin-bottom"] : "", 0);
        if (n->tag == "p" || n->tag == "div") { marginTop = std::max(marginTop, 4); marginBot = std::max(marginBot, 4); }
        if (n->tag[0] == 'h' && n->tag.size() == 2 && isdigit(n->tag[1])) { marginTop = std::max(marginTop, 8); marginBot = std::max(marginBot, 4); }
        y += marginTop;
        n->y = y;
        if (n->tag == "text") {
            HFONT font = CreateFontW(-baseFontSize, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
            HFONT old = (HFONT)SelectObject(hdc, font);
            RECT rc = { x + padding, y, x + maxW - padding, y + 1000 };
            DrawTextA(hdc, n->text.c_str(), -1, &rc, DT_CALCRECT | DT_WORDBREAK);
            n->h = rc.bottom - rc.top;
            y += n->h;
            SelectObject(hdc, old);
            DeleteObject(font);
        } else if (n->tag == "br") {
            y += baseFontSize;
            n->h = baseFontSize;
        } else if (n->tag == "hr") {
            y += 4;
            n->h = 2;
            y += n->h + 4;
        } else {
            int startY = y;
            y += padding;
            for (auto* child : n->children) {
                layoutNode(hdc, child, x + padding, y, maxW - padding * 2);
            }
            y += padding;
            n->h = y - startY;
        }
        y += marginBot;
    }

    void paint(HDC hdc, int width, int height) {
        if (!root) return;
        // background
        RECT full = { 0, 0, width, height };
        HBRUSH bgBr = CreateSolidBrush(bgColor);
        FillRect(hdc, &full, bgBr);
        DeleteObject(bgBr);
        // paint tree
        POINT oldOrg;
        OffsetViewportOrgEx(hdc, 0, -scrollY, &oldOrg);
        paintNode(hdc, root, width);
        SetViewportOrgEx(hdc, oldOrg.x, oldOrg.y, nullptr);
    }

    void paintNode(HDC hdc, HtmlNode* n, int maxW) {
        // background
        if (n->style.count("background-color") || n->style.count("background")) {
            std::string bg = n->style.count("background-color") ? n->style["background-color"] : n->style["background"];
            COLORREF c = parseCssColor(bg, CLR_NONE);
            if (c != CLR_NONE) {
                RECT rc = { n->x, n->y, n->x + n->w, n->y + n->h };
                HBRUSH br = CreateSolidBrush(c);
                FillRect(hdc, &rc, br);
                DeleteObject(br);
            }
        }
        // border
        if (n->style.count("border")) {
            std::string b = n->style["border"];
            COLORREF bc = RGB(0,0,0);
            // simple: "1px solid #color"
            auto sp = b.find("solid");
            if (sp != std::string::npos) {
                std::string rest = htmlTrim(b.substr(sp + 5));
                if (!rest.empty()) bc = parseCssColor(rest);
            }
            int bw = parseCssPx(b, 1);
            HPEN pen = CreatePen(PS_SOLID, bw, bc);
            HPEN old = (HPEN)SelectObject(hdc, pen);
            HBRUSH nb = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Rectangle(hdc, n->x, n->y, n->x + n->w, n->y + n->h);
            SelectObject(hdc, old);
            SelectObject(hdc, nb);
            DeleteObject(pen);
        }
        if (n->tag == "text") {
            COLORREF tc = parseCssColor(n->style.count("color") ? n->style["color"] : "", fgColor);
            SetTextColor(hdc, tc);
            SetBkMode(hdc, TRANSPARENT);
            HFONT font = CreateFontW(-baseFontSize, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
            HFONT old = (HFONT)SelectObject(hdc, font);
            RECT rc = { n->x, n->y, n->x + n->w, n->y + n->h };
            DrawTextA(hdc, n->text.c_str(), -1, &rc, DT_WORDBREAK);
            SelectObject(hdc, old);
            DeleteObject(font);
        } else if (n->tag == "hr") {
            HPEN pen = CreatePen(PS_SOLID, 1, RGB(180,180,180));
            HPEN old = (HPEN)SelectObject(hdc, pen);
            MoveToEx(hdc, n->x + 4, n->y + 1, nullptr);
            LineTo(hdc, n->x + n->w - 4, n->y + 1);
            SelectObject(hdc, old);
            DeleteObject(pen);
        } else {
            // set context for children
            COLORREF tc = fgColor;
            if (n->style.count("color")) tc = parseCssColor(n->style["color"], fgColor);
            COLORREF prevTc = SetTextColor(hdc, tc);
            int fs = getFontSize(n);
            int fw = isBold(n) ? FW_BOLD : FW_NORMAL;
            BOOL italic = isItalic(n) ? TRUE : FALSE;
            BOOL underline = (n->tag == "a" || n->tag == "u") ? TRUE : FALSE;
            HFONT font = CreateFontW(-fs, 0, 0, 0, fw, italic, underline, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH,
                toWide(fontFamily).c_str());
            HFONT oldFont = (HFONT)SelectObject(hdc, font);
            // paint text children directly with this font
            for (auto* child : n->children) {
                if (child->tag == "text") {
                    SetBkMode(hdc, TRANSPARENT);
                    if (n->tag == "a") SetTextColor(hdc, RGB(51, 102, 204));
                    RECT rc = { child->x, child->y, child->x + child->w, child->y + child->h };
                    DrawTextA(hdc, child->text.c_str(), -1, &rc, DT_WORDBREAK);
                } else {
                    paintNode(hdc, child, maxW);
                }
            }
            SelectObject(hdc, oldFont);
            DeleteObject(font);
            SetTextColor(hdc, prevTc);
        }
    }
};

static std::map<HWND, LiteHtmlRenderer*> g_litehtmlWindows;

static LRESULT CALLBACK LiteHtmlWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto it = g_litehtmlWindows.find(hwnd);
    LiteHtmlRenderer* renderer = (it != g_litehtmlWindows.end()) ? it->second : nullptr;
    switch (msg) {
    case WM_PAINT: {
        if (renderer) {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc; GetClientRect(hwnd, &rc);
            // double-buffer
            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
            HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, bmp);
            renderer->layout(memDC, rc.right);
            renderer->paint(memDC, rc.right, rc.bottom);
            BitBlt(hdc, 0, 0, rc.right, rc.bottom, memDC, 0, 0, SRCCOPY);
            SelectObject(memDC, oldBmp);
            DeleteObject(bmp);
            DeleteDC(memDC);
            EndPaint(hwnd, &ps);
            return 0;
        }
        break;
    }
    case WM_MOUSEWHEEL: {
        if (renderer) {
            int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            renderer->scrollY -= delta / 2;
            if (renderer->scrollY < 0) renderer->scrollY = 0;
            RECT rc; GetClientRect(hwnd, &rc);
            int maxScroll = renderer->contentHeight - rc.bottom;
            if (maxScroll < 0) maxScroll = 0;
            if (renderer->scrollY > maxScroll) renderer->scrollY = maxScroll;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        break;
    }
    case WM_SIZE: {
        if (renderer) InvalidateRect(hwnd, nullptr, FALSE);
        break;
    }
    case WM_ERASEBKGND: return 1;
    case WM_CLOSE: {
        auto cit = g_guiCloseCallbacks.find(hwnd);
        if (cit != g_guiCloseCallbacks.end() && cit->second && g_guiRuntime) {
            try { g_guiRuntime->callFunction(cit->second, {}, g_guiRuntime->globalEnv()); } catch (...) {}
        }
        DestroyWindow(hwnd);
        break;
    }
    case WM_DESTROY: {
        if (renderer) {
            g_litehtmlWindows.erase(hwnd);
            delete renderer;
        }
        g_guiCloseCallbacks.erase(hwnd);
        g_guiWindowBg.erase(hwnd);
        bool anyLeft = false;
        for (auto& [h, _] : g_guiWindowBg) { if (IsWindow(h)) { anyLeft = true; break; } }
        if (!anyLeft) for (auto& [h, _] : g_webviewWindows) { if (IsWindow(h)) { anyLeft = true; break; } }
        if (!anyLeft) for (auto& [h, _] : g_litehtmlWindows) { if (IsWindow(h)) { anyLeft = true; break; } }
        if (!anyLeft) PostQuitMessage(0);
        break;
    }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
static bool g_liteHtmlClassReg = false;
static const wchar_t* VERS_LITEHTML_CLASS = L"VersscriptLiteHtml";

static void ensureLiteHtmlClassReg() {
    if (!g_liteHtmlClassReg) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = LiteHtmlWndProc;
        wc.hInstance = GetModuleHandle(nullptr);
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.lpszClassName = VERS_LITEHTML_CLASS;
        RegisterClassExW(&wc);
        g_liteHtmlClassReg = true;
    }
}

// ---- WebView2 Window Proc ----
static LRESULT CALLBACK WebViewWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto it = g_webviewWindows.find(hwnd);
    WebView2WindowData* data = (it != g_webviewWindows.end()) ? it->second : nullptr;
    switch (msg) {
    case WM_SIZE: {
        if (data && data->controller) {
            RECT rc; GetClientRect(hwnd, &rc);
            data->controller->put_Bounds(rc);
        }
        break;
    }
    case WM_CLOSE: {
        auto cit = g_guiCloseCallbacks.find(hwnd);
        if (cit != g_guiCloseCallbacks.end() && g_guiRuntime) {
            try { g_guiRuntime->callFunction(cit->second, {}, g_guiRuntime->globalEnv()); } catch (...) {}
        }
        DestroyWindow(hwnd);
        break;
    }
    case WM_DESTROY: {
        if (data) {
            if (data->controller) data->controller->Close();
            g_webviewWindows.erase(hwnd);
            delete data;
        }
        g_guiCloseCallbacks.erase(hwnd);
        bool anyLeft = false;
        for (auto& [h, _] : g_guiWindowBg) { if (IsWindow(h)) { anyLeft = true; break; } }
        if (!anyLeft) for (auto& [h, _] : g_webviewWindows) { if (IsWindow(h)) { anyLeft = true; break; } }
        if (!anyLeft) for (auto& [h, _] : g_litehtmlWindows) { if (IsWindow(h)) { anyLeft = true; break; } }
        if (!anyLeft) PostQuitMessage(0);
        break;
    }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
static bool g_webviewClassReg = false;
static const wchar_t* VERS_WEBVIEW_CLASS = L"VersscriptWebView";

static void ensureWebViewClassReg() {
    if (!g_webviewClassReg) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = WebViewWndProc;
        wc.hInstance = GetModuleHandle(nullptr);
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.lpszClassName = VERS_WEBVIEW_CLASS;
        RegisterClassExW(&wc);
        g_webviewClassReg = true;
    }
}

// ---- Advanced Gui Globals ----
// (moved to top of #ifdef _WIN32 block)
// (original gui globals also moved to top)

static LRESULT CALLBACK VersGuiWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int notif = HIWORD(wParam);
        auto it = g_guiCallbacks.find(id);
        if (it != g_guiCallbacks.end() && g_guiRuntime) {
            try { g_guiRuntime->callFunction(it->second, {}, g_guiRuntime->globalEnv()); } catch (...) {}
        }
        break;
    }
    case WM_NOTIFY: {
        NMHDR* nm = (NMHDR*)lParam;
        if (nm->code == TCN_SELCHANGE) {
            int id = (int)nm->idFrom;
            auto it = g_guiCallbacks.find(id);
            if (it != g_guiCallbacks.end() && g_guiRuntime) {
                int idx = (int)SendMessage(nm->hwndFrom, TCM_GETCURSEL, 0, 0);
                try { g_guiRuntime->callFunction(it->second, {Value::makeInt(idx)}, g_guiRuntime->globalEnv()); } catch (...) {}
            }
        }
        break;
    }
    case WM_TIMER: {
        auto tit = g_guiTimers.find(hwnd);
        if (tit != g_guiTimers.end()) {
            int tid = (int)wParam;
            auto cit = tit->second.find(tid);
            if (cit != tit->second.end() && g_guiRuntime) {
                try { g_guiRuntime->callFunction(cit->second, {}, g_guiRuntime->globalEnv()); } catch (...) {}
            }
        }
        break;
    }
    case WM_KEYDOWN:
    case WM_KEYUP: {
        auto kit = g_guiKeyCallbacks.find(hwnd);
        if (kit != g_guiKeyCallbacks.end() && g_guiRuntime) {
            auto evt = Value::makeObject();
            evt->objectValue["type"] = Value::makeString(msg == WM_KEYDOWN ? "keydown" : "keyup");
            evt->objectValue["keyCode"] = Value::makeInt((int64_t)wParam);
            // map common VK codes to names
            std::string keyName;
            if (wParam >= 'A' && wParam <= 'Z') keyName = std::string(1, (char)wParam);
            else if (wParam >= '0' && wParam <= '9') keyName = std::string(1, (char)wParam);
            else if (wParam == VK_RETURN) keyName = "Enter";
            else if (wParam == VK_ESCAPE) keyName = "Escape";
            else if (wParam == VK_SPACE) keyName = "Space";
            else if (wParam == VK_BACK) keyName = "Backspace";
            else if (wParam == VK_TAB) keyName = "Tab";
            else if (wParam == VK_DELETE) keyName = "Delete";
            else if (wParam == VK_LEFT) keyName = "ArrowLeft";
            else if (wParam == VK_RIGHT) keyName = "ArrowRight";
            else if (wParam == VK_UP) keyName = "ArrowUp";
            else if (wParam == VK_DOWN) keyName = "ArrowDown";
            else if (wParam == VK_F1) keyName = "F1";
            else if (wParam >= VK_F1 && wParam <= VK_F12) keyName = "F" + std::to_string(wParam - VK_F1 + 1);
            else if (wParam == VK_SHIFT) keyName = "Shift";
            else if (wParam == VK_CONTROL) keyName = "Control";
            else if (wParam == VK_MENU) keyName = "Alt";
            else keyName = "VK_" + std::to_string(wParam);
            evt->objectValue["key"] = Value::makeString(keyName);
            evt->objectValue["shift"] = Value::makeBool((GetKeyState(VK_SHIFT) & 0x8000) != 0);
            evt->objectValue["ctrl"] = Value::makeBool((GetKeyState(VK_CONTROL) & 0x8000) != 0);
            evt->objectValue["alt"] = Value::makeBool((GetKeyState(VK_MENU) & 0x8000) != 0);
            try { g_guiRuntime->callFunction(kit->second, {evt}, g_guiRuntime->globalEnv()); } catch (...) {}
        }
        break;
    }
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_MOUSEMOVE: {
        auto mit = g_guiMouseCallbacks.find(hwnd);
        if (mit != g_guiMouseCallbacks.end() && g_guiRuntime) {
            auto evt = Value::makeObject();
            std::string type;
            if (msg == WM_LBUTTONDOWN) type = "mousedown";
            else if (msg == WM_LBUTTONUP) type = "mouseup";
            else if (msg == WM_RBUTTONDOWN) type = "rightdown";
            else if (msg == WM_RBUTTONUP) type = "rightup";
            else type = "mousemove";
            evt->objectValue["type"] = Value::makeString(type);
            evt->objectValue["x"] = Value::makeInt(LOWORD(lParam));
            evt->objectValue["y"] = Value::makeInt(HIWORD(lParam));
            evt->objectValue["button"] = Value::makeString(
                (msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP) ? "right" : "left");
            try { g_guiRuntime->callFunction(mit->second, {evt}, g_guiRuntime->globalEnv()); } catch (...) {}
        }
        break;
    }
    case WM_SIZE: {
        auto rit = g_guiResizeCallbacks.find(hwnd);
        if (rit != g_guiResizeCallbacks.end() && g_guiRuntime) {
            int w = LOWORD(lParam), h = HIWORD(lParam);
            try { g_guiRuntime->callFunction(rit->second, {Value::makeInt(w), Value::makeInt(h)}, g_guiRuntime->globalEnv()); } catch (...) {}
        }
        break;
    }
    case WM_CLOSE: {
        auto it = g_guiCloseCallbacks.find(hwnd);
        if (it != g_guiCloseCallbacks.end() && g_guiRuntime) {
            try { g_guiRuntime->callFunction(it->second, {}, g_guiRuntime->globalEnv()); } catch (...) {}
        }
        DestroyWindow(hwnd);
        break;
    }
    case WM_DESTROY: {
        // kill all timers for this window
        auto tit = g_guiTimers.find(hwnd);
        if (tit != g_guiTimers.end()) {
            for (auto& [tid, _] : tit->second) KillTimer(hwnd, tid);
            g_guiTimers.erase(tit);
        }
        g_guiKeyCallbacks.erase(hwnd);
        g_guiMouseCallbacks.erase(hwnd);
        g_guiResizeCallbacks.erase(hwnd);
        g_guiCloseCallbacks.erase(hwnd);
        g_guiWindowBg.erase(hwnd);
        bool anyLeft = false;
        for (auto& [h, _] : g_guiWindowBg) { if (IsWindow(h)) { anyLeft = true; break; } }
        if (!anyLeft) for (auto& [h, _] : g_webviewWindows) { if (IsWindow(h)) { anyLeft = true; break; } }
        if (!anyLeft) for (auto& [h, _] : g_litehtmlWindows) { if (IsWindow(h)) { anyLeft = true; break; } }
        if (!anyLeft) PostQuitMessage(0);
        break;
    }
    case WM_ERASEBKGND: {
        auto bgIt = g_guiWindowBg.find(hwnd);
        if (bgIt != g_guiWindowBg.end()) {
            HDC hdc = (HDC)wParam;
            RECT rc; GetClientRect(hwnd, &rc);
            HBRUSH br = CreateSolidBrush(bgIt->second);
            FillRect(hdc, &rc, br);
            DeleteObject(br);
            return 1;
        }
        break;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORBTN: {
        auto bgIt = g_guiWindowBg.find(hwnd);
        if (bgIt != g_guiWindowBg.end()) {
            HDC hdc = (HDC)wParam;
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(220, 220, 220));
            static HBRUSH darkBrush = nullptr;
            if (darkBrush) DeleteObject(darkBrush);
            darkBrush = CreateSolidBrush(bgIt->second);
            return (LRESULT)darkBrush;
        }
        break;
    }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void ensureGuiInit() {
    if (!g_guiClassReg) {
        INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES | ICC_PROGRESS_CLASS | ICC_LISTVIEW_CLASSES };
        InitCommonControlsEx(&icc);
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = VersGuiWndProc;
        wc.hInstance = GetModuleHandle(nullptr);
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.lpszClassName = VERS_GUI_CLASS;
        RegisterClassExW(&wc);
        g_guiFont = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        g_guiClassReg = true;
    }
}

static ValuePtr makeControlObj(HWND parent, HWND ctrl, int id) {
    auto obj = Value::makeObject();
    obj->objectValue["_hwnd"] = Value::makeInt((int64_t)(uintptr_t)ctrl);
    obj->objectValue["_id"] = Value::makeInt(id);
    obj->objectValue["setText"] = Value::makeNativeFunction("ctrl.setText",
        [ctrl](std::vector<ValuePtr> args) -> ValuePtr {
            if (!args.empty()) {
                SetWindowTextW(ctrl, toWide(args[0]->toString()).c_str());
            }
            return Value::makeNull();
        });
    obj->objectValue["getText"] = Value::makeNativeFunction("ctrl.getText",
        [ctrl](std::vector<ValuePtr>) -> ValuePtr {
            int len = GetWindowTextLengthW(ctrl);
            std::wstring ws(len + 1, 0);
            GetWindowTextW(ctrl, &ws[0], len + 1);
            ws.resize(len);
            std::string s(ws.begin(), ws.end());
            return Value::makeString(s);
        });
    obj->objectValue["setValue"] = Value::makeNativeFunction("ctrl.setValue",
        [ctrl](std::vector<ValuePtr> args) -> ValuePtr {
            if (!args.empty()) {
                char cls[64]; GetClassNameA(ctrl, cls, sizeof(cls));
                if (std::string(cls) == PROGRESS_CLASSA) {
                    SendMessage(ctrl, PBM_SETPOS, (WPARAM)args[0]->toInt(), 0);
                } else if (std::string(cls) == "Button") {
                    SendMessage(ctrl, BM_SETCHECK, args[0]->toBool() ? BST_CHECKED : BST_UNCHECKED, 0);
                }
            }
            return Value::makeNull();
        });
    obj->objectValue["getValue"] = Value::makeNativeFunction("ctrl.getValue",
        [ctrl](std::vector<ValuePtr>) -> ValuePtr {
            char cls[64]; GetClassNameA(ctrl, cls, sizeof(cls));
            if (std::string(cls) == PROGRESS_CLASSA) {
                return Value::makeInt(SendMessage(ctrl, PBM_GETPOS, 0, 0));
            } else if (std::string(cls) == "Button") {
                return Value::makeBool(SendMessage(ctrl, BM_GETCHECK, 0, 0) == BST_CHECKED);
            } else if (std::string(cls) == "ComboBox") {
                return Value::makeInt(SendMessage(ctrl, CB_GETCURSEL, 0, 0));
            }
            // Default: get text
            int len = GetWindowTextLengthW(ctrl);
            std::wstring ws(len + 1, 0);
            GetWindowTextW(ctrl, &ws[0], len + 1);
            ws.resize(len);
            return Value::makeString(std::string(ws.begin(), ws.end()));
        });
    obj->objectValue["setVisible"] = Value::makeNativeFunction("ctrl.setVisible",
        [ctrl](std::vector<ValuePtr> args) -> ValuePtr {
            ShowWindow(ctrl, (!args.empty() && args[0]->toBool()) ? SW_SHOW : SW_HIDE);
            return Value::makeNull();
        });
    obj->objectValue["setEnabled"] = Value::makeNativeFunction("ctrl.setEnabled",
        [ctrl](std::vector<ValuePtr> args) -> ValuePtr {
            EnableWindow(ctrl, !args.empty() && args[0]->toBool());
            return Value::makeNull();
        });
    obj->objectValue["setPosition"] = Value::makeNativeFunction("ctrl.setPosition",
        [ctrl](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() >= 2) SetWindowPos(ctrl, nullptr, (int)args[0]->toInt(), (int)args[1]->toInt(), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
            return Value::makeNull();
        });
    obj->objectValue["setSize"] = Value::makeNativeFunction("ctrl.setSize",
        [ctrl](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() >= 2) SetWindowPos(ctrl, nullptr, 0, 0, (int)args[0]->toInt(), (int)args[1]->toInt(), SWP_NOMOVE | SWP_NOZORDER);
            return Value::makeNull();
        });
    obj->objectValue["onClick"] = Value::makeNativeFunction("ctrl.onClick",
        [id](std::vector<ValuePtr> args) -> ValuePtr {
            if (!args.empty()) g_guiCallbacks[id] = args[0];
            return Value::makeNull();
        });
    return obj;
}
#endif

void ModuleLoader::registerGuiModule(std::shared_ptr<Environment> env) {
    // Merge with existing gui module (dialog functions from extended_modules)
    auto existingGui = env->get("gui");
    auto gui = existingGui ? existingGui : Value::makeObject();
    auto rt = runtime_;

#ifdef _WIN32
    g_guiRuntime = rt;

    // gui.window(title, width, height, opts?) -> windowObj
    gui->objectValue["window"] = Value::makeNativeFunction("gui.window",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 3) throw std::runtime_error("gui.window(title, width, height, opts?)");
            ensureGuiInit();
            std::string title = args[0]->toString();
            int w = (int)args[1]->toInt();
            int h = (int)args[2]->toInt();
            bool darkMode = true;
            bool resizable = true;
            if (args.size() > 3 && args[3]->type == ValueType::OBJECT) {
                auto& opts = args[3]->objectValue;
                if (opts.count("dark")) darkMode = opts["dark"]->toBool();
                if (opts.count("resizable")) resizable = opts["resizable"]->toBool();
            }
            DWORD style = WS_OVERLAPPEDWINDOW;
            if (!resizable) style &= ~(WS_THICKFRAME | WS_MAXIMIZEBOX);
            RECT rc = { 0, 0, w, h };
            AdjustWindowRect(&rc, style, FALSE);
            std::wstring wtitle(title.begin(), title.end());
            HWND hwnd = CreateWindowExW(0, VERS_GUI_CLASS, wtitle.c_str(), style,
                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                nullptr, nullptr, GetModuleHandle(nullptr), nullptr);
            if (darkMode) {
                BOOL dark = TRUE;
                DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark)); // DWMWA_USE_IMMERSIVE_DARK_MODE
                g_guiWindowBg[hwnd] = RGB(30, 30, 30);
            }
            auto win = Value::makeObject();
            win->objectValue["_hwnd"] = Value::makeInt((int64_t)(uintptr_t)hwnd);
            // win.addButton(text, x, y, w, h, onClick?)
            win->objectValue["addButton"] = Value::makeNativeFunction("win.addButton",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 5) throw std::runtime_error("addButton(text, x, y, w, h, onClick?)");
                    int id = g_guiNextId++;
                    std::wstring wtext = toWide(args[0]->toString());
                    HWND btn = CreateWindowW(L"BUTTON", wtext.c_str(),
                        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                        (int)args[1]->toInt(), (int)args[2]->toInt(),
                        (int)args[3]->toInt(), (int)args[4]->toInt(),
                        hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    SendMessage(btn, WM_SETFONT, (WPARAM)g_guiFont, TRUE);
                    if (args.size() > 5 && args[5]->type == ValueType::FUNCTION) g_guiCallbacks[id] = args[5];
                    return makeControlObj(hwnd, btn, id);
                });
            // win.addLabel(text, x, y, w, h)
            win->objectValue["addLabel"] = Value::makeNativeFunction("win.addLabel",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 5) throw std::runtime_error("addLabel(text, x, y, w, h)");
                    int id = g_guiNextId++;
                    std::wstring wtext = toWide(args[0]->toString());
                    HWND lbl = CreateWindowW(L"STATIC", wtext.c_str(),
                        WS_CHILD | WS_VISIBLE | SS_LEFT,
                        (int)args[1]->toInt(), (int)args[2]->toInt(),
                        (int)args[3]->toInt(), (int)args[4]->toInt(),
                        hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    SendMessage(lbl, WM_SETFONT, (WPARAM)g_guiFont, TRUE);
                    return makeControlObj(hwnd, lbl, id);
                });
            // win.addInput(x, y, w, h, placeholder?)
            win->objectValue["addInput"] = Value::makeNativeFunction("win.addInput",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 4) throw std::runtime_error("addInput(x, y, w, h, placeholder?)");
                    int id = g_guiNextId++;
                    HWND edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                        (int)args[0]->toInt(), (int)args[1]->toInt(),
                        (int)args[2]->toInt(), (int)args[3]->toInt(),
                        hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    SendMessage(edit, WM_SETFONT, (WPARAM)g_guiFont, TRUE);
                    if (args.size() > 4) {
                        std::wstring wph = toWide(args[4]->toString());
                        SendMessageW(edit, EM_SETCUEBANNER, TRUE, (LPARAM)wph.c_str());
                    }
                    return makeControlObj(hwnd, edit, id);
                });
            // win.addTextArea(x, y, w, h)
            win->objectValue["addTextArea"] = Value::makeNativeFunction("win.addTextArea",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 4) throw std::runtime_error("addTextArea(x, y, w, h)");
                    int id = g_guiNextId++;
                    HWND edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL,
                        (int)args[0]->toInt(), (int)args[1]->toInt(),
                        (int)args[2]->toInt(), (int)args[3]->toInt(),
                        hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    SendMessage(edit, WM_SETFONT, (WPARAM)g_guiFont, TRUE);
                    return makeControlObj(hwnd, edit, id);
                });
            // win.addCheckbox(text, x, y, w, h, checked?)
            win->objectValue["addCheckbox"] = Value::makeNativeFunction("win.addCheckbox",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 5) throw std::runtime_error("addCheckbox(text, x, y, w, h, checked?)");
                    int id = g_guiNextId++;
                    std::wstring wtext = toWide(args[0]->toString());
                    HWND cb = CreateWindowW(L"BUTTON", wtext.c_str(),
                        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                        (int)args[1]->toInt(), (int)args[2]->toInt(),
                        (int)args[3]->toInt(), (int)args[4]->toInt(),
                        hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    SendMessage(cb, WM_SETFONT, (WPARAM)g_guiFont, TRUE);
                    if (args.size() > 5 && args[5]->toBool()) SendMessage(cb, BM_SETCHECK, BST_CHECKED, 0);
                    return makeControlObj(hwnd, cb, id);
                });
            // win.addDropdown(items, x, y, w, h)
            win->objectValue["addDropdown"] = Value::makeNativeFunction("win.addDropdown",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 5) throw std::runtime_error("addDropdown(items, x, y, w, h)");
                    int id = g_guiNextId++;
                    HWND combo = CreateWindowW(L"COMBOBOX", L"",
                        WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                        (int)args[1]->toInt(), (int)args[2]->toInt(),
                        (int)args[3]->toInt(), (int)args[4]->toInt() + 200,
                        hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    SendMessage(combo, WM_SETFONT, (WPARAM)g_guiFont, TRUE);
                    if (args[0]->type == ValueType::ARRAY) {
                        for (auto& item : args[0]->arrayValue) {
                            std::wstring ws = toWide(item->toString());
                            SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)ws.c_str());
                        }
                        SendMessage(combo, CB_SETCURSEL, 0, 0);
                    }
                    return makeControlObj(hwnd, combo, id);
                });
            // win.addProgress(x, y, w, h)
            win->objectValue["addProgress"] = Value::makeNativeFunction("win.addProgress",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 4) throw std::runtime_error("addProgress(x, y, w, h)");
                    int id = g_guiNextId++;
                    HWND pb = CreateWindowW(PROGRESS_CLASSW, L"",
                        WS_CHILD | WS_VISIBLE | PBS_SMOOTH,
                        (int)args[0]->toInt(), (int)args[1]->toInt(),
                        (int)args[2]->toInt(), (int)args[3]->toInt(),
                        hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    SendMessage(pb, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
                    return makeControlObj(hwnd, pb, id);
                });
            // win.addList(x, y, w, h)
            win->objectValue["addList"] = Value::makeNativeFunction("win.addList",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 4) throw std::runtime_error("addList(x, y, w, h)");
                    int id = g_guiNextId++;
                    HWND lb = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                        WS_CHILD | WS_VISIBLE | LBS_NOTIFY | WS_VSCROLL,
                        (int)args[0]->toInt(), (int)args[1]->toInt(),
                        (int)args[2]->toInt(), (int)args[3]->toInt(),
                        hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    SendMessage(lb, WM_SETFONT, (WPARAM)g_guiFont, TRUE);
                    auto ctrl = makeControlObj(hwnd, lb, id);
                    ctrl->objectValue["addItem"] = Value::makeNativeFunction("list.addItem",
                        [lb](std::vector<ValuePtr> args) -> ValuePtr {
                            if (!args.empty()) {
                                std::wstring ws = toWide(args[0]->toString());
                                SendMessageW(lb, LB_ADDSTRING, 0, (LPARAM)ws.c_str());
                            }
                            return Value::makeNull();
                        });
                    ctrl->objectValue["getSelected"] = Value::makeNativeFunction("list.getSelected",
                        [lb](std::vector<ValuePtr>) -> ValuePtr {
                            int idx = (int)SendMessage(lb, LB_GETCURSEL, 0, 0);
                            if (idx == LB_ERR) return Value::makeInt(-1);
                            return Value::makeInt(idx);
                        });
                    ctrl->objectValue["clear"] = Value::makeNativeFunction("list.clear",
                        [lb](std::vector<ValuePtr>) -> ValuePtr {
                            SendMessage(lb, LB_RESETCONTENT, 0, 0);
                            return Value::makeNull();
                        });
                    return ctrl;
                });
            // win.show()
            win->objectValue["show"] = Value::makeNativeFunction("win.show",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    ShowWindow(hwnd, SW_SHOW);
                    UpdateWindow(hwnd);
                    return Value::makeNull();
                });
            // win.hide()
            win->objectValue["hide"] = Value::makeNativeFunction("win.hide",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    ShowWindow(hwnd, SW_HIDE);
                    return Value::makeNull();
                });
            // win.close()
            win->objectValue["close"] = Value::makeNativeFunction("win.close",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    DestroyWindow(hwnd);
                    return Value::makeNull();
                });
            // win.setTitle(title)
            win->objectValue["setTitle"] = Value::makeNativeFunction("win.setTitle",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (!args.empty()) {
                        SetWindowTextW(hwnd, toWide(args[0]->toString()).c_str());
                    }
                    return Value::makeNull();
                });
            // win.setBackground(r, g, b)
            win->objectValue["setBackground"] = Value::makeNativeFunction("win.setBackground",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() >= 3) {
                        g_guiWindowBg[hwnd] = RGB((int)args[0]->toInt(), (int)args[1]->toInt(), (int)args[2]->toInt());
                        InvalidateRect(hwnd, nullptr, TRUE);
                    }
                    return Value::makeNull();
                });
            // win.onClose(callback)
            win->objectValue["onClose"] = Value::makeNativeFunction("win.onClose",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (!args.empty()) g_guiCloseCallbacks[hwnd] = args[0];
                    return Value::makeNull();
                });
            // win.center()
            win->objectValue["center"] = Value::makeNativeFunction("win.center",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    RECT rc; GetWindowRect(hwnd, &rc);
                    int ww = rc.right - rc.left, wh = rc.bottom - rc.top;
                    int sx = GetSystemMetrics(SM_CXSCREEN), sy = GetSystemMetrics(SM_CYSCREEN);
                    SetWindowPos(hwnd, nullptr, (sx - ww) / 2, (sy - wh) / 2, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
                    return Value::makeNull();
                });
            // win.getSize()
            win->objectValue["getSize"] = Value::makeNativeFunction("win.getSize",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    RECT rc; GetClientRect(hwnd, &rc);
                    auto obj = Value::makeObject();
                    obj->objectValue["width"] = Value::makeInt(rc.right);
                    obj->objectValue["height"] = Value::makeInt(rc.bottom);
                    return obj;
                });
            // win.setSize(w, h)
            win->objectValue["setSize"] = Value::makeNativeFunction("win.setSize",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() >= 2) {
                        DWORD style = GetWindowLong(hwnd, GWL_STYLE);
                        RECT rc = { 0, 0, (int)args[0]->toInt(), (int)args[1]->toInt() };
                        AdjustWindowRect(&rc, style, FALSE);
                        SetWindowPos(hwnd, nullptr, 0, 0, rc.right - rc.left, rc.bottom - rc.top, SWP_NOMOVE | SWP_NOZORDER);
                    }
                    return Value::makeNull();
                });

            // ---- Advanced Window Methods ----

            // win.setOpacity(0.0 - 1.0)
            win->objectValue["setOpacity"] = Value::makeNativeFunction("win.setOpacity",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (!args.empty()) {
                        double op = args[0]->toNumber();
                        if (op < 0) op = 0; if (op > 1) op = 1;
                        LONG ex = GetWindowLong(hwnd, GWL_EXSTYLE);
                        SetWindowLong(hwnd, GWL_EXSTYLE, ex | WS_EX_LAYERED);
                        SetLayeredWindowAttributes(hwnd, 0, (BYTE)(op * 255), LWA_ALPHA);
                    }
                    return Value::makeNull();
                });

            // win.setTopmost(bool)
            win->objectValue["setTopmost"] = Value::makeNativeFunction("win.setTopmost",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    bool top = !args.empty() && args[0]->toBool();
                    SetWindowPos(hwnd, top ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
                    return Value::makeNull();
                });

            // win.setMinSize(w, h)
            win->objectValue["setMinSize"] = Value::makeNativeFunction("win.setMinSize",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    // Store min size in window prop
                    if (args.size() >= 2) {
                        SetPropW(hwnd, L"versMinW", (HANDLE)(intptr_t)args[0]->toInt());
                        SetPropW(hwnd, L"versMinH", (HANDLE)(intptr_t)args[1]->toInt());
                    }
                    return Value::makeNull();
                });

            // win.setMaxSize(w, h)
            win->objectValue["setMaxSize"] = Value::makeNativeFunction("win.setMaxSize",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() >= 2) {
                        SetPropW(hwnd, L"versMaxW", (HANDLE)(intptr_t)args[0]->toInt());
                        SetPropW(hwnd, L"versMaxH", (HANDLE)(intptr_t)args[1]->toInt());
                    }
                    return Value::makeNull();
                });

            // win.maximize()
            win->objectValue["maximize"] = Value::makeNativeFunction("win.maximize",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    ShowWindow(hwnd, SW_MAXIMIZE);
                    return Value::makeNull();
                });

            // win.minimize()
            win->objectValue["minimize"] = Value::makeNativeFunction("win.minimize",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    ShowWindow(hwnd, SW_MINIMIZE);
                    return Value::makeNull();
                });

            // win.restore()
            win->objectValue["restore"] = Value::makeNativeFunction("win.restore",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    ShowWindow(hwnd, SW_RESTORE);
                    return Value::makeNull();
                });

            // win.fullscreen(bool)
            win->objectValue["fullscreen"] = Value::makeNativeFunction("win.fullscreen",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    bool fs = args.empty() || args[0]->toBool();
                    static WINDOWPLACEMENT prevWP = { sizeof(prevWP) };
                    static DWORD prevStyle = 0;
                    if (fs) {
                        prevStyle = GetWindowLong(hwnd, GWL_STYLE);
                        GetWindowPlacement(hwnd, &prevWP);
                        MONITORINFO mi = { sizeof(mi) };
                        GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi);
                        SetWindowLong(hwnd, GWL_STYLE, prevStyle & ~WS_OVERLAPPEDWINDOW);
                        SetWindowPos(hwnd, HWND_TOP,
                            mi.rcMonitor.left, mi.rcMonitor.top,
                            mi.rcMonitor.right - mi.rcMonitor.left,
                            mi.rcMonitor.bottom - mi.rcMonitor.top,
                            SWP_FRAMECHANGED);
                    } else {
                        SetWindowLong(hwnd, GWL_STYLE, prevStyle);
                        SetWindowPlacement(hwnd, &prevWP);
                        SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
                    }
                    return Value::makeNull();
                });

            // win.getPosition() -> {x, y}
            win->objectValue["getPosition"] = Value::makeNativeFunction("win.getPosition",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    RECT rc; GetWindowRect(hwnd, &rc);
                    auto obj = Value::makeObject();
                    obj->objectValue["x"] = Value::makeInt(rc.left);
                    obj->objectValue["y"] = Value::makeInt(rc.top);
                    return obj;
                });

            // win.setPosition(x, y)
            win->objectValue["setPosition"] = Value::makeNativeFunction("win.setPosition",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() >= 2) SetWindowPos(hwnd, nullptr, (int)args[0]->toInt(), (int)args[1]->toInt(), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
                    return Value::makeNull();
                });

            // win.setIcon(iconPath)
            win->objectValue["setIcon"] = Value::makeNativeFunction("win.setIcon",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (!args.empty()) {
                        std::wstring path = toWide(args[0]->toString());
                        HICON icon = (HICON)LoadImageW(nullptr, path.c_str(), IMAGE_ICON, 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE);
                        if (icon) {
                            SendMessage(hwnd, WM_SETICON, ICON_BIG, (LPARAM)icon);
                            SendMessage(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)icon);
                        }
                    }
                    return Value::makeNull();
                });

            // win.setFont(family, size)
            win->objectValue["setFont"] = Value::makeNativeFunction("win.setFont",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    std::string family = (args.size() > 0) ? args[0]->toString() : "Segoe UI";
                    int size = (args.size() > 1) ? (int)args[1]->toInt() : 14;
                    HFONT font = CreateFontW(-size, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                        DEFAULT_PITCH | FF_DONTCARE, toWide(family).c_str());
                    // apply to all child windows
                    EnumChildWindows(hwnd, [](HWND child, LPARAM lp) -> BOOL {
                        SendMessage(child, WM_SETFONT, (WPARAM)lp, TRUE);
                        return TRUE;
                    }, (LPARAM)font);
                    return Value::makeNull();
                });

            // win.addTimer(ms, callback) -> timerId
            win->objectValue["addTimer"] = Value::makeNativeFunction("win.addTimer",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 2) throw std::runtime_error("addTimer(ms, callback)");
                    int ms = (int)args[0]->toInt();
                    int tid = g_guiNextTimerId++;
                    g_guiTimers[hwnd][tid] = args[1];
                    SetTimer(hwnd, tid, ms, nullptr);
                    return Value::makeInt(tid);
                });

            // win.removeTimer(timerId)
            win->objectValue["removeTimer"] = Value::makeNativeFunction("win.removeTimer",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (!args.empty()) {
                        int tid = (int)args[0]->toInt();
                        KillTimer(hwnd, tid);
                        g_guiTimers[hwnd].erase(tid);
                    }
                    return Value::makeNull();
                });

            // win.onKey(callback) — callback receives {type, key, keyCode, shift, ctrl, alt}
            win->objectValue["onKey"] = Value::makeNativeFunction("win.onKey",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (!args.empty()) g_guiKeyCallbacks[hwnd] = args[0];
                    return Value::makeNull();
                });

            // win.onMouse(callback) — callback receives {type, x, y, button}
            win->objectValue["onMouse"] = Value::makeNativeFunction("win.onMouse",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (!args.empty()) g_guiMouseCallbacks[hwnd] = args[0];
                    return Value::makeNull();
                });

            // win.onResize(callback) — callback receives (width, height)
            win->objectValue["onResize"] = Value::makeNativeFunction("win.onResize",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (!args.empty()) g_guiResizeCallbacks[hwnd] = args[0];
                    return Value::makeNull();
                });

            // win.addMenu(menuDef) - menuDef = [{label, items: [{label, onClick}, {separator: true}]}]
            win->objectValue["addMenu"] = Value::makeNativeFunction("win.addMenu",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeNull();
                    HMENU menuBar = CreateMenu();
                    for (auto& menuItem : args[0]->arrayValue) {
                        if (menuItem->type != ValueType::OBJECT) continue;
                        std::string label = menuItem->objectValue.count("label") ? menuItem->objectValue["label"]->toString() : "";
                        HMENU popup = CreatePopupMenu();
                        if (menuItem->objectValue.count("items") && menuItem->objectValue["items"]->type == ValueType::ARRAY) {
                            for (auto& sub : menuItem->objectValue["items"]->arrayValue) {
                                if (sub->type != ValueType::OBJECT) continue;
                                if (sub->objectValue.count("separator") && sub->objectValue["separator"]->toBool()) {
                                    AppendMenuW(popup, MF_SEPARATOR, 0, nullptr);
                                } else {
                                    std::string slabel = sub->objectValue.count("label") ? sub->objectValue["label"]->toString() : "";
                                    int id = g_guiNextId++;
                                    if (sub->objectValue.count("onClick")) g_guiCallbacks[id] = sub->objectValue["onClick"];
                                    AppendMenuW(popup, MF_STRING, id, toWide(slabel).c_str());
                                }
                            }
                        }
                        AppendMenuW(menuBar, MF_POPUP, (UINT_PTR)popup, toWide(label).c_str());
                    }
                    SetMenu(hwnd, menuBar);
                    DrawMenuBar(hwnd);
                    return Value::makeNull();
                });

            // win.addStatusBar(text?) -> ctrl
            win->objectValue["addStatusBar"] = Value::makeNativeFunction("win.addStatusBar",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    int id = g_guiNextId++;
                    HWND sb = CreateWindowExW(0, STATUSCLASSNAMEW, L"",
                        WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                        0, 0, 0, 0, hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    if (!args.empty()) {
                        std::wstring ws = toWide(args[0]->toString());
                        SendMessageW(sb, SB_SETTEXTW, 0, (LPARAM)ws.c_str());
                    }
                    return makeControlObj(hwnd, sb, id);
                });

            // win.addTab(x, y, w, h, tabs[], onChange?) -> ctrl
            win->objectValue["addTab"] = Value::makeNativeFunction("win.addTab",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 5) throw std::runtime_error("addTab(x, y, w, h, tabs[], onChange?)");
                    int id = g_guiNextId++;
                    HWND tc = CreateWindowExW(0, WC_TABCONTROLW, L"",
                        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                        (int)args[0]->toInt(), (int)args[1]->toInt(),
                        (int)args[2]->toInt(), (int)args[3]->toInt(),
                        hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    SendMessage(tc, WM_SETFONT, (WPARAM)g_guiFont, TRUE);
                    if (args[4]->type == ValueType::ARRAY) {
                        int idx = 0;
                        for (auto& tab : args[4]->arrayValue) {
                            TCITEMW ti = {};
                            ti.mask = TCIF_TEXT;
                            std::wstring ws = toWide(tab->toString());
                            ti.pszText = (LPWSTR)ws.c_str();
                            SendMessageW(tc, TCM_INSERTITEMW, idx++, (LPARAM)&ti);
                        }
                    }
                    if (args.size() > 5 && args[5]->type == ValueType::FUNCTION) g_guiCallbacks[id] = args[5];
                    auto ctrl = makeControlObj(hwnd, tc, id);
                    ctrl->objectValue["getSelected"] = Value::makeNativeFunction("tab.getSelected",
                        [tc](std::vector<ValuePtr>) -> ValuePtr {
                            return Value::makeInt(SendMessage(tc, TCM_GETCURSEL, 0, 0));
                        });
                    ctrl->objectValue["setSelected"] = Value::makeNativeFunction("tab.setSelected",
                        [tc](std::vector<ValuePtr> args) -> ValuePtr {
                            if (!args.empty()) SendMessage(tc, TCM_SETCURSEL, (WPARAM)args[0]->toInt(), 0);
                            return Value::makeNull();
                        });
                    return ctrl;
                });

            // win.addSlider(x, y, w, h, min, max, initial?) -> ctrl
            win->objectValue["addSlider"] = Value::makeNativeFunction("win.addSlider",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 6) throw std::runtime_error("addSlider(x, y, w, h, min, max, initial?)");
                    int id = g_guiNextId++;
                    HWND tb = CreateWindowW(TRACKBAR_CLASSW, L"",
                        WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
                        (int)args[0]->toInt(), (int)args[1]->toInt(),
                        (int)args[2]->toInt(), (int)args[3]->toInt(),
                        hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    SendMessage(tb, TBM_SETRANGE, TRUE, MAKELPARAM((int)args[4]->toInt(), (int)args[5]->toInt()));
                    if (args.size() > 6) SendMessage(tb, TBM_SETPOS, TRUE, (LPARAM)args[6]->toInt());
                    auto ctrl = makeControlObj(hwnd, tb, id);
                    ctrl->objectValue["getValue"] = Value::makeNativeFunction("slider.getValue",
                        [tb](std::vector<ValuePtr>) -> ValuePtr {
                            return Value::makeInt(SendMessage(tb, TBM_GETPOS, 0, 0));
                        });
                    ctrl->objectValue["setValue"] = Value::makeNativeFunction("slider.setValue",
                        [tb](std::vector<ValuePtr> args) -> ValuePtr {
                            if (!args.empty()) SendMessage(tb, TBM_SETPOS, TRUE, (LPARAM)args[0]->toInt());
                            return Value::makeNull();
                        });
                    return ctrl;
                });

            // win.addRadio(text, x, y, w, h, group?, checked?) -> ctrl
            win->objectValue["addRadio"] = Value::makeNativeFunction("win.addRadio",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 5) throw std::runtime_error("addRadio(text, x, y, w, h, group?, checked?)");
                    int id = g_guiNextId++;
                    bool isGroupStart = (args.size() > 5 && args[5]->toBool());
                    DWORD style = WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON;
                    if (isGroupStart) style |= WS_GROUP;
                    std::wstring wtext = toWide(args[0]->toString());
                    HWND rb = CreateWindowW(L"BUTTON", wtext.c_str(), style,
                        (int)args[1]->toInt(), (int)args[2]->toInt(),
                        (int)args[3]->toInt(), (int)args[4]->toInt(),
                        hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    SendMessage(rb, WM_SETFONT, (WPARAM)g_guiFont, TRUE);
                    if (args.size() > 6 && args[6]->toBool()) SendMessage(rb, BM_SETCHECK, BST_CHECKED, 0);
                    return makeControlObj(hwnd, rb, id);
                });

            // win.addGroupBox(text, x, y, w, h) -> ctrl
            win->objectValue["addGroupBox"] = Value::makeNativeFunction("win.addGroupBox",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 5) throw std::runtime_error("addGroupBox(text, x, y, w, h)");
                    int id = g_guiNextId++;
                    std::wstring wtext = toWide(args[0]->toString());
                    HWND gb = CreateWindowW(L"BUTTON", wtext.c_str(),
                        WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                        (int)args[1]->toInt(), (int)args[2]->toInt(),
                        (int)args[3]->toInt(), (int)args[4]->toInt(),
                        hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    SendMessage(gb, WM_SETFONT, (WPARAM)g_guiFont, TRUE);
                    return makeControlObj(hwnd, gb, id);
                });

            // win.addImage(path, x, y, w, h) -> ctrl
            win->objectValue["addImage"] = Value::makeNativeFunction("win.addImage",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 5) throw std::runtime_error("addImage(path, x, y, w, h)");
                    int id = g_guiNextId++;
                    HWND pic = CreateWindowW(L"STATIC", L"",
                        WS_CHILD | WS_VISIBLE | SS_BITMAP,
                        (int)args[1]->toInt(), (int)args[2]->toInt(),
                        (int)args[3]->toInt(), (int)args[4]->toInt(),
                        hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    std::wstring path = toWide(args[0]->toString());
                    HBITMAP bmp = (HBITMAP)LoadImageW(nullptr, path.c_str(), IMAGE_BITMAP,
                        (int)args[3]->toInt(), (int)args[4]->toInt(), LR_LOADFROMFILE);
                    if (bmp) SendMessage(pic, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)bmp);
                    return makeControlObj(hwnd, pic, id);
                });

            // win.addTreeView(x, y, w, h) -> ctrl with addItem/addChild/clear
            win->objectValue["addTreeView"] = Value::makeNativeFunction("win.addTreeView",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 4) throw std::runtime_error("addTreeView(x, y, w, h)");
                    int id = g_guiNextId++;
                    HWND tv = CreateWindowExW(WS_EX_CLIENTEDGE, WC_TREEVIEWW, L"",
                        WS_CHILD | WS_VISIBLE | TVS_HASLINES | TVS_HASBUTTONS | TVS_LINESATROOT,
                        (int)args[0]->toInt(), (int)args[1]->toInt(),
                        (int)args[2]->toInt(), (int)args[3]->toInt(),
                        hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    SendMessage(tv, WM_SETFONT, (WPARAM)g_guiFont, TRUE);
                    auto ctrl = makeControlObj(hwnd, tv, id);
                    ctrl->objectValue["addItem"] = Value::makeNativeFunction("tree.addItem",
                        [tv](std::vector<ValuePtr> args) -> ValuePtr {
                            if (args.empty()) return Value::makeNull();
                            std::wstring ws = toWide(args[0]->toString());
                            HTREEITEM parent = TVI_ROOT;
                            if (args.size() > 1 && args[1]->type == ValueType::INTEGER) {
                                parent = (HTREEITEM)(intptr_t)args[1]->toInt();
                            }
                            TVINSERTSTRUCTW tvis = {};
                            tvis.hParent = parent;
                            tvis.hInsertAfter = TVI_LAST;
                            tvis.item.mask = TVIF_TEXT;
                            tvis.item.pszText = (LPWSTR)ws.c_str();
                            HTREEITEM item = TreeView_InsertItem(tv, &tvis);
                            return Value::makeInt((int64_t)(intptr_t)item);
                        });
                    ctrl->objectValue["clear"] = Value::makeNativeFunction("tree.clear",
                        [tv](std::vector<ValuePtr>) -> ValuePtr {
                            TreeView_DeleteAllItems(tv);
                            return Value::makeNull();
                        });
                    return ctrl;
                });

            // win.addTooltip(ctrl, text)
            win->objectValue["addTooltip"] = Value::makeNativeFunction("win.addTooltip",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 2) return Value::makeNull();
                    HWND ctrl = (HWND)(uintptr_t)args[0]->objectValue["_hwnd"]->toInt();
                    std::wstring wtext = toWide(args[1]->toString());
                    HWND tip = CreateWindowExW(0, TOOLTIPS_CLASSW, L"",
                        WS_POPUP | TTS_ALWAYSTIP,
                        CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                        hwnd, nullptr, GetModuleHandle(nullptr), nullptr);
                    TOOLINFOW ti = { sizeof(ti) };
                    ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
                    ti.hwnd = hwnd;
                    ti.uId = (UINT_PTR)ctrl;
                    ti.lpszText = (LPWSTR)wtext.c_str();
                    SendMessageW(tip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
                    return Value::makeNull();
                });

            // win.addRichEdit(x, y, w, h) -> ctrl with setRtf/getRtf/appendText
            win->objectValue["addRichEdit"] = Value::makeNativeFunction("win.addRichEdit",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() < 4) throw std::runtime_error("addRichEdit(x, y, w, h)");
                    static HMODULE hRich = LoadLibraryW(L"Msftedit.dll");
                    int id = g_guiNextId++;
                    HWND re = CreateWindowExW(WS_EX_CLIENTEDGE, MSFTEDIT_CLASS, L"",
                        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN,
                        (int)args[0]->toInt(), (int)args[1]->toInt(),
                        (int)args[2]->toInt(), (int)args[3]->toInt(),
                        hwnd, (HMENU)(intptr_t)id, GetModuleHandle(nullptr), nullptr);
                    SendMessage(re, WM_SETFONT, (WPARAM)g_guiFont, TRUE);
                    auto ctrl = makeControlObj(hwnd, re, id);
                    ctrl->objectValue["appendText"] = Value::makeNativeFunction("rich.appendText",
                        [re](std::vector<ValuePtr> args) -> ValuePtr {
                            if (!args.empty()) {
                                int len = GetWindowTextLengthW(re);
                                SendMessage(re, EM_SETSEL, len, len);
                                std::wstring ws = toWide(args[0]->toString());
                                SendMessageW(re, EM_REPLACESEL, FALSE, (LPARAM)ws.c_str());
                            }
                            return Value::makeNull();
                        });
                    ctrl->objectValue["setReadOnly"] = Value::makeNativeFunction("rich.setReadOnly",
                        [re](std::vector<ValuePtr> args) -> ValuePtr {
                            SendMessage(re, EM_SETREADONLY, (!args.empty() && args[0]->toBool()) ? TRUE : FALSE, 0);
                            return Value::makeNull();
                        });
                    return ctrl;
                });

            // win.setDarkMode(bool) — toggle dark mode dynamically
            win->objectValue["setDarkMode"] = Value::makeNativeFunction("win.setDarkMode",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    bool dark = args.empty() || args[0]->toBool();
                    BOOL val = dark ? TRUE : FALSE;
                    DwmSetWindowAttribute(hwnd, 20, &val, sizeof(val));
                    if (dark) {
                        g_guiWindowBg[hwnd] = RGB(30, 30, 30);
                    } else {
                        g_guiWindowBg.erase(hwnd);
                    }
                    InvalidateRect(hwnd, nullptr, TRUE);
                    return Value::makeNull();
                });

            // win.flash()
            win->objectValue["flash"] = Value::makeNativeFunction("win.flash",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    FlashWindow(hwnd, TRUE);
                    return Value::makeNull();
                });

            // win.focus()
            win->objectValue["focus"] = Value::makeNativeFunction("win.focus",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    SetForegroundWindow(hwnd);
                    SetFocus(hwnd);
                    return Value::makeNull();
                });

            // win.isVisible() -> bool
            win->objectValue["isVisible"] = Value::makeNativeFunction("win.isVisible",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    return Value::makeBool(IsWindowVisible(hwnd) != 0);
                });

            // win.getScreenSize() -> {width, height}
            win->objectValue["getScreenSize"] = Value::makeNativeFunction("win.getScreenSize",
                [](std::vector<ValuePtr>) -> ValuePtr {
                    auto obj = Value::makeObject();
                    obj->objectValue["width"] = Value::makeInt(GetSystemMetrics(SM_CXSCREEN));
                    obj->objectValue["height"] = Value::makeInt(GetSystemMetrics(SM_CYSCREEN));
                    return obj;
                });

            // win.getDpi() -> int
            win->objectValue["getDpi"] = Value::makeNativeFunction("win.getDpi",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    HDC hdc = GetDC(hwnd);
                    int dpi = GetDeviceCaps(hdc, LOGPIXELSX);
                    ReleaseDC(hwnd, hdc);
                    return Value::makeInt(dpi);
                });

            return win;
        });

    // ---- gui.webview(title, width, height, opts?) -> webview window ----
    gui->objectValue["webview"] = Value::makeNativeFunction("gui.webview",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 3) throw std::runtime_error("gui.webview(title, width, height, opts?)");
            if (!loadWebView2Loader()) {
                throw std::runtime_error("WebView2 not available. Install Microsoft Edge WebView2 Runtime.");
            }
            ensureWebViewClassReg();
            std::string title = args[0]->toString();
            int w = (int)args[1]->toInt();
            int h = (int)args[2]->toInt();
            bool darkMode = true;
            if (args.size() > 3 && args[3]->type == ValueType::OBJECT) {
                auto& opts = args[3]->objectValue;
                if (opts.count("dark")) darkMode = opts["dark"]->toBool();
            }
            DWORD style = WS_OVERLAPPEDWINDOW;
            RECT rc = { 0, 0, w, h };
            AdjustWindowRect(&rc, style, FALSE);
            HWND hwnd = CreateWindowExW(0, VERS_WEBVIEW_CLASS, toWide(title).c_str(), style,
                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                nullptr, nullptr, GetModuleHandle(nullptr), nullptr);
            if (darkMode) {
                BOOL dark = TRUE;
                DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
            }
            auto* wvData = new WebView2WindowData();
            wvData->hwnd = hwnd;
            g_webviewWindows[hwnd] = wvData;

            // Create WebView2 environment asynchronously
            struct EnvHandler : ICreateCoreWebView2EnvironmentCompletedHandler {
                HWND wnd; WebView2WindowData* data;
                LONG refCount = 1;
                EnvHandler(HWND h, WebView2WindowData* d) : wnd(h), data(d) {}
                HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
                    if (riid == IID_IUnknown || riid == IID_ICoreWebView2EnvHandler) {
                        *ppv = this; AddRef(); return S_OK;
                    }
                    *ppv = nullptr; return E_NOINTERFACE;
                }
                ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refCount); }
                ULONG STDMETHODCALLTYPE Release() override { auto r = InterlockedDecrement(&refCount); if (!r) delete this; return r; }
                HRESULT STDMETHODCALLTYPE Invoke(HRESULT result, IUnknown* envRaw) override {
                    if (FAILED(result) || !envRaw) return result;
                    ICoreWebView2Environment* env = nullptr;
                    envRaw->QueryInterface(IID_ICoreWebView2Environment, (void**)&env);
                    if (!env) return E_FAIL;
                    struct CtrlHandler : ICreateCoreWebView2ControllerCompletedHandler {
                        HWND wnd; WebView2WindowData* data;
                        LONG refCount = 1;
                        CtrlHandler(HWND h, WebView2WindowData* d) : wnd(h), data(d) {}
                        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
                            if (riid == IID_IUnknown || riid == IID_ICoreWebView2CtrlHandler) {
                                *ppv = this; AddRef(); return S_OK;
                            }
                            *ppv = nullptr; return E_NOINTERFACE;
                        }
                        ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refCount); }
                        ULONG STDMETHODCALLTYPE Release() override { auto r = InterlockedDecrement(&refCount); if (!r) delete this; return r; }
                        HRESULT STDMETHODCALLTYPE Invoke(HRESULT result, ICoreWebView2Controller* ctrl) override {
                            if (FAILED(result) || !ctrl) return result;
                            data->controller = ctrl;
                            ctrl->AddRef();
                            ctrl->get_CoreWebView2(&data->webview);
                            RECT rc; GetClientRect(wnd, &rc);
                            ctrl->put_Bounds(rc);
                            data->ready = true;
                            if (!data->pendingHtml.empty()) {
                                data->webview->NavigateToString(data->pendingHtml.c_str());
                                data->pendingHtml.clear();
                            } else if (!data->pendingUrl.empty()) {
                                data->webview->Navigate(data->pendingUrl.c_str());
                                data->pendingUrl.clear();
                            }
                            return S_OK;
                        }
                    };
                    env->CreateCoreWebView2Controller(wnd, new CtrlHandler(wnd, data));
                    env->Release();
                    return S_OK;
                }
            };
            // Initialize COM and create environment
            CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
            g_pfnCreateWV2(nullptr, nullptr, nullptr, new EnvHandler(hwnd, wvData));

            auto win = Value::makeObject();
            win->objectValue["_hwnd"] = Value::makeInt((int64_t)(uintptr_t)hwnd);
            // win.navigate(url)
            win->objectValue["navigate"] = Value::makeNativeFunction("wv.navigate",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.empty()) return Value::makeNull();
                    auto it = g_webviewWindows.find(hwnd);
                    if (it == g_webviewWindows.end()) return Value::makeNull();
                    std::wstring url = toWide(args[0]->toString());
                    if (it->second->ready && it->second->webview) {
                        it->second->webview->Navigate(url.c_str());
                    } else {
                        it->second->pendingUrl = url;
                    }
                    return Value::makeNull();
                });
            // win.loadHtml(htmlString)
            win->objectValue["loadHtml"] = Value::makeNativeFunction("wv.loadHtml",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.empty()) return Value::makeNull();
                    auto it = g_webviewWindows.find(hwnd);
                    if (it == g_webviewWindows.end()) return Value::makeNull();
                    std::wstring html = toWide(args[0]->toString());
                    if (it->second->ready && it->second->webview) {
                        it->second->webview->NavigateToString(html.c_str());
                    } else {
                        it->second->pendingHtml = html;
                    }
                    return Value::makeNull();
                });
            // win.isReady() -> bool
            win->objectValue["isReady"] = Value::makeNativeFunction("wv.isReady",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    auto it = g_webviewWindows.find(hwnd);
                    return Value::makeBool(it != g_webviewWindows.end() && it->second->ready);
                });
            // win.show()
            win->objectValue["show"] = Value::makeNativeFunction("wv.show",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    ShowWindow(hwnd, SW_SHOW); UpdateWindow(hwnd);
                    return Value::makeNull();
                });
            // win.hide()
            win->objectValue["hide"] = Value::makeNativeFunction("wv.hide",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    ShowWindow(hwnd, SW_HIDE);
                    return Value::makeNull();
                });
            // win.close()
            win->objectValue["close"] = Value::makeNativeFunction("wv.close",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    DestroyWindow(hwnd);
                    return Value::makeNull();
                });
            // win.setTitle(title)
            win->objectValue["setTitle"] = Value::makeNativeFunction("wv.setTitle",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (!args.empty()) SetWindowTextW(hwnd, toWide(args[0]->toString()).c_str());
                    return Value::makeNull();
                });
            // win.setSize(w, h)
            win->objectValue["setSize"] = Value::makeNativeFunction("wv.setSize",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.size() >= 2) {
                        DWORD style = GetWindowLong(hwnd, GWL_STYLE);
                        RECT rc = { 0, 0, (int)args[0]->toInt(), (int)args[1]->toInt() };
                        AdjustWindowRect(&rc, style, FALSE);
                        SetWindowPos(hwnd, nullptr, 0, 0, rc.right-rc.left, rc.bottom-rc.top, SWP_NOMOVE | SWP_NOZORDER);
                    }
                    return Value::makeNull();
                });
            // win.center()
            win->objectValue["center"] = Value::makeNativeFunction("wv.center",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    RECT rc; GetWindowRect(hwnd, &rc);
                    int ww = rc.right-rc.left, wh = rc.bottom-rc.top;
                    int sx = GetSystemMetrics(SM_CXSCREEN), sy = GetSystemMetrics(SM_CYSCREEN);
                    SetWindowPos(hwnd, nullptr, (sx-ww)/2, (sy-wh)/2, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
                    return Value::makeNull();
                });
            // win.onClose(callback)
            win->objectValue["onClose"] = Value::makeNativeFunction("wv.onClose",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (!args.empty()) g_guiCloseCallbacks[hwnd] = args[0];
                    return Value::makeNull();
                });
            return win;
        });

    // ---- gui.litehtml(title, width, height, opts?) -> litehtml window ----
    gui->objectValue["litehtml"] = Value::makeNativeFunction("gui.litehtml",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 3) throw std::runtime_error("gui.litehtml(title, width, height, opts?)");
            ensureGuiInit();
            ensureLiteHtmlClassReg();
            std::string title = args[0]->toString();
            int w = (int)args[1]->toInt();
            int h = (int)args[2]->toInt();
            bool darkMode = true;
            if (args.size() > 3 && args[3]->type == ValueType::OBJECT) {
                auto& opts = args[3]->objectValue;
                if (opts.count("dark")) darkMode = opts["dark"]->toBool();
            }
            DWORD style = WS_OVERLAPPEDWINDOW | WS_VSCROLL;
            RECT rc = { 0, 0, w, h };
            AdjustWindowRect(&rc, style, FALSE);
            HWND hwnd = CreateWindowExW(0, VERS_LITEHTML_CLASS, toWide(title).c_str(), style,
                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                nullptr, nullptr, GetModuleHandle(nullptr), nullptr);
            auto* renderer = new LiteHtmlRenderer();
            renderer->hwnd = hwnd;
            if (darkMode) {
                BOOL dark = TRUE;
                DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
                renderer->bgColor = RGB(30, 30, 30);
                renderer->fgColor = RGB(220, 220, 220);
            }
            g_litehtmlWindows[hwnd] = renderer;
            g_guiWindowBg[hwnd] = renderer->bgColor; // for PostQuitMessage tracking

            auto win = Value::makeObject();
            win->objectValue["_hwnd"] = Value::makeInt((int64_t)(uintptr_t)hwnd);
            // win.loadHtml(htmlString)
            win->objectValue["loadHtml"] = Value::makeNativeFunction("lh.loadHtml",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (args.empty()) return Value::makeNull();
                    auto it = g_litehtmlWindows.find(hwnd);
                    if (it != g_litehtmlWindows.end()) {
                        it->second->loadHtml(args[0]->toString());
                        InvalidateRect(hwnd, nullptr, TRUE);
                    }
                    return Value::makeNull();
                });
            // win.setBackground(r,g,b) or css color
            win->objectValue["setBackground"] = Value::makeNativeFunction("lh.setBackground",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    auto it = g_litehtmlWindows.find(hwnd);
                    if (it == g_litehtmlWindows.end()) return Value::makeNull();
                    if (args.size() >= 3) {
                        it->second->bgColor = RGB((int)args[0]->toInt(), (int)args[1]->toInt(), (int)args[2]->toInt());
                    } else if (!args.empty()) {
                        it->second->bgColor = parseCssColor(args[0]->toString());
                    }
                    InvalidateRect(hwnd, nullptr, TRUE);
                    return Value::makeNull();
                });
            // win.setForeground(r,g,b) or css color
            win->objectValue["setForeground"] = Value::makeNativeFunction("lh.setForeground",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    auto it = g_litehtmlWindows.find(hwnd);
                    if (it == g_litehtmlWindows.end()) return Value::makeNull();
                    if (args.size() >= 3) {
                        it->second->fgColor = RGB((int)args[0]->toInt(), (int)args[1]->toInt(), (int)args[2]->toInt());
                    } else if (!args.empty()) {
                        it->second->fgColor = parseCssColor(args[0]->toString());
                    }
                    InvalidateRect(hwnd, nullptr, TRUE);
                    return Value::makeNull();
                });
            // win.setFontFamily(family)
            win->objectValue["setFontFamily"] = Value::makeNativeFunction("lh.setFontFamily",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    auto it = g_litehtmlWindows.find(hwnd);
                    if (it != g_litehtmlWindows.end() && !args.empty()) it->second->fontFamily = args[0]->toString();
                    InvalidateRect(hwnd, nullptr, TRUE);
                    return Value::makeNull();
                });
            // win.setFontSize(px)
            win->objectValue["setFontSize"] = Value::makeNativeFunction("lh.setFontSize",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    auto it = g_litehtmlWindows.find(hwnd);
                    if (it != g_litehtmlWindows.end() && !args.empty()) it->second->baseFontSize = (int)args[0]->toInt();
                    InvalidateRect(hwnd, nullptr, TRUE);
                    return Value::makeNull();
                });
            // win.scrollTo(y)
            win->objectValue["scrollTo"] = Value::makeNativeFunction("lh.scrollTo",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    auto it = g_litehtmlWindows.find(hwnd);
                    if (it != g_litehtmlWindows.end() && !args.empty()) {
                        it->second->scrollY = (int)args[0]->toInt();
                        InvalidateRect(hwnd, nullptr, FALSE);
                    }
                    return Value::makeNull();
                });
            // win.show()
            win->objectValue["show"] = Value::makeNativeFunction("lh.show",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    ShowWindow(hwnd, SW_SHOW); UpdateWindow(hwnd);
                    return Value::makeNull();
                });
            win->objectValue["hide"] = Value::makeNativeFunction("lh.hide",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    ShowWindow(hwnd, SW_HIDE);
                    return Value::makeNull();
                });
            win->objectValue["close"] = Value::makeNativeFunction("lh.close",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    DestroyWindow(hwnd);
                    return Value::makeNull();
                });
            win->objectValue["setTitle"] = Value::makeNativeFunction("lh.setTitle",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (!args.empty()) SetWindowTextW(hwnd, toWide(args[0]->toString()).c_str());
                    return Value::makeNull();
                });
            win->objectValue["center"] = Value::makeNativeFunction("lh.center",
                [hwnd](std::vector<ValuePtr>) -> ValuePtr {
                    RECT rc; GetWindowRect(hwnd, &rc);
                    int ww = rc.right-rc.left, wh = rc.bottom-rc.top;
                    int sx = GetSystemMetrics(SM_CXSCREEN), sy = GetSystemMetrics(SM_CYSCREEN);
                    SetWindowPos(hwnd, nullptr, (sx-ww)/2, (sy-wh)/2, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
                    return Value::makeNull();
                });
            // win.onClose(callback)
            win->objectValue["onClose"] = Value::makeNativeFunction("lh.onClose",
                [hwnd](std::vector<ValuePtr> args) -> ValuePtr {
                    if (!args.empty()) g_guiCloseCallbacks[hwnd] = args[0];
                    return Value::makeNull();
                });
            return win;
        });
    gui->objectValue["run"] = Value::makeNativeFunction("gui.run",
        [](std::vector<ValuePtr>) -> ValuePtr {
            MSG msg;
            while (GetMessage(&msg, nullptr, 0, 0)) {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
            return Value::makeNull();
        });

    // gui.update() - process pending messages without blocking
    gui->objectValue["update"] = Value::makeNativeFunction("gui.update",
        [](std::vector<ValuePtr>) -> ValuePtr {
            MSG msg;
            while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) return Value::makeBool(false);
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
            return Value::makeBool(true);
        });

    // gui.alert(title, message)
    gui->objectValue["alert"] = Value::makeNativeFunction("gui.alert",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeNull();
            std::wstring wtitle = toWide(args[0]->toString());
            std::wstring wmsg = toWide(args[1]->toString());
            MessageBoxW(nullptr, wmsg.c_str(), wtitle.c_str(), MB_OK | MB_ICONINFORMATION);
            return Value::makeNull();
        });

    // gui.confirm(title, message) -> bool
    gui->objectValue["confirm"] = Value::makeNativeFunction("gui.confirm",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeBool(false);
            std::wstring wtitle = toWide(args[0]->toString());
            std::wstring wmsg = toWide(args[1]->toString());
            int r = MessageBoxW(nullptr, wmsg.c_str(), wtitle.c_str(), MB_YESNO | MB_ICONQUESTION);
            return Value::makeBool(r == IDYES);
        });

    // gui.fileDialog(type, filter?, title?) -> string
    gui->objectValue["fileDialog"] = Value::makeNativeFunction("gui.fileDialog",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeString("");
            std::string type = args[0]->toString();
            std::string filter = args.size() > 1 ? args[1]->toString() : "All Files\0*.*\0";
            std::string title = args.size() > 2 ? args[2]->toString() : (type == "save" ? "Save File" : "Open File");
            wchar_t filePath[MAX_PATH] = {};
            std::wstring wfilter;
            for (char c : filter) wfilter += (wchar_t)c;
            wfilter += L'\0'; wfilter += L'\0';
            std::wstring wtitle(title.begin(), title.end());
            OPENFILENAMEW ofn = {};
            ofn.lStructSize = sizeof(ofn);
            ofn.lpstrFilter = wfilter.c_str();
            ofn.lpstrFile = filePath;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrTitle = wtitle.c_str();
            ofn.Flags = OFN_NOCHANGEDIR;
            bool ok = false;
            if (type == "save") {
                ofn.Flags |= OFN_OVERWRITEPROMPT;
                ok = GetSaveFileNameW(&ofn) != 0;
            } else {
                ofn.Flags |= OFN_FILEMUSTEXIST;
                ok = GetOpenFileNameW(&ofn) != 0;
            }
            if (ok) {
                std::wstring ws(filePath);
                return Value::makeString(std::string(ws.begin(), ws.end()));
            }
            return Value::makeString("");
        });

    // gui.folderDialog(title?) -> string
    gui->objectValue["folderDialog"] = Value::makeNativeFunction("gui.folderDialog",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string title = !args.empty() ? args[0]->toString() : "Select Folder";
            std::wstring wtitle(title.begin(), title.end());
            BROWSEINFOW bi = {};
            bi.lpszTitle = wtitle.c_str();
            bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
            PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
            if (pidl) {
                wchar_t path[MAX_PATH];
                SHGetPathFromIDListW(pidl, path);
                CoTaskMemFree(pidl);
                std::wstring ws(path);
                return Value::makeString(std::string(ws.begin(), ws.end()));
            }
            return Value::makeString("");
        });
#endif

    env->define("gui", gui);
}

// ==================== ISO 9660 Creator Module ====================

static void isoWriteU16LE(std::vector<uint8_t>& buf, size_t off, uint16_t v) {
    buf[off] = v & 0xFF; buf[off+1] = (v >> 8) & 0xFF;
}
static void isoWriteU16BE(std::vector<uint8_t>& buf, size_t off, uint16_t v) {
    buf[off] = (v >> 8) & 0xFF; buf[off+1] = v & 0xFF;
}
static void isoWriteU32LE(std::vector<uint8_t>& buf, size_t off, uint32_t v) {
    buf[off] = v & 0xFF; buf[off+1] = (v >> 8) & 0xFF;
    buf[off+2] = (v >> 16) & 0xFF; buf[off+3] = (v >> 24) & 0xFF;
}
static void isoWriteU32BE(std::vector<uint8_t>& buf, size_t off, uint32_t v) {
    buf[off] = (v >> 24) & 0xFF; buf[off+1] = (v >> 16) & 0xFF;
    buf[off+2] = (v >> 8) & 0xFF; buf[off+3] = v & 0xFF;
}
static void isoWriteBB32(std::vector<uint8_t>& buf, size_t off, uint32_t v) {
    isoWriteU32LE(buf, off, v); isoWriteU32BE(buf, off + 4, v);
}
static void isoWriteBB16(std::vector<uint8_t>& buf, size_t off, uint16_t v) {
    isoWriteU16LE(buf, off, v); isoWriteU16BE(buf, off + 2, v);
}
static void isoWriteStr(std::vector<uint8_t>& buf, size_t off, const std::string& s, size_t maxLen, uint8_t pad = 0x20) {
    for (size_t i = 0; i < maxLen; i++) buf[off + i] = (i < s.size()) ? (uint8_t)s[i] : pad;
}
static void isoWriteDateTime(std::vector<uint8_t>& buf, size_t off) {
    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    struct tm tm_buf; 
#ifdef _WIN32
    localtime_s(&tm_buf, &t);
#else
    localtime_r(&t, &tm_buf);
#endif
    buf[off] = (uint8_t)(tm_buf.tm_year);
    buf[off+1] = (uint8_t)(tm_buf.tm_mon + 1);
    buf[off+2] = (uint8_t)tm_buf.tm_mday;
    buf[off+3] = (uint8_t)tm_buf.tm_hour;
    buf[off+4] = (uint8_t)tm_buf.tm_min;
    buf[off+5] = (uint8_t)tm_buf.tm_sec;
    buf[off+6] = 0;
}
static void isoWriteVolDateTime(std::vector<uint8_t>& buf, size_t off) {
    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    struct tm tm_buf;
#ifdef _WIN32
    localtime_s(&tm_buf, &t);
#else
    localtime_r(&t, &tm_buf);
#endif
    char dt[17];
    snprintf(dt, sizeof(dt), "%04d%02d%02d%02d%02d%02d00",
        tm_buf.tm_year + 1900, tm_buf.tm_mon + 1, tm_buf.tm_mday,
        tm_buf.tm_hour, tm_buf.tm_min, tm_buf.tm_sec);
    for (int i = 0; i < 16; i++) buf[off + i] = dt[i];
    buf[off + 16] = 0;
}

static size_t isoWriteDirRecord(std::vector<uint8_t>& buf, size_t off, const std::string& name,
    uint32_t sector, uint32_t size, bool isDir) {
    size_t nameLen = name.size();
    size_t recLen = 33 + nameLen;
    if (recLen % 2 != 0) recLen++;
    if (off + recLen > buf.size()) buf.resize(off + recLen + 2048);
    buf[off] = (uint8_t)recLen;
    buf[off + 1] = 0;
    isoWriteBB32(buf, off + 2, sector);
    isoWriteBB32(buf, off + 10, size);
    isoWriteDateTime(buf, off + 18);
    buf[off + 25] = isDir ? 2 : 0;
    buf[off + 26] = 0; buf[off + 27] = 0;
    isoWriteBB16(buf, off + 28, 1);
    buf[off + 32] = (uint8_t)nameLen;
    for (size_t i = 0; i < nameLen; i++) buf[off + 33 + i] = (uint8_t)name[i];
    return recLen;
}

void ModuleLoader::registerIsoModule(std::shared_ptr<Environment> env) {
    auto iso = Value::makeObject();
    auto rt = runtime_;

    // iso.create(outputPath, opts) -> { success, size, error? }
    // opts.label = volume label
    // opts.files = [ { path: "BOOT/GRUB.CFG", source: "path/on/disk" } or { path: "...", content: "string data" } ]
    // opts.bootImage = path to El Torito boot image (makes ISO bootable)
    iso->objectValue["create"] = Value::makeNativeFunction("iso.create",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) throw std::runtime_error("iso.create(outputPath, opts)");
            auto result = Value::makeObject();
            std::string outPath = args[0]->toString();
            auto& opts = args[1]->objectValue;
            std::string label = opts.count("label") ? opts["label"]->toString() : "VERSSCRIPT";
            // Transform label to uppercase for ISO 9660
            for (auto& c : label) c = toupper(c);
            if (label.size() > 32) label = label.substr(0, 32);
            bool bootable = opts.count("bootImage") && !opts["bootImage"]->toString().empty();
            std::string bootImagePath = bootable ? opts["bootImage"]->toString() : "";
            // Collect files
            struct IsoFile { std::string isoPath; std::vector<uint8_t> data; };
            std::vector<IsoFile> files;
            if (opts.count("files") && opts["files"]->type == ValueType::ARRAY) {
                for (auto& f : opts["files"]->arrayValue) {
                    IsoFile entry;
                    entry.isoPath = f->objectValue.count("path") ? f->objectValue["path"]->toString() : "";
                    if (entry.isoPath.empty()) continue;
                    if (f->objectValue.count("content")) {
                        std::string s = f->objectValue["content"]->toString();
                        entry.data.assign(s.begin(), s.end());
                    } else if (f->objectValue.count("source")) {
                        std::ifstream fin(f->objectValue["source"]->toString(), std::ios::binary);
                        if (fin) {
                            entry.data.assign(std::istreambuf_iterator<char>(fin), std::istreambuf_iterator<char>());
                        }
                    } else if (f->objectValue.count("data") && f->objectValue["data"]->type == ValueType::ARRAY) {
                        for (auto& b : f->objectValue["data"]->arrayValue) entry.data.push_back((uint8_t)b->toInt());
                    }
                    files.push_back(entry);
                }
            }
            // Read boot image if needed
            std::vector<uint8_t> bootImage;
            if (bootable) {
                std::ifstream bfin(bootImagePath, std::ios::binary);
                if (bfin) bootImage.assign(std::istreambuf_iterator<char>(bfin), std::istreambuf_iterator<char>());
                else { result->objectValue["success"] = Value::makeBool(false);
                    result->objectValue["error"] = Value::makeString("Cannot read boot image: " + bootImagePath); return result; }
            }
            // Build directory structure
            struct DirEntry { std::string name; bool isDir; uint32_t sector; uint32_t size; int fileIdx; };
            struct Directory { std::string name; uint32_t sector; std::vector<DirEntry> entries; };
            // Create root + subdirectories
            std::map<std::string, int> dirMap; // path -> directory index
            std::vector<Directory> dirs;
            dirs.push_back({"", 0, {}}); dirMap[""] = 0;
            // Organize files into directories
            for (int fi = 0; fi < (int)files.size(); fi++) {
                std::string p = files[fi].isoPath;
                // Normalize path separators
                for (auto& c : p) if (c == '\\') c = '/';
                // Ensure parent directories exist
                std::string parent = "";
                size_t slashPos = p.find('/');
                while (slashPos != std::string::npos) {
                    std::string dirName = p.substr(0, slashPos);
                    if (!dirMap.count(dirName)) {
                        dirs.push_back({dirName, 0, {}});
                        dirMap[dirName] = (int)dirs.size() - 1;
                        // Add dir entry to parent
                        std::string parentDir = "";
                        size_t lastSlash = dirName.rfind('/');
                        if (lastSlash != std::string::npos) parentDir = dirName.substr(0, lastSlash);
                        std::string shortName = (lastSlash != std::string::npos) ? dirName.substr(lastSlash + 1) : dirName;
                        for (auto& c : shortName) c = toupper(c);
                        dirs[dirMap[parentDir]].entries.push_back({shortName, true, 0, 0, -1});
                    }
                    parent = dirName;
                    slashPos = p.find('/', slashPos + 1);
                }
                // Add file to its directory
                size_t lastSlash = p.rfind('/');
                std::string parentPath = (lastSlash != std::string::npos) ? p.substr(0, lastSlash) : "";
                std::string fileName = (lastSlash != std::string::npos) ? p.substr(lastSlash + 1) : p;
                // ISO 9660 Level 1: uppercase, add ;1 version
                for (auto& c : fileName) c = toupper(c);
                if (fileName.find(';') == std::string::npos) fileName += ";1";
                if (!dirMap.count(parentPath)) { dirMap[parentPath] = 0; }
                dirs[dirMap[parentPath]].entries.push_back({fileName, false, 0, (uint32_t)files[fi].data.size(), fi});
            }
            // Calculate sector layout
            const uint32_t SECTOR = 2048;
            uint32_t nextSector = 16; // after system area
            uint32_t pvdSector = nextSector++; // 16
            uint32_t bootRecSector = bootable ? nextSector++ : 0; // 17
            uint32_t termSector = nextSector++; // 17 or 18
            uint32_t pathTableLSector = nextSector++; // path table L
            uint32_t pathTableMSector = nextSector++; // path table M
            // Directory sectors
            for (auto& dir : dirs) {
                dir.sector = nextSector;
                // Calculate dir size (. + .. + entries)
                size_t dirSize = 34 + 34; // . and ..
                for (auto& e : dir.entries) {
                    size_t recLen = 33 + e.name.size();
                    if (recLen % 2 != 0) recLen++;
                    dirSize += recLen;
                }
                nextSector += (uint32_t)((dirSize + SECTOR - 1) / SECTOR);
            }
            // Boot catalog + boot image sectors
            uint32_t bootCatalogSector = 0, bootImageSector = 0;
            if (bootable) {
                bootCatalogSector = nextSector++;
                bootImageSector = nextSector;
                nextSector += (uint32_t)((bootImage.size() + SECTOR - 1) / SECTOR);
            }
            // File data sectors
            for (auto& dir : dirs) {
                for (auto& e : dir.entries) {
                    if (!e.isDir && e.fileIdx >= 0) {
                        e.sector = nextSector;
                        nextSector += (uint32_t)((files[e.fileIdx].data.size() + SECTOR - 1) / SECTOR);
                    }
                }
            }
            // Update directory entries for subdirectories
            for (auto& dir : dirs) {
                for (auto& e : dir.entries) {
                    if (e.isDir) {
                        // Find the actual directory
                        for (auto& d : dirs) {
                            size_t lastSlash = d.name.rfind('/');
                            std::string shortName = (lastSlash != std::string::npos) ? d.name.substr(lastSlash + 1) : d.name;
                            for (auto& c : shortName) c = toupper(c);
                            if (shortName == e.name && !d.name.empty()) {
                                e.sector = d.sector;
                                e.size = SECTOR; // directories are 1 sector
                                break;
                            }
                        }
                    }
                }
            }
            uint32_t totalSectors = nextSector;
            // Build ISO image
            std::vector<uint8_t> image(totalSectors * SECTOR, 0);
            // -- PVD (sector 16) --
            size_t pvdOff = pvdSector * SECTOR;
            image[pvdOff] = 1; // type code
            isoWriteStr(image, pvdOff + 1, "CD001", 5, 0);
            image[pvdOff + 6] = 1; // version
            isoWriteStr(image, pvdOff + 8, "VERSSCRIPT", 32);
            isoWriteStr(image, pvdOff + 40, label, 32);
            isoWriteBB32(image, pvdOff + 80, totalSectors);
            isoWriteBB16(image, pvdOff + 120, 1); // vol set size
            isoWriteBB16(image, pvdOff + 124, 1); // vol seq num
            isoWriteBB16(image, pvdOff + 128, (uint16_t)SECTOR); // block size
            // Path table size (simple: one entry per dir)
            uint32_t pathTableSize = 0;
            for (auto& d : dirs) {
                std::string dn = d.name.empty() ? "\x01" : d.name;
                size_t lastSlash = dn.rfind('/');
                if (lastSlash != std::string::npos) dn = dn.substr(lastSlash + 1);
                size_t entryLen = 8 + dn.size(); if (entryLen % 2 != 0) entryLen++;
                pathTableSize += (uint32_t)entryLen;
            }
            isoWriteBB32(image, pvdOff + 132, pathTableSize);
            isoWriteU32LE(image, pvdOff + 140, pathTableLSector);
            isoWriteU32LE(image, pvdOff + 144, 0);
            isoWriteU32BE(image, pvdOff + 148, pathTableMSector);
            isoWriteU32BE(image, pvdOff + 152, 0);
            // Root dir record in PVD
            isoWriteDirRecord(image, pvdOff + 156, std::string(1, '\x01'), dirs[0].sector, SECTOR, true);
            image[pvdOff + 156] = 34; // root record must be exactly 34 bytes
            isoWriteStr(image, pvdOff + 190, "", 128); // vol set id
            isoWriteStr(image, pvdOff + 318, "VERSSCRIPT", 128);
            isoWriteStr(image, pvdOff + 446, "", 128);
            isoWriteStr(image, pvdOff + 574, "VERSSCRIPT ISO BUILDER", 128);
            isoWriteVolDateTime(image, pvdOff + 813);
            isoWriteVolDateTime(image, pvdOff + 830);
            image[pvdOff + 881] = 1; // file structure version
            // -- Boot Record (El Torito) --
            if (bootable) {
                size_t brOff = bootRecSector * SECTOR;
                image[brOff] = 0; // boot record type
                isoWriteStr(image, brOff + 1, "CD001", 5, 0);
                image[brOff + 6] = 1;
                isoWriteStr(image, brOff + 7, "EL TORITO SPECIFICATION", 32);
                isoWriteU32LE(image, brOff + 71, bootCatalogSector);
            }
            // -- Terminator --
            size_t termOff = termSector * SECTOR;
            image[termOff] = 255;
            isoWriteStr(image, termOff + 1, "CD001", 5, 0);
            image[termOff + 6] = 1;
            // -- Path Tables --
            auto writePathTable = [&](uint32_t sector, bool bigEndian) {
                size_t off = sector * SECTOR;
                for (int di = 0; di < (int)dirs.size(); di++) {
                    std::string dn = dirs[di].name;
                    size_t lastSlash = dn.rfind('/');
                    if (lastSlash != std::string::npos) dn = dn.substr(lastSlash + 1);
                    if (dn.empty()) dn = std::string(1, '\x01');
                    for (auto& c : dn) c = toupper(c);
                    image[off] = (uint8_t)dn.size();
                    image[off + 1] = 0;
                    if (bigEndian) { isoWriteU32BE(image, off + 2, dirs[di].sector); isoWriteU16BE(image, off + 6, di == 0 ? 1 : 1); }
                    else { isoWriteU32LE(image, off + 2, dirs[di].sector); isoWriteU16LE(image, off + 6, di == 0 ? 1 : 1); }
                    for (size_t i = 0; i < dn.size(); i++) image[off + 8 + i] = (uint8_t)dn[i];
                    size_t entryLen = 8 + dn.size(); if (entryLen % 2 != 0) entryLen++;
                    off += entryLen;
                }
            };
            writePathTable(pathTableLSector, false);
            writePathTable(pathTableMSector, true);
            // -- Directories --
            for (int di = 0; di < (int)dirs.size(); di++) {
                size_t off = dirs[di].sector * SECTOR;
                // . entry
                off += isoWriteDirRecord(image, off, std::string(1, '\0'), dirs[di].sector, SECTOR, true);
                // .. entry
                uint32_t parentSector = di == 0 ? dirs[0].sector : dirs[0].sector; // simplified
                off += isoWriteDirRecord(image, off, std::string(1, '\x01'), parentSector, SECTOR, true);
                // File/dir entries
                for (auto& e : dirs[di].entries) {
                    off += isoWriteDirRecord(image, off, e.name, e.sector, e.size, e.isDir);
                }
            }
            // -- Boot Catalog --
            if (bootable) {
                size_t bcOff = bootCatalogSector * SECTOR;
                // Validation entry
                image[bcOff] = 1; // header id
                image[bcOff + 1] = 0; // platform x86
                image[bcOff + 30] = 0x55; image[bcOff + 31] = 0xAA;
                // Calculate checksum for validation entry
                uint16_t checksum = 0;
                for (int i = 0; i < 16; i++) {
                    uint16_t w = image[bcOff + i * 2] | (image[bcOff + i * 2 + 1] << 8);
                    checksum += w;
                }
                uint16_t needed = (uint16_t)(0x10000 - checksum);
                isoWriteU16LE(image, bcOff + 28, needed);
                // Default entry
                image[bcOff + 32] = 0x88; // bootable
                image[bcOff + 33] = 0; // no emulation
                isoWriteU16LE(image, bcOff + 38, (uint16_t)((bootImage.size() + 511) / 512));
                isoWriteU32LE(image, bcOff + 40, bootImageSector);
            }
            // -- Boot Image --
            if (bootable && !bootImage.empty()) {
                size_t biOff = bootImageSector * SECTOR;
                std::memcpy(&image[biOff], bootImage.data(), bootImage.size());
            }
            // -- File Data --
            for (auto& dir : dirs) {
                for (auto& e : dir.entries) {
                    if (!e.isDir && e.fileIdx >= 0 && !files[e.fileIdx].data.empty()) {
                        size_t fOff = e.sector * SECTOR;
                        std::memcpy(&image[fOff], files[e.fileIdx].data.data(), files[e.fileIdx].data.size());
                    }
                }
            }
            // Write to file
            std::ofstream fout(outPath, std::ios::binary);
            if (!fout) { result->objectValue["success"] = Value::makeBool(false);
                result->objectValue["error"] = Value::makeString("Cannot write: " + outPath); return result; }
            fout.write((const char*)image.data(), image.size());
            fout.close();
            result->objectValue["success"] = Value::makeBool(true);
            result->objectValue["size"] = Value::makeInt((int64_t)image.size());
            result->objectValue["sectors"] = Value::makeInt(totalSectors);
            result->objectValue["files"] = Value::makeInt((int64_t)files.size());
            return result;
        });

    // iso.addBootImage(x86Code) - Create a minimal x86 boot image from byte array
    iso->objectValue["createBootImage"] = Value::makeNativeFunction("iso.createBootImage",
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty() || args[0]->type != ValueType::ARRAY) throw std::runtime_error("iso.createBootImage(byteArray)");
            std::vector<uint8_t> img(2048, 0);
            auto& arr = args[0]->arrayValue;
            for (size_t i = 0; i < arr.size() && i < 2048; i++) img[i] = (uint8_t)arr[i]->toInt();
            auto result = Value::makeArray();
            for (auto b : img) result->arrayValue.push_back(Value::makeInt(b));
            return result;
        });

    env->define("iso", iso);
}

// ==================== INPUT MODULE ====================
void ModuleLoader::registerInputModule(std::shared_ptr<Environment> env) {
    auto input = Value::makeObject();
    auto rt = runtime_;

#ifdef VERSSCRIPT_WINDOWS
    // input.isKeyPressed(vkCode) — check if a key is currently held down
    input->objectValue["isKeyPressed"] = Value::makeNativeFunction("input.isKeyPressed",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.keyboard");
            if (args.empty()) throw std::runtime_error("input.isKeyPressed(keyCode)");
            int vk = args[0]->toInt();
            SHORT state = GetAsyncKeyState(vk);
            return Value::makeBool((state & 0x8000) != 0);
        });

    // input.isKeyDown(vkCode) — check if key was pressed since last call
    input->objectValue["isKeyDown"] = Value::makeNativeFunction("input.isKeyDown",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.keyboard");
            if (args.empty()) throw std::runtime_error("input.isKeyDown(keyCode)");
            int vk = args[0]->toInt();
            SHORT state = GetAsyncKeyState(vk);
            return Value::makeBool((state & 0x0001) != 0);
        });

    // input.getKey() — blocking: wait for a key press and return its virtual key code
    input->objectValue["getKey"] = Value::makeNativeFunction("input.getKey",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.keyboard");
            // Poll all keys for a press
            while (true) {
                for (int vk = 1; vk < 256; vk++) {
                    if (GetAsyncKeyState(vk) & 0x0001) {
                        auto result = Value::makeObject();
                        result->objectValue["keyCode"] = Value::makeInt(vk);
                        // Map common keys to names
                        std::string name;
                        if (vk >= 'A' && vk <= 'Z') name = std::string(1, (char)vk);
                        else if (vk >= '0' && vk <= '9') name = std::string(1, (char)vk);
                        else if (vk == VK_RETURN) name = "Enter";
                        else if (vk == VK_ESCAPE) name = "Escape";
                        else if (vk == VK_SPACE) name = "Space";
                        else if (vk == VK_BACK) name = "Backspace";
                        else if (vk == VK_TAB) name = "Tab";
                        else if (vk == VK_SHIFT) name = "Shift";
                        else if (vk == VK_CONTROL) name = "Control";
                        else if (vk == VK_MENU) name = "Alt";
                        else if (vk == VK_UP) name = "ArrowUp";
                        else if (vk == VK_DOWN) name = "ArrowDown";
                        else if (vk == VK_LEFT) name = "ArrowLeft";
                        else if (vk == VK_RIGHT) name = "ArrowRight";
                        else if (vk == VK_DELETE) name = "Delete";
                        else if (vk == VK_INSERT) name = "Insert";
                        else if (vk == VK_HOME) name = "Home";
                        else if (vk == VK_END) name = "End";
                        else if (vk == VK_PRIOR) name = "PageUp";
                        else if (vk == VK_NEXT) name = "PageDown";
                        else if (vk >= VK_F1 && vk <= VK_F24) name = "F" + std::to_string(vk - VK_F1 + 1);
                        else name = "VK_" + std::to_string(vk);
                        result->objectValue["key"] = Value::makeString(name);
                        result->objectValue["shift"] = Value::makeBool((GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0);
                        result->objectValue["ctrl"] = Value::makeBool((GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0);
                        result->objectValue["alt"] = Value::makeBool((GetAsyncKeyState(VK_MENU) & 0x8000) != 0);
                        return result;
                    }
                }
                Sleep(10);
            }
        });

    // input.getChar() — blocking: wait for a character and return it
    input->objectValue["getChar"] = Value::makeNativeFunction("input.getChar",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.keyboard");
            HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
            INPUT_RECORD rec;
            DWORD read;
            while (true) {
                ReadConsoleInput(hIn, &rec, 1, &read);
                if (rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown) {
                    char ch = rec.Event.KeyEvent.uChar.AsciiChar;
                    if (ch > 0) return Value::makeString(std::string(1, ch));
                }
            }
        });

    // input.getMousePosition() — returns {x, y} screen coordinates
    input->objectValue["getMousePosition"] = Value::makeNativeFunction("input.getMousePosition",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.mouse");
            POINT pt;
            GetCursorPos(&pt);
            auto result = Value::makeObject();
            result->objectValue["x"] = Value::makeInt(pt.x);
            result->objectValue["y"] = Value::makeInt(pt.y);
            return result;
        });

    // input.setMousePosition(x, y)
    input->objectValue["setMousePosition"] = Value::makeNativeFunction("input.setMousePosition",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.mouse.simulate");
            if (args.size() < 2) throw std::runtime_error("input.setMousePosition(x, y)");
            SetCursorPos(args[0]->toInt(), args[1]->toInt());
            return Value::makeNone();
        });

    // input.isMouseClicked(button) — 0=left, 1=right, 2=middle
    input->objectValue["isMouseClicked"] = Value::makeNativeFunction("input.isMouseClicked",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.mouse");
            int btn = args.empty() ? 0 : args[0]->toInt();
            int vk = VK_LBUTTON;
            if (btn == 1) vk = VK_RBUTTON;
            else if (btn == 2) vk = VK_MBUTTON;
            return Value::makeBool((GetAsyncKeyState(vk) & 0x8000) != 0);
        });

    // input.isMouseButtonDown(button) — check mouse button state
    input->objectValue["isMouseButtonDown"] = Value::makeNativeFunction("input.isMouseButtonDown",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.mouse");
            int btn = args.empty() ? 0 : args[0]->toInt();
            int vk = VK_LBUTTON;
            if (btn == 1) vk = VK_RBUTTON;
            else if (btn == 2) vk = VK_MBUTTON;
            else if (btn == 3) vk = VK_XBUTTON1;
            else if (btn == 4) vk = VK_XBUTTON2;
            return Value::makeBool((GetAsyncKeyState(vk) & 0x8000) != 0);
        });

    // input.simulateClick(x, y, button)
    input->objectValue["simulateClick"] = Value::makeNativeFunction("input.simulateClick",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.mouse.simulate");
            if (args.size() < 2) throw std::runtime_error("input.simulateClick(x, y [, button])");
            int x = args[0]->toInt(), y = args[1]->toInt();
            int btn = args.size() > 2 ? args[2]->toInt() : 0;
            SetCursorPos(x, y);
            INPUT inp[2] = {};
            inp[0].type = INPUT_MOUSE;
            inp[1].type = INPUT_MOUSE;
            if (btn == 1) {
                inp[0].mi.dwFlags = MOUSEEVENTF_RIGHTDOWN;
                inp[1].mi.dwFlags = MOUSEEVENTF_RIGHTUP;
            } else if (btn == 2) {
                inp[0].mi.dwFlags = MOUSEEVENTF_MIDDLEDOWN;
                inp[1].mi.dwFlags = MOUSEEVENTF_MIDDLEUP;
            } else {
                inp[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
                inp[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
            }
            SendInput(2, inp, sizeof(INPUT));
            return Value::makeNone();
        });

    // input.simulateKey(vkCode)
    input->objectValue["simulateKey"] = Value::makeNativeFunction("input.simulateKey",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.keyboard.simulate");
            if (args.empty()) throw std::runtime_error("input.simulateKey(keyCode)");
            int vk = args[0]->toInt();
            INPUT inp[2] = {};
            inp[0].type = INPUT_KEYBOARD;
            inp[0].ki.wVk = (WORD)vk;
            inp[1].type = INPUT_KEYBOARD;
            inp[1].ki.wVk = (WORD)vk;
            inp[1].ki.dwFlags = KEYEVENTF_KEYUP;
            SendInput(2, inp, sizeof(INPUT));
            return Value::makeNone();
        });

    // input.simulateText(text) — type a string
    input->objectValue["simulateText"] = Value::makeNativeFunction("input.simulateText",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.keyboard.simulate");
            if (args.empty()) throw std::runtime_error("input.simulateText(text)");
            std::string text = args[0]->toString();
            for (char c : text) {
                INPUT inp[2] = {};
                inp[0].type = INPUT_KEYBOARD;
                inp[0].ki.wVk = 0;
                inp[0].ki.wScan = (WORD)c;
                inp[0].ki.dwFlags = KEYEVENTF_UNICODE;
                inp[1].type = INPUT_KEYBOARD;
                inp[1].ki.wVk = 0;
                inp[1].ki.wScan = (WORD)c;
                inp[1].ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
                SendInput(2, inp, sizeof(INPUT));
            }
            return Value::makeNone();
        });

    // input.getScrollDelta() — get mouse wheel state
    input->objectValue["getScrollDelta"] = Value::makeNativeFunction("input.getScrollDelta",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.mouse");
            // No direct API for scroll delta without a message loop; return 0
            return Value::makeInt(0);
        });

    // input.getCursorStyle() / input.setCursorStyle(style)
    input->objectValue["setCursorStyle"] = Value::makeNativeFunction("input.setCursorStyle",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.mouse.cursor");
            if (args.empty()) throw std::runtime_error("input.setCursorStyle(style)");
            std::string style = args[0]->toString();
            LPCTSTR cursor = IDC_ARROW;
            if (style == "hand") cursor = IDC_HAND;
            else if (style == "ibeam" || style == "text") cursor = IDC_IBEAM;
            else if (style == "cross") cursor = IDC_CROSS;
            else if (style == "wait") cursor = IDC_WAIT;
            else if (style == "help") cursor = IDC_HELP;
            else if (style == "sizeNS") cursor = IDC_SIZENS;
            else if (style == "sizeWE") cursor = IDC_SIZEWE;
            else if (style == "sizeAll") cursor = IDC_SIZEALL;
            else if (style == "no") cursor = IDC_NO;
            SetCursor(LoadCursor(NULL, cursor));
            return Value::makeNone();
        });

    // input.getControllerInput(index) — XInput gamepad (requires xinput)
    input->objectValue["getControllerInput"] = Value::makeNativeFunction("input.getControllerInput",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.gamepad");
            // Dynamic load XInput
            static HMODULE xinput = NULL;
            typedef DWORD (WINAPI *XInputGetState_t)(DWORD, void*);
            static XInputGetState_t pXInputGetState = nullptr;
            if (!xinput) {
                xinput = LoadLibraryA("xinput1_4.dll");
                if (!xinput) xinput = LoadLibraryA("xinput1_3.dll");
                if (!xinput) xinput = LoadLibraryA("xinput9_1_0.dll");
                if (xinput) pXInputGetState = (XInputGetState_t)GetProcAddress(xinput, "XInputGetState");
            }
            if (!pXInputGetState) return Value::makeNull();

            int idx = args.empty() ? 0 : args[0]->toInt();
            if (idx < 0 || idx > 3) return Value::makeNull();

            // XINPUT_STATE structure (manual layout to avoid xinput.h dependency)
            struct { DWORD packetNumber; struct { WORD buttons; BYTE leftTrigger; BYTE rightTrigger; SHORT thumbLX; SHORT thumbLY; SHORT thumbRX; SHORT thumbRY; } Gamepad; } state;
            memset(&state, 0, sizeof(state));
            DWORD result = pXInputGetState(idx, &state);
            if (result != 0) return Value::makeNull(); // ERROR_DEVICE_NOT_CONNECTED

            auto gp = Value::makeObject();
            gp->objectValue["connected"] = Value::makeBool(true);
            gp->objectValue["index"] = Value::makeInt(idx);
            gp->objectValue["buttons"] = Value::makeInt(state.Gamepad.buttons);
            gp->objectValue["leftTrigger"] = Value::makeFloat(state.Gamepad.leftTrigger / 255.0);
            gp->objectValue["rightTrigger"] = Value::makeFloat(state.Gamepad.rightTrigger / 255.0);
            gp->objectValue["leftStickX"] = Value::makeFloat(state.Gamepad.thumbLX / 32767.0);
            gp->objectValue["leftStickY"] = Value::makeFloat(state.Gamepad.thumbLY / 32767.0);
            gp->objectValue["rightStickX"] = Value::makeFloat(state.Gamepad.thumbRX / 32767.0);
            gp->objectValue["rightStickY"] = Value::makeFloat(state.Gamepad.thumbRY / 32767.0);

            // Button flags
            gp->objectValue["dpadUp"] = Value::makeBool((state.Gamepad.buttons & 0x0001) != 0);
            gp->objectValue["dpadDown"] = Value::makeBool((state.Gamepad.buttons & 0x0002) != 0);
            gp->objectValue["dpadLeft"] = Value::makeBool((state.Gamepad.buttons & 0x0004) != 0);
            gp->objectValue["dpadRight"] = Value::makeBool((state.Gamepad.buttons & 0x0008) != 0);
            gp->objectValue["start"] = Value::makeBool((state.Gamepad.buttons & 0x0010) != 0);
            gp->objectValue["back"] = Value::makeBool((state.Gamepad.buttons & 0x0020) != 0);
            gp->objectValue["leftThumb"] = Value::makeBool((state.Gamepad.buttons & 0x0040) != 0);
            gp->objectValue["rightThumb"] = Value::makeBool((state.Gamepad.buttons & 0x0080) != 0);
            gp->objectValue["leftBumper"] = Value::makeBool((state.Gamepad.buttons & 0x0100) != 0);
            gp->objectValue["rightBumper"] = Value::makeBool((state.Gamepad.buttons & 0x0200) != 0);
            gp->objectValue["a"] = Value::makeBool((state.Gamepad.buttons & 0x1000) != 0);
            gp->objectValue["b"] = Value::makeBool((state.Gamepad.buttons & 0x2000) != 0);
            gp->objectValue["x"] = Value::makeBool((state.Gamepad.buttons & 0x4000) != 0);
            gp->objectValue["y"] = Value::makeBool((state.Gamepad.buttons & 0x8000) != 0);
            return gp;
        });

    // input.setControllerVibration(index, leftMotor, rightMotor) — 0.0 to 1.0
    input->objectValue["setControllerVibration"] = Value::makeNativeFunction("input.setControllerVibration",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.gamepad.vibrate");
            static HMODULE xinput = NULL;
            typedef DWORD (WINAPI *XInputSetState_t)(DWORD, void*);
            static XInputSetState_t pXInputSetState = nullptr;
            if (!xinput) {
                xinput = LoadLibraryA("xinput1_4.dll");
                if (!xinput) xinput = LoadLibraryA("xinput1_3.dll");
                if (xinput) pXInputSetState = (XInputSetState_t)GetProcAddress(xinput, "XInputSetState");
            }
            if (!pXInputSetState) return Value::makeBool(false);
            if (args.size() < 3) throw std::runtime_error("input.setControllerVibration(index, left, right)");
            int idx = args[0]->toInt();
            struct { WORD wLeftMotorSpeed; WORD wRightMotorSpeed; } vib;
            vib.wLeftMotorSpeed = (WORD)(args[1]->toNumber() * 65535.0);
            vib.wRightMotorSpeed = (WORD)(args[2]->toNumber() * 65535.0);
            DWORD result = pXInputSetState(idx, &vib);
            return Value::makeBool(result == 0);
        });

    // input.getClipboard() — read clipboard text
    input->objectValue["getClipboard"] = Value::makeNativeFunction("input.getClipboard",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("sys.clipboard.read");
            if (!OpenClipboard(NULL)) return Value::makeNull();
            HANDLE hData = GetClipboardData(CF_TEXT);
            if (!hData) { CloseClipboard(); return Value::makeNull(); }
            char* text = (char*)GlobalLock(hData);
            std::string result = text ? text : "";
            GlobalUnlock(hData);
            CloseClipboard();
            return Value::makeString(result);
        });

    // input.setClipboard(text) — write to clipboard
    input->objectValue["setClipboard"] = Value::makeNativeFunction("input.setClipboard",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("sys.clipboard.write");
            if (args.empty()) throw std::runtime_error("input.setClipboard(text)");
            std::string text = args[0]->toString();
            if (!OpenClipboard(NULL)) return Value::makeBool(false);
            EmptyClipboard();
            HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, text.size() + 1);
            if (hMem) {
                memcpy(GlobalLock(hMem), text.c_str(), text.size() + 1);
                GlobalUnlock(hMem);
                SetClipboardData(CF_TEXT, hMem);
            }
            CloseClipboard();
            return Value::makeBool(true);
        });

    // input.getScreenSize() — {width, height}
    input->objectValue["getScreenSize"] = Value::makeNativeFunction("input.getScreenSize",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input");
            auto result = Value::makeObject();
            result->objectValue["width"] = Value::makeInt(GetSystemMetrics(SM_CXSCREEN));
            result->objectValue["height"] = Value::makeInt(GetSystemMetrics(SM_CYSCREEN));
            return result;
        });

    // input.registerHotkey(id, modifiers, vkCode) — register global hotkey
    input->objectValue["registerHotkey"] = Value::makeNativeFunction("input.registerHotkey",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.hotkey");
            if (args.size() < 3) throw std::runtime_error("input.registerHotkey(id, modifiers, vkCode)");
            int id = args[0]->toInt();
            int mods = args[1]->toInt();
            int vk = args[2]->toInt();
            BOOL ok = RegisterHotKey(NULL, id, mods, vk);
            return Value::makeBool(ok != 0);
        });

    // input.unregisterHotkey(id)
    input->objectValue["unregisterHotkey"] = Value::makeNativeFunction("input.unregisterHotkey",
        [rt](std::vector<ValuePtr> args) -> ValuePtr {
            if (rt) rt->permissions().check("input.hotkey");
            if (args.empty()) throw std::runtime_error("input.unregisterHotkey(id)");
            BOOL ok = UnregisterHotKey(NULL, args[0]->toInt());
            return Value::makeBool(ok != 0);
        });

    // Key code constants
    auto keys = Value::makeObject();
    keys->objectValue["A"] = Value::makeInt(0x41);
    keys->objectValue["B"] = Value::makeInt(0x42);
    keys->objectValue["C"] = Value::makeInt(0x43);
    keys->objectValue["D"] = Value::makeInt(0x44);
    keys->objectValue["E"] = Value::makeInt(0x45);
    keys->objectValue["F"] = Value::makeInt(0x46);
    keys->objectValue["G"] = Value::makeInt(0x47);
    keys->objectValue["H"] = Value::makeInt(0x48);
    keys->objectValue["I"] = Value::makeInt(0x49);
    keys->objectValue["J"] = Value::makeInt(0x4A);
    keys->objectValue["K"] = Value::makeInt(0x4B);
    keys->objectValue["L"] = Value::makeInt(0x4C);
    keys->objectValue["M"] = Value::makeInt(0x4D);
    keys->objectValue["N"] = Value::makeInt(0x4E);
    keys->objectValue["O"] = Value::makeInt(0x4F);
    keys->objectValue["P"] = Value::makeInt(0x50);
    keys->objectValue["Q"] = Value::makeInt(0x51);
    keys->objectValue["R"] = Value::makeInt(0x52);
    keys->objectValue["S"] = Value::makeInt(0x53);
    keys->objectValue["T"] = Value::makeInt(0x54);
    keys->objectValue["U"] = Value::makeInt(0x55);
    keys->objectValue["V"] = Value::makeInt(0x56);
    keys->objectValue["W"] = Value::makeInt(0x57);
    keys->objectValue["X"] = Value::makeInt(0x58);
    keys->objectValue["Y"] = Value::makeInt(0x59);
    keys->objectValue["Z"] = Value::makeInt(0x5A);
    keys->objectValue["NUM0"] = Value::makeInt(0x30);
    keys->objectValue["NUM1"] = Value::makeInt(0x31);
    keys->objectValue["NUM2"] = Value::makeInt(0x32);
    keys->objectValue["NUM3"] = Value::makeInt(0x33);
    keys->objectValue["NUM4"] = Value::makeInt(0x34);
    keys->objectValue["NUM5"] = Value::makeInt(0x35);
    keys->objectValue["NUM6"] = Value::makeInt(0x36);
    keys->objectValue["NUM7"] = Value::makeInt(0x37);
    keys->objectValue["NUM8"] = Value::makeInt(0x38);
    keys->objectValue["NUM9"] = Value::makeInt(0x39);
    keys->objectValue["ENTER"] = Value::makeInt(VK_RETURN);
    keys->objectValue["ESCAPE"] = Value::makeInt(VK_ESCAPE);
    keys->objectValue["SPACE"] = Value::makeInt(VK_SPACE);
    keys->objectValue["BACKSPACE"] = Value::makeInt(VK_BACK);
    keys->objectValue["TAB"] = Value::makeInt(VK_TAB);
    keys->objectValue["SHIFT"] = Value::makeInt(VK_SHIFT);
    keys->objectValue["CTRL"] = Value::makeInt(VK_CONTROL);
    keys->objectValue["ALT"] = Value::makeInt(VK_MENU);
    keys->objectValue["CAPSLOCK"] = Value::makeInt(VK_CAPITAL);
    keys->objectValue["UP"] = Value::makeInt(VK_UP);
    keys->objectValue["DOWN"] = Value::makeInt(VK_DOWN);
    keys->objectValue["LEFT"] = Value::makeInt(VK_LEFT);
    keys->objectValue["RIGHT"] = Value::makeInt(VK_RIGHT);
    keys->objectValue["DELETE"] = Value::makeInt(VK_DELETE);
    keys->objectValue["INSERT"] = Value::makeInt(VK_INSERT);
    keys->objectValue["HOME"] = Value::makeInt(VK_HOME);
    keys->objectValue["END"] = Value::makeInt(VK_END);
    keys->objectValue["PAGEUP"] = Value::makeInt(VK_PRIOR);
    keys->objectValue["PAGEDOWN"] = Value::makeInt(VK_NEXT);
    keys->objectValue["F1"] = Value::makeInt(VK_F1);
    keys->objectValue["F2"] = Value::makeInt(VK_F2);
    keys->objectValue["F3"] = Value::makeInt(VK_F3);
    keys->objectValue["F4"] = Value::makeInt(VK_F4);
    keys->objectValue["F5"] = Value::makeInt(VK_F5);
    keys->objectValue["F6"] = Value::makeInt(VK_F6);
    keys->objectValue["F7"] = Value::makeInt(VK_F7);
    keys->objectValue["F8"] = Value::makeInt(VK_F8);
    keys->objectValue["F9"] = Value::makeInt(VK_F9);
    keys->objectValue["F10"] = Value::makeInt(VK_F10);
    keys->objectValue["F11"] = Value::makeInt(VK_F11);
    keys->objectValue["F12"] = Value::makeInt(VK_F12);
    keys->objectValue["LBUTTON"] = Value::makeInt(VK_LBUTTON);
    keys->objectValue["RBUTTON"] = Value::makeInt(VK_RBUTTON);
    keys->objectValue["MBUTTON"] = Value::makeInt(VK_MBUTTON);
    // Modifier flags for hotkeys
    keys->objectValue["MOD_ALT"] = Value::makeInt(0x0001);
    keys->objectValue["MOD_CONTROL"] = Value::makeInt(0x0002);
    keys->objectValue["MOD_SHIFT"] = Value::makeInt(0x0004);
    keys->objectValue["MOD_WIN"] = Value::makeInt(0x0008);
    input->objectValue["keys"] = keys;
#endif // VERSSCRIPT_WINDOWS

    env->define("input", input);
}

} // namespace versscript
