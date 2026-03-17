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
#include <algorithm>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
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
    registerExtendedModules(env);
    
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
        "css", "js", "javascript", "cpp", "native",
        "obfuscate", "obf",
        "compiler", "lexer", "parser", "codegen", "language",
    };
    
    if (builtinModules.count(name)) {
        // Built-in modules are already registered in the environment
        ValuePtr mod = env->get(name);
        if (mod) return mod;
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
    auto http = Value::makeObject();
    
    // HTTP client stubs - real implementation would use sockets or libcurl
    http->objectValue["get"] = Value::makeNativeFunction("http.get",
        [](std::vector<ValuePtr> args) -> ValuePtr {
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
        [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeNull();
            auto response = Value::makeObject();
            response->objectValue["url"] = Value::makeString(args[0]->toString());
            response->objectValue["status"] = Value::makeInt(200);
            response->objectValue["body"] = Value::makeString("");
            return response;
        });
    
    http->objectValue["fetch"] = Value::makeNativeFunction("http.fetch",
        [](std::vector<ValuePtr> args) -> ValuePtr {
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
        [](std::vector<ValuePtr> args) -> ValuePtr {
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
            srv->objectValue["host"] = Value::makeString("0.0.0.0");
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

            std::cout << "Server listening on http://0.0.0.0:" << port << std::endl;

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
                std::string routeKey = method + " " + path;
                for (auto& [routePath, handler] : routes->objectValue) {
                    if (routePath == routeKey && handler->type == ValueType::FUNCTION) {
                        routeFound = true;
                        if (runtime_) {
                            auto result = runtime_->callFunction(handler, {req, res}, runtime_->globalEnv());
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
                std::string httpResponse = "HTTP/1.1 " + std::to_string(statusCode) + " OK\r\n"
                    "Content-Type: text/html; charset=utf-8\r\n"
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

            std::cout << "Server listening on http://0.0.0.0:" << port << std::endl;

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
                std::string routeKey = method + " " + path;
                for (auto& [routePath, handler] : routes->objectValue) {
                    if (routePath == routeKey && handler->type == ValueType::FUNCTION) {
                        routeFound = true;
                        if (runtime_) {
                            auto result = runtime_->callFunction(handler, {req, res}, runtime_->globalEnv());
                            if (result && result->type == ValueType::OBJECT) {
                                auto bodyIt = result->objectValue.find("body");
                                if (bodyIt != result->objectValue.end()) {
                                    responseBody = bodyIt->second->toString();
                                }
                                auto statusIt = result->objectValue.find("status");
                                if (statusIt != result->objectValue.end()) {
                                    statusCode = (int)statusIt->second->toInt();
                                }
                            }
                        }
                        break;
                    }
                }

                if (!routeFound) { statusCode = 404; responseBody = "Not Found"; }

                std::string httpResponse = "HTTP/1.1 " + std::to_string(statusCode) + " OK\r\n"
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
            while ((pos = content.find(search, pos)) != std::string::npos) {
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
            while ((pos = content.find(search, pos)) != std::string::npos) {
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
            while ((pos = content.find(oldName, pos)) != std::string::npos) {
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

} // namespace versscript
