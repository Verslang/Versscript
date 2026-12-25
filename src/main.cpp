#include "lexer/lexer.h"
#include "parser/parser.h"
#include "runtime/runtime.h"
#include "compiler/compiler.h"
#include "debugger/debugger.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <filesystem>
#include <cstring>
#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstdlib>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include "runtime/vmodules.h"

using namespace versscript;

// ========================= Console Color Helpers =========================
#ifdef _WIN32
static void enableVirtualTerminal() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(hOut, &mode);
    SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    HANDLE hErr = GetStdHandle(STD_ERROR_HANDLE);
    GetConsoleMode(hErr, &mode);
    SetConsoleMode(hErr, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}
#endif

namespace Color {
    constexpr const char* Reset     = "\033[0m";
    constexpr const char* Bold      = "\033[1m";
    constexpr const char* Dim       = "\033[2m";
    // Foreground
    constexpr const char* Red       = "\033[31m";
    constexpr const char* Green     = "\033[32m";
    constexpr const char* Yellow    = "\033[33m";
    constexpr const char* Blue      = "\033[34m";
    constexpr const char* Magenta   = "\033[35m";
    constexpr const char* Cyan      = "\033[36m";
    constexpr const char* White     = "\033[37m";
    constexpr const char* Gray      = "\033[90m";
    // Bold variants
    constexpr const char* BRed      = "\033[1;31m";
    constexpr const char* BGreen    = "\033[1;32m";
    constexpr const char* BYellow   = "\033[1;33m";
    constexpr const char* BBlue     = "\033[1;34m";
    constexpr const char* BMagenta  = "\033[1;35m";
    constexpr const char* BCyan     = "\033[1;36m";
    constexpr const char* BWhite    = "\033[1;37m";
}

static const char* VERSION = "2.0.0";

// Debug / diagnostics options shared by every way of running a script.
struct RunOptions {
    bool trace = false;      // --trace : print each statement
    bool timing = false;     // --time  : function profile on exit
    bool step = false;       // --step  : start in the step debugger
    std::vector<std::pair<std::string, int>> breaks;   // --break=file:line
};
static RunOptions g_run;
static const char* BANNER = R"(
 __     __                         _       _   
 \ \   / /__ _ __ ___ ___  ___ _ _(_)_ __ | |_ 
  \ \ / / _ \ '__/ __/ __|/ __| '__| | '_ \| __|
   \ V /  __/ |  \__ \__ \ (__| |  | | |_) | |_ 
    \_/ \___|_|  |___/___/\___|_|  |_| .__/ \__|
                                     |_|        
)";

void printHelp() {
    std::cout << Color::BCyan << BANNER << Color::Reset << std::endl;
    std::cout << Color::BWhite << "Versscript" << Color::Reset
              << " v" << Color::Green << VERSION << Color::Reset
              << " - A modern scripting language" << std::endl;
    std::cout << std::endl;
    std::cout << Color::BWhite << "Usage:" << Color::Reset << std::endl;
    std::cout << "  " << Color::BCyan << "verss run" << Color::Reset << " <file.vs>           Run a Versscript file" << std::endl;
    std::cout << "  " << Color::BCyan << "verss run" << Color::Reset << " <script>            Run a project script (from verscript_config.json)" << std::endl;
    std::cout << "  " << Color::BCyan << "verss compile" << Color::Reset << " <file.vs> [-o output]  Compile to executable" << std::endl;
    std::cout << "    " << Color::Gray << "--independent        Bundle verss runtime (no installation needed)" << Color::Reset << std::endl;
    std::cout << "    " << Color::Gray << "--dependent          Requires verss in PATH (smaller output)" << Color::Reset << std::endl;
    std::cout << "    " << Color::Gray << "--no-window          Hide console window (GUI/background app)" << Color::Reset << std::endl;
    std::cout << "  " << Color::BCyan << "verss dll" << Color::Reset << " <file.vs> [-o output.dll]  Compile to Windows DLL" << std::endl;
    std::cout << "    " << Color::Gray << "--exports <fn,...>   Comma-separated list of functions to export" << Color::Reset << std::endl;
    std::cout << "  " << Color::BCyan << "verss build" << Color::Reset << " <file.vs> [-o output]    Build to .vsbin binary" << std::endl;
    std::cout << "    " << Color::Gray << "--debug              Include debug information" << Color::Reset << std::endl;
    std::cout << "  " << Color::BCyan << "verss obfuscate" << Color::Reset << " <file.vs> [-o out] Obfuscate a Versscript file" << std::endl;
    std::cout << "    " << Color::Gray << "--no-rename          Don't rename variables" << Color::Reset << std::endl;
    std::cout << "    " << Color::Gray << "--no-strings         Don't encode strings" << Color::Reset << std::endl;
    std::cout << "    " << Color::Gray << "--no-deadcode        Don't insert dead code" << Color::Reset << std::endl;
    std::cout << "  " << Color::BCyan << "verss init" << Color::Reset << "                    Initialize a new Versscript project" << std::endl;
    std::cout << "  " << Color::BCyan << "verss install" << Color::Reset << " <@author:mod>    Install a community module" << std::endl;
    std::cout << "  " << Color::BCyan << "verss repl" << Color::Reset << "                    Start interactive REPL" << std::endl;
    std::cout << "  " << Color::BCyan << "verss check" << Color::Reset << " <file.vs>         Check syntax without running" << std::endl;
    std::cout << "  " << Color::BCyan << "verss fmt" << Color::Reset << " <file.vs>           Format a Versscript file" << std::endl;
    std::cout << "  " << Color::BCyan << "verss test" << Color::Reset << " [dir]             Run smoke tests (expect-output: / expect-exit: comments)" << std::endl;
    std::cout << "  " << Color::BCyan << "verss module" << Color::Reset << " <a:name> [..]   Run an installed module's main (e.g. verss module docs:verss)" << std::endl;
    std::cout << "  " << Color::BCyan << "verss module list" << Color::Reset << "           List installed modules" << std::endl;
    std::cout << "  " << Color::BCyan << "vtile" << Color::Reset << " <file.vtile>            Run a mixed Versscript + Verslang file" << std::endl;
    std::cout << "  " << Color::BCyan << "verss file.vs -- a b" << Color::Reset << "        Pass arguments to the script (ARGV)" << std::endl;
    std::cout << "  " << Color::BCyan << "verss version" << Color::Reset << "                 Show version" << std::endl;
    std::cout << "  " << Color::BCyan << "verss help" << Color::Reset << "                    Show this help" << std::endl;
    std::cout << std::endl;
    std::cout << Color::BWhite << "Options:" << Color::Reset << std::endl;
    std::cout << "  " << Color::Yellow << "--dev" << Color::Reset << "              Enable developer mode (all permissions)" << std::endl;
    std::cout << "  " << Color::Yellow << "--debug" << Color::Reset << "            Debug mode: settings summary, stack traces, timing" << std::endl;
    std::cout << "  " << Color::Yellow << "--trace" << Color::Reset << "            Print every statement as it executes" << std::endl;
    std::cout << "  " << Color::Yellow << "--time" << Color::Reset << "             Per-function time profile on exit" << std::endl;
    std::cout << "  " << Color::Yellow << "--break=file:line" << Color::Reset << "  Stop in the debugger at a line (repeatable)" << std::endl;
    std::cout << "  " << Color::Yellow << "--step" << Color::Reset << "             Start in the step debugger (vsdb)" << std::endl;
    std::cout << "  " << Color::Yellow << "--strict" << Color::Reset << "           strictMode: undeclared assignments are errors" << std::endl;
    std::cout << "  " << Color::Yellow << "-nowarn / --werror" << Color::Reset << " Hide warnings / treat warnings as errors" << std::endl;
    std::cout << "  " << Color::Yellow << "--comment-mode" << Color::Reset << " <m> Set comment mode (python, java, lua, etc.)" << std::endl;
    std::cout << "  " << Color::Yellow << "-O<level>" << Color::Reset << "          Optimization level (0-3) for compilation" << std::endl;
    std::cout << "  " << Color::Yellow << "-key:value" << Color::Reset << "         Override settings (e.g., -ram:4096mb -instances:64)" << std::endl;
    std::cout << std::endl;
    std::cout << Color::BWhite << "Settings files" << Color::Reset << " (loaded in order, later overrides earlier):" << std::endl;
    std::cout << "  " << Color::Dim << "~/.versscript/config.vconf   User global settings" << std::endl;
    std::cout << "  ./versscript.vconf           Project settings" << std::endl;
    std::cout << "  <settings:...> in script     Script-level settings" << std::endl;
    std::cout << "  -key:value CLI args          CLI overrides (highest priority)" << Color::Reset << std::endl;
    std::cout << std::endl;
    std::cout << "File extensions: " << Color::Cyan << ".vs" << Color::Reset << ", " << Color::Cyan << ".verss" << Color::Reset << ", " << Color::Cyan << ".vsbin" << Color::Reset << ", " << Color::Cyan << ".verssbin" << Color::Reset << std::endl;
}

void runREPL() {
    std::cout << Color::BCyan << BANNER << Color::Reset << std::endl;
    std::cout << Color::BWhite << "Versscript" << Color::Reset
              << " v" << Color::Green << VERSION << Color::Reset << " REPL" << std::endl;
    std::cout << "Type " << Color::Yellow << "'exit'" << Color::Reset
              << " or " << Color::Yellow << "'quit'" << Color::Reset
              << " to exit, " << Color::Yellow << "'help'" << Color::Reset << " for commands" << std::endl;
    std::cout << std::endl;
    
    Runtime runtime;
    runtime.setOverridePerms(true); // REPL has all permissions
    
    std::string line;
    int lineNum = 1;
    
    while (true) {
        std::cout << Color::Green << "vs" << Color::Reset << ":" 
                  << Color::Cyan << lineNum << Color::Reset << "> ";
        if (!std::getline(std::cin, line)) break;
        
        if (line == "exit" || line == "quit") break;
        if (line == "help") {
            std::cout << Color::BWhite << "REPL Commands:" << Color::Reset << std::endl;
            std::cout << "  " << Color::Cyan << "exit/quit" << Color::Reset << "   - Exit REPL" << std::endl;
            std::cout << "  " << Color::Cyan << "clear" << Color::Reset << "       - Clear screen" << std::endl;
            std::cout << "  " << Color::Cyan << "help" << Color::Reset << "        - Show this help" << std::endl;
            std::cout << "  " << Color::Cyan << ".load <f>" << Color::Reset << "   - Load and run a file" << std::endl;
            continue;
        }
        if (line == "clear") {
#ifdef _WIN32
            std::system("cls");
#else
            std::system("clear");
#endif
            continue;
        }
        if (line.substr(0, 6) == ".load ") {
            std::string file = line.substr(6);
            try {
                runtime.executeFile(file);
            } catch (const std::exception& e) {
                std::cerr << Color::BRed << "Error" << Color::Reset << ": " << e.what() << std::endl;
            }
            continue;
        }
        if (line.empty()) {
            lineNum++;
            continue;
        }
        
        try {
            Lexer lexer(line, "<repl>");
            auto tokens = lexer.tokenize();
            Parser parser(tokens, "<repl>");
            auto ast = parser.parse();
            auto result = runtime.eval(ast, runtime.globalEnv());
            if (result && result->type != ValueType::NONE) {
                std::cout << Color::Gray << "=> " << Color::Reset << result->toString() << std::endl;
            }
        } catch (const std::exception& e) {
            std::cerr << Color::BRed << "Error" << Color::Reset << ": " << e.what() << std::endl;
        }
        
        lineNum++;
    }
    
    std::cout << Color::Dim << "Goodbye!" << Color::Reset << std::endl;
}

static Runtime* g_activeRuntime = nullptr;

static std::string errorCategory(const std::string& msg) {
    auto has = [&](const char* t) { return msg.find(t) != std::string::npos; };
    if (has("strictMode")) return "StrictModeError";
    if (has("assert")) return "AssertionError";
    if (has("Undefined variable") || has("is not a")) return "ReferenceError";
    if (has("Cannot open") || has("not found")) return "ModuleError";
    if (has("Permission") || has("permission") || has("not permitted")) return "PermissionError";
    if (has("Division by zero") || has("Modulo by zero")) return "MathError";
    if (has("Maximum call depth")) return "RecursionError";
    if (has("type") || has("not a function") || has("not a class")) return "TypeError";
    if (has("Infinite loop") || has("exceeded")) return "RuntimeError";
    if (has("Community module") || has("import") || has("Install it with")) return "ImportError";
    if (has("settings")) return "ConfigError";
    return "Error";
}

// Print "Category: message", the location, the source line and a caret.
static void printScriptError(const std::string& msg, const std::string& file, int line, int column) {
    std::cerr << "\033[1;31m" << errorCategory(msg) << "\033[0m: " << msg << std::endl;
    if (line <= 0) return;
    std::cerr << "  \033[36m--> " << file << ":" << line << ":" << column << "\033[0m" << std::endl;
    std::ifstream src(file);
    std::string text;
    int n = 0;
    while (std::getline(src, text) && ++n < line) {}
    if (n == line) {
        if (!text.empty() && text.back() == '\r') text.pop_back();
        std::cerr << "  " << n << " | " << text << std::endl;
        std::cerr << "  " << std::string(std::to_string(n).size(), ' ') << " | "
                  << std::string(std::max(0, column - 1), ' ') << "\033[1;31m^\033[0m" << std::endl;
    }
}

int runFile(const std::string& filename, bool devMode, bool debugMode,
            const std::vector<std::pair<std::string, std::string>>& cliOverrides = {}) {
    if (!std::filesystem::exists(filename)) {
        std::cerr << Color::BRed << "Error" << Color::Reset << ": File not found: " << Color::Yellow << filename << Color::Reset << std::endl;
        return 1;
    }
    
    try {
        Runtime runtime;
        runtime.setDevMode(devMode);
        if (devMode) {
            runtime.setOverridePerms(true);
        }
        if (!cliOverrides.empty()) {
            runtime.applyCliOverrides(cliOverrides);
        }
        runtime.setDebugMode(debugMode);
        runtime.setTrace(g_run.trace);
        runtime.setTiming(g_run.timing || debugMode);
        runtime.setStepMode(g_run.step);
        for (auto& [f, l] : g_run.breaks)
            runtime.addBreakpoint(f.empty() ? std::filesystem::path(filename).filename().string() : f, l);
        g_activeRuntime = &runtime;
        int rc = 0;
        try {
            runtime.executeFile(filename);
        } catch (const ScriptError& e) {
            std::cout.flush();
            printScriptError(e.what(), e.file, e.line, e.column);
            runtime.printStackTrace(std::cerr, e.stack);
            rc = 1;
        }
        std::cout.flush();
        if (runtime.testsRun() > 0) {
            std::cerr << (runtime.testsFailed() ? "\033[1;31m" : "\033[1;32m") << runtime.testsPassed() << " passed, "
                      << runtime.testsFailed() << " failed\033[0m" << std::endl;
            if (runtime.testsFailed()) rc = 1;
        }
        if (g_run.timing || debugMode) runtime.printTimingReport(std::cerr);
        if (runtime.warningsAreErrors() && runtime.warningCount() > 0 && rc == 0) {
            std::cerr << "\033[1;31mError\033[0m: " << runtime.warningCount() << " warning(s) treated as errors (warnings=error)" << std::endl;
            rc = 1;
        }
        g_activeRuntime = nullptr;
        return rc;
    } catch (const ParseError& e) {
        std::cerr << "\033[1;31mSyntaxError\033[0m: " << e.what() << std::endl;
        if (e.line > 0) {
            // Try to show the offending line
            std::ifstream src(filename);
            if (src.is_open()) {
                std::string line;
                int lineNum = 0;
                while (std::getline(src, line) && ++lineNum < e.line) {}
                if (lineNum == e.line) {
                    std::cerr << "  " << lineNum << " | " << line << std::endl;
                    std::cerr << "  " << std::string(std::to_string(lineNum).size(), ' ') << " | ";
                    int col = std::max(0, e.column - 1);
                    std::cerr << std::string(col, ' ') << "\033[1;31m^\033[0m" << std::endl;
                }
            }
        }
        return 1;
    } catch (const std::runtime_error& e) {
        std::string msg = e.what();
        // Categorize the error based on message content
        std::string prefix = "\033[1;31mError\033[0m";
        if (msg.find("Undefined variable") != std::string::npos || 
            msg.find("is not a") != std::string::npos) {
            prefix = "\033[1;31mReferenceError\033[0m";
        } else if (msg.find("Cannot open") != std::string::npos || 
                   msg.find("not found") != std::string::npos ||
                   msg.find("Cannot open module") != std::string::npos) {
            prefix = "\033[1;31mModuleError\033[0m";
        } else if (msg.find("Permission") != std::string::npos || 
                   msg.find("permission") != std::string::npos ||
                   msg.find("not permitted") != std::string::npos) {
            prefix = "\033[1;31mPermissionError\033[0m";
        } else if (msg.find("Division by zero") != std::string::npos || 
                   msg.find("Modulo by zero") != std::string::npos) {
            prefix = "\033[1;31mMathError\033[0m";
        } else if (msg.find("type") != std::string::npos || 
                   msg.find("not a function") != std::string::npos ||
                   msg.find("not a class") != std::string::npos) {
            prefix = "\033[1;31mTypeError\033[0m";
        } else if (msg.find("Infinite loop") != std::string::npos ||
                   msg.find("exceeded") != std::string::npos) {
            prefix = "\033[1;31mRuntimeError\033[0m";
        } else if (msg.find("Community module") != std::string::npos ||
                   msg.find("import") != std::string::npos ||
                   msg.find("Install it with") != std::string::npos) {
            prefix = "\033[1;31mImportError\033[0m";
        } else if (msg.find("settings") != std::string::npos ||
                   msg.find("<settings:") != std::string::npos) {
            prefix = "\033[1;31mConfigError\033[0m";
        }
        std::cerr << prefix << ": " << msg << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "\033[1;31mFatalError\033[0m: " << e.what() << std::endl;
        return 1;
    }
}

int checkFile(const std::string& filename) {
    if (!std::filesystem::exists(filename)) {
        std::cerr << "Error: File not found: " << filename << std::endl;
        return 1;
    }
    
    try {
        std::ifstream file(filename);
        std::string source((std::istreambuf_iterator<char>(file)),
                            std::istreambuf_iterator<char>());
        
        Lexer lexer(source, filename);
        auto tokens = lexer.tokenize();
        Parser parser(tokens, filename);
        auto ast = parser.parse();
        
        std::cout << Color::BGreen << "\xe2\x9c\x93" << Color::Reset << " Syntax OK: " << Color::Cyan << filename << Color::Reset << std::endl;
        return 0;
    } catch (const ParseError& e) {
        std::cerr << "\033[1;31mSyntaxError\033[0m: " << e.what() << std::endl;
        if (e.line > 0) {
            std::ifstream src(filename);
            if (src.is_open()) {
                std::string line;
                int lineNum = 0;
                while (std::getline(src, line) && ++lineNum < e.line) {}
                if (lineNum == e.line) {
                    std::cerr << "  " << lineNum << " | " << line << std::endl;
                    std::cerr << "  " << std::string(std::to_string(lineNum).size(), ' ') << " | ";
                    int col = std::max(0, e.column - 1);
                    std::cerr << std::string(col, ' ') << "\033[1;31m^\033[0m" << std::endl;
                }
            }
        }
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "\033[1;31mError\033[0m: " << e.what() << std::endl;
        return 1;
    }
}

int compileFile(const std::string& inputFile, const std::string& outputFile, 
                int optLevel, const std::string& mode, bool noWindow) {
    Compiler compiler;
    compiler.setOptimization(optLevel);
    compiler.setMode(mode);
    compiler.setNoWindow(noWindow);
    
    if (compiler.compile(inputFile, outputFile)) {
        return 0;
    } else {
        for (auto& err : compiler.errors()) {
            std::cerr << err << std::endl;
        }
        return 1;
    }
}

// ========================= Obfuscate File =========================
int obfuscateFile(const std::string& inputFile, const std::string& outputFile,
                  bool renameVars, bool encodeStrings, bool deadCode) {
    namespace fs = std::filesystem;
    
    if (!fs::exists(inputFile)) {
        std::cerr << Color::BRed << "Error" << Color::Reset << ": File not found: " << inputFile << std::endl;
        return 1;
    }
    
    // Read source
    std::ifstream in(inputFile);
    if (!in.is_open()) {
        std::cerr << Color::BRed << "Error" << Color::Reset << ": Cannot open " << inputFile << std::endl;
        return 1;
    }
    std::string source((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    
    // Use the runtime to access the obfuscate module
    try {
        Runtime runtime;
        runtime.setDevMode(true);
        runtime.setOverridePerms(true);
        
        // Get the obfuscate module from the environment
        auto env = runtime.globalEnv();
        auto obfMod = env->get("obfuscate");
        if (!obfMod || obfMod->type != ValueType::OBJECT) {
            std::cerr << Color::BRed << "Error" << Color::Reset << ": Obfuscate module not available" << std::endl;
            return 1;
        }
        
        // Call obfuscate.code(source, options)
        auto codeFn = obfMod->objectValue["code"];
        if (!codeFn || codeFn->type != ValueType::NATIVE_FUNCTION) {
            std::cerr << Color::BRed << "Error" << Color::Reset << ": obfuscate.code function not available" << std::endl;
            return 1;
        }
        
        auto opts = Value::makeObject();
        opts->objectValue["renameVars"] = Value::makeBool(renameVars);
        opts->objectValue["encodeStrings"] = Value::makeBool(encodeStrings);
        opts->objectValue["deadCode"] = Value::makeBool(deadCode);
        
        auto result = codeFn->nativeFunc({Value::makeString(source), opts});
        std::string obfuscated = result->toString();
        
        // Write output
        std::ofstream out(outputFile);
        if (!out.is_open()) {
            std::cerr << Color::BRed << "Error" << Color::Reset << ": Cannot write to " << outputFile << std::endl;
            return 1;
        }
        out << obfuscated;
        out.close();
        
        std::cout << Color::BGreen << "\xe2\x9c\x93" << Color::Reset << " Obfuscated: " << inputFile << std::endl;
        std::cout << "  Output: " << Color::Cyan << outputFile << Color::Reset << std::endl;
        std::cout << "  Size: " << source.size() << " -> " << obfuscated.size() << " bytes" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << Color::BRed << "Error" << Color::Reset << ": " << e.what() << std::endl;
        return 1;
    }
}

// ========================= Run Project Script =========================
// Reads verscript_config.json and runs the named script
int runProjectScript(const std::string& scriptName) {
    if (!std::filesystem::exists("verscript_config.json")) {
        std::cerr << Color::BRed << "Error" << Color::Reset 
                  << ": No verscript_config.json found. Run " 
                  << Color::BCyan << "verss init" << Color::Reset << " first." << std::endl;
        return 1;
    }
    
    std::ifstream f("verscript_config.json");
    std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    f.close();
    
    // Simple JSON parse for "scripts" > scriptName
    // Find "scripts" object
    auto scriptsPos = content.find("\"scripts\"");
    if (scriptsPos == std::string::npos) {
        std::cerr << Color::BRed << "Error" << Color::Reset << ": No scripts section in verscript_config.json" << std::endl;
        return 1;
    }
    
    // Find the script name within scripts
    std::string key = "\"" + scriptName + "\"";
    auto keyPos = content.find(key, scriptsPos);
    if (keyPos == std::string::npos) {
        std::cerr << Color::BRed << "Error" << Color::Reset << ": Script '" << scriptName << "' not found in verscript_config.json" << std::endl;
        
        // List available scripts
        std::cerr << Color::BWhite << "Available scripts:" << Color::Reset << std::endl;
        auto bracePos = content.find('{', scriptsPos + 9);
        if (bracePos != std::string::npos) {
            int depth = 1;
            size_t i = bracePos + 1;
            while (i < content.size() && depth > 0) {
                if (content[i] == '{') depth++;
                else if (content[i] == '}') depth--;
                else if (content[i] == '"' && depth == 1) {
                    size_t end = content.find('"', i + 1);
                    if (end != std::string::npos) {
                        std::string name = content.substr(i + 1, end - i - 1);
                        // Check if this is a key (followed by :)
                        size_t after = content.find_first_not_of(" \t\n\r", end + 1);
                        if (after != std::string::npos && content[after] == ':') {
                            std::cerr << "  " << Color::BCyan << name << Color::Reset << std::endl;
                        }
                        i = end + 1;
                        continue;
                    }
                }
                i++;
            }
        }
        return 1;
    }
    
    // Extract the command value
    auto colonPos = content.find(':', keyPos + key.size());
    if (colonPos == std::string::npos) return 1;
    auto valueStart = content.find('"', colonPos + 1);
    if (valueStart == std::string::npos) return 1;
    auto valueEnd = content.find('"', valueStart + 1);
    if (valueEnd == std::string::npos) return 1;
    
    std::string command = content.substr(valueStart + 1, valueEnd - valueStart - 1);
    
    std::cout << Color::Dim << "$ " << command << Color::Reset << std::endl;
    
    // Execute the command via system()
    return system(command.c_str());
}

int initProject(bool isModule = false) {
    namespace fs = std::filesystem;
    
    // Check if already initialized
    if (fs::exists("verscript_config.json")) {
        std::cerr << "Project already initialized (verscript_config.json exists)" << std::endl;
        return 1;
    }
    
    std::string name, version, description, author, main, license;
    
    // Get current directory name as default project name
    std::string dirName = fs::current_path().filename().string();
    
    std::cout << Color::BCyan << BANNER << Color::Reset << std::endl;
    if (isModule) {
        std::cout << Color::BWhite << "Versscript Module Initializer" << Color::Reset << std::endl;
        std::cout << Color::Dim << "Creates a reusable native module with exports" << Color::Reset << std::endl;
    } else {
        std::cout << Color::BWhite << "Versscript Project Initializer" << Color::Reset << std::endl;
        std::cout << Color::Dim << "Creates a runnable application project" << Color::Reset << std::endl;
    }
    std::cout << "Press Enter to accept defaults shown in " << Color::Dim << "[brackets]" << Color::Reset << std::endl;
    std::cout << std::endl;
    
    std::cout << Color::BWhite << (isModule ? "Module name" : "Project name") << Color::Reset << " [" << Color::Dim << dirName << Color::Reset << "]: ";
    std::getline(std::cin, name);
    if (name.empty()) name = dirName;
    
    std::cout << Color::BWhite << "Version" << Color::Reset << " [" << Color::Dim << "1.0.0" << Color::Reset << "]: ";
    std::getline(std::cin, version);
    if (version.empty()) version = "1.0.0";
    
    std::cout << Color::BWhite << "Description" << Color::Reset << ": ";
    std::getline(std::cin, description);
    
    if (isModule) {
        // Modules always use main.vs as the entry point (root file)
        main = "main.vs";
        std::cout << Color::Dim << "Root file: main.vs (fixed for modules)" << Color::Reset << std::endl;
    } else {
        std::cout << Color::BWhite << "Entry point" << Color::Reset << " [" << Color::Dim << "main.vs" << Color::Reset << "]: ";
        std::getline(std::cin, main);
        if (main.empty()) main = "main.vs";
    }
    
    std::cout << Color::BWhite << "Author" << Color::Reset << ": ";
    std::getline(std::cin, author);
    
    std::cout << Color::BWhite << "License" << Color::Reset << " [" << Color::Dim << "MIT" << Color::Reset << "]: ";
    std::getline(std::cin, license);
    if (license.empty()) license = "MIT";
    
    // Write verscript_config.json
    std::ofstream config("verscript_config.json");
    config << "{\n";
    config << "  \"name\": \"" << name << "\",\n";
    config << "  \"version\": \"" << version << "\",\n";
    config << "  \"description\": \"" << description << "\",\n";
    if (isModule) {
        config << "  \"type\": \"module\",\n";
        config << "  \"root\": \"" << main << "\",\n";
    } else {
        config << "  \"main\": \"" << main << "\",\n";
    }
    config << "  \"author\": \"" << author << "\",\n";
    config << "  \"license\": \"" << license << "\",\n";
    config << "  \"commentMode\": \"javascript\",\n";
    config << "  \"dependencies\": {},\n";
    config << "  \"scripts\": {\n";
    if (isModule) {
        config << "    \"check\": \"verss check " << main << "\",\n";
        config << "    \"obfuscate\": \"verss obfuscate " << main << " -o " << fs::path(main).stem().string() << ".obf" << fs::path(main).extension().string() << "\"\n";
    } else {
        config << "    \"start\": \"verss run " << main << "\",\n";
        config << "    \"build\": \"verss compile " << main << " --independent\",\n";
        config << "    \"check\": \"verss check " << main << "\",\n";
        config << "    \"obfuscate\": \"verss obfuscate " << main << " -o " << fs::path(main).stem().string() << ".obf" << fs::path(main).extension().string() << "\"\n";
    }
    config << "  }\n";
    config << "}\n";
    config.close();
    
    // Only create .env for projects, NOT for modules
    if (!isModule) {
        std::ofstream envFile(".env");
        envFile << "# Environment variables for " << name << "\n";
        envFile << "# Access in scripts with env.get(\"KEY\")\n";
        envFile << "\n";
        envFile << "APP_NAME=" << name << "\n";
        envFile << "APP_ENV=development\n";
        envFile << "DEBUG=false\n";
        envFile.close();
    }
    
    // Write main entry point if it doesn't exist
    if (!fs::exists(main)) {
        std::ofstream mainFile(main);
        if (isModule) {
            mainFile << "// " << name << " - Versscript Native Module\n";
            mainFile << "// Version: " << version << "\n";
            mainFile << "\n";
            mainFile << "<settings: commentMode=javascript>\n";
            mainFile << "\n";
            mainFile << "/// @module " << name << "\n";
            mainFile << "/// @description " << (description.empty() ? "A Versscript native module" : description) << "\n";
            mainFile << "/// @version " << version << "\n";
            mainFile << "\n";
            mainFile << "// Metadata for VS Code autocomplete\n";
            mainFile << "var __meta__ = {\n";
            mainFile << "    module: \"" << (description.empty() ? name : description) << "\",\n";
            mainFile << "    exports: {\n";
            mainFile << "        // FunctionName: { type: \"function\", params: \"(arg1, arg2)\", returns: \"type\", desc: \"Description\" }\n";
            mainFile << "    }\n";
            mainFile << "}\n";
            mainFile << "\n";
            mainFile << "// Import sub-modules and re-export everything\n";
            mainFile << "// var myFeature = require(\"./myFeature\")\n";
            mainFile << "\n";
            mainFile << "/// Example exported function\n";
            mainFile << "/// @param name string - Name to greet\n";
            mainFile << "/// @returns string - Greeting message\n";
            mainFile << "func hello(name) {\n";
            mainFile << "    return \"Hello from " << name << ", \" + name + \"!\"\n";
            mainFile << "}\n";
            mainFile << "\n";
            mainFile << "// Export your module's public API\n";
            mainFile << "exports.hello = hello\n";
        } else {
            mainFile << "// " << name << " - Versscript Project\n";
            mainFile << "// Version: " << version << "\n";
            mainFile << "\n";
            mainFile << "var appName = env.get(\"APP_NAME\")\n";
            mainFile << "println(\"Hello from \" + appName + \"!\")\n";
        }
        mainFile.close();
    }
    
    // Create vs_modules directory for community modules (regular projects only)
    if (!isModule) {
        if (!fs::exists("vs_modules")) {
            fs::create_directory("vs_modules");
        }
    }
    
    std::cout << std::endl << Color::BGreen << "\xe2\x9c\x93" << Color::Reset;
    if (isModule) {
        std::cout << " Module initialized successfully!" << std::endl;
    } else {
        std::cout << " Project initialized successfully!" << std::endl;
    }
    std::cout << std::endl << Color::BWhite << "Created:" << Color::Reset << std::endl;
    std::cout << "  " << Color::Cyan << "verscript_config.json" << Color::Reset << "   Configuration" << std::endl;
    if (!isModule) {
        std::cout << "  " << Color::Cyan << ".env" << Color::Reset << "                    Environment variables" << std::endl;
    }
    if (!fs::exists(main) || main == "main.vs") {
        std::cout << "  " << Color::Cyan << main << Color::Reset << "                 " << (isModule ? "Root file" : "Entry point") << std::endl;
    }
    if (!isModule) {
        std::cout << "  " << Color::Cyan << "vs_modules/" << Color::Reset << "             Community modules directory" << std::endl;
    }
    if (isModule) {
        std::cout << std::endl << Color::BWhite << "Module structure:" << Color::Reset << std::endl;
        std::cout << "  " << Color::Yellow << name << "/" << Color::Reset << std::endl;
        std::cout << "    " << Color::Cyan << "verscript_config.json" << Color::Reset << "  Module configuration (type: module)" << std::endl;
        std::cout << "    " << Color::Cyan << "main.vs" << Color::Reset << "              Root file (re-exports everything)" << std::endl;
        std::cout << "    " << Color::Cyan << "feature.vs" << Color::Reset << "           Sub-module (one per feature)" << std::endl;
        std::cout << std::endl << "Use " << Color::BCyan << "require(\"./feature\")" << Color::Reset << " in main.vs to load sub-modules" << std::endl;
        std::cout << "Use " << Color::BCyan << "exports.X = Y" << Color::Reset << " to export from each file" << std::endl;
        std::cout << "Use " << Color::BCyan << "///" << Color::Reset << " doc comments for VS Code autocomplete" << std::endl;
    } else {
        std::cout << std::endl << "Run your project with: " << Color::BCyan << "verss run " << main << Color::Reset << std::endl;
    }
    
    return 0;
}

// Check if this executable has an embedded Versscript appended to it

int installModule(const std::string& moduleSpec) {
    namespace fs = std::filesystem;
    
    // Parse @author:modulename
    std::string spec = moduleSpec;
    if (spec.empty() || spec[0] != '@') {
        std::cerr << "Error: Invalid module spec. Use: verss install @author:module" << std::endl;
        return 1;
    }
    spec = spec.substr(1); // remove @
    
    auto colonPos = spec.find(':');
    if (colonPos == std::string::npos) {
        std::cerr << "Error: Invalid module spec. Use: verss install @author:module" << std::endl;
        return 1;
    }
    
    std::string author = spec.substr(0, colonPos);
    std::string name = spec.substr(colonPos + 1);
    
    if (author.empty() || name.empty()) {
        std::cerr << "Error: Author and module name cannot be empty" << std::endl;
        return 1;
    }
    
    // Create local vs_modules/@author/modulename/ structure
    fs::path moduleDir = fs::path("vs_modules") / ("@" + author) / name;
    
    if (fs::exists(moduleDir / "main.vs")) {
        std::cout << Color::Yellow << "\xe2\x9a\xa0" << Color::Reset << " Module @" << author << ":" << name << " already exists at " << Color::Cyan << moduleDir.string() << Color::Reset << std::endl;
        return 0;
    }
    
    // Create directory structure
    fs::create_directories(moduleDir);
    
    // Create main.vs skeleton
    std::ofstream mainFile(moduleDir / "main.vs");
    mainFile << "// @" << author << ":" << name << " - Community Module\n";
    mainFile << "// Created with: verss install @" << author << ":" << name << "\n";
    mainFile << "\n";
    mainFile << "<settings: commentMode=javascript>\n";
    mainFile << "\n";
    mainFile << "// Define your module exports here\n";
    mainFile << "// Everything added to 'exports' will be available to importers\n";
    mainFile << "\n";
    mainFile << "exports.version = \"1.0.0\"\n";
    mainFile << "exports.name = \"" << name << "\"\n";
    mainFile << "\n";
    mainFile << "// Example function:\n";
    mainFile << "// exports.hello = func(name) {\n";
    mainFile << "//     return \"Hello from " << name << ", \" + name + \"!\"\n";
    mainFile << "// }\n";
    mainFile.close();
    
    // Create module.json metadata
    std::ofstream meta(moduleDir / "module.json");
    meta << "{\n";
    meta << "  \"name\": \"@" << author << ":" << name << "\",\n";
    meta << "  \"version\": \"1.0.0\",\n";
    meta << "  \"author\": \"" << author << "\",\n";
    meta << "  \"description\": \"\",\n";
    meta << "  \"main\": \"main.vs\",\n";
    meta << "  \"permissions\": [],\n";
    meta << "  \"dependencies\": {}\n";
    meta << "}\n";
    meta.close();
    
    std::cout << Color::BGreen << "\xe2\x9c\x93" << Color::Reset << " Module scaffold created: " << Color::Cyan << moduleDir.string() << "/" << Color::Reset << std::endl;
    std::cout << std::endl;
    std::cout << "  " << Color::BWhite << "Created:" << Color::Reset << std::endl;
    std::cout << "    " << Color::Cyan << (moduleDir / "main.vs").string() << Color::Reset << "    Entry point" << std::endl;
    std::cout << "    " << Color::Cyan << (moduleDir / "module.json").string() << Color::Reset << "  Metadata" << std::endl;
    std::cout << std::endl;
    std::cout << "  " << Color::BWhite << "Use in your scripts:" << Color::Reset << std::endl;
    std::cout << "    " << Color::BCyan << "import @" << author << ":" << name << " -as " << name << Color::Reset << std::endl;
    std::cout << std::endl;
    std::cout << "  Edit " << Color::Cyan << (moduleDir / "main.vs").string() << Color::Reset << " to add your module code." << std::endl;
    
    return 0;
}

static bool tryRunEmbeddedScript(const char* exePath) {
#ifdef _WIN32
    char fullPath[MAX_PATH];
    GetModuleFileNameA(NULL, fullPath, MAX_PATH);
    
    std::ifstream self(fullPath, std::ios::binary | std::ios::ate);
    if (!self.is_open()) return false;
    
    auto fileSize = self.tellg();
    if (fileSize < 16) return false;
    
    // Read trailer: last 16 bytes = [8-byte marker][4-byte scriptLen][4-byte magic]
    self.seekg(-16, std::ios::end);
    char trailer[16];
    self.read(trailer, 16);
    
    // Check marker "VERSPACK" and magic 0x56455253
    if (std::memcmp(trailer, "VERSPACK", 8) != 0) return false;
    uint32_t scriptLen = *reinterpret_cast<uint32_t*>(trailer + 8);
    uint32_t magic = *reinterpret_cast<uint32_t*>(trailer + 12);
    if (magic != 0x56455253) return false;
    
    // Read the embedded script
    auto scriptStart = (std::streamoff)fileSize - 16 - scriptLen;
    if (scriptStart < 0) return false;
    self.seekg(scriptStart);
    std::string script(scriptLen, '\0');
    self.read(script.data(), scriptLen);
    self.close();
    
    // Execute the embedded script
    try {
        versscript::Runtime runtime;
        runtime.setOverridePerms(true);
        runtime.setSetting("__scriptPath__", std::string(fullPath));
        
        versscript::Lexer lexer(script, fullPath);
        auto tokens = lexer.tokenize();
        versscript::Parser parser(tokens, fullPath);
        auto ast = parser.parse();
        runtime.eval(ast, runtime.globalEnv());
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return true; // Return true because we found embedded script, even if it errored
    }
#endif
    return false;
}

// verss test [dir|file...]  — run every .vs file as a separate process and
// check directives written in comments:
//   expect-output: text   (repeatable, compared with stdout+stderr lines that are not warnings)
//   expect-exit: N        (default 0)
//   expect-error: text    (output must contain text)
//   flags: --strict ...   (extra command-line flags)
static int runTestSuite(const char* self, const std::vector<std::string>& targetsIn) {
    namespace fs = std::filesystem;
    std::vector<std::string> targets = targetsIn;
    if (targets.empty()) for (auto d : {"tests/smoke", "tests"}) if (fs::exists(d)) { targets.push_back(d); break; }
    std::vector<fs::path> files;
    for (auto& t : targets) {
        if (fs::is_directory(t)) {
            for (auto& e : fs::recursive_directory_iterator(t))
                if (e.is_regular_file() && (e.path().extension() == ".vs" || e.path().extension() == ".verss")) files.push_back(e.path());
        } else if (fs::exists(t)) files.push_back(t);
    }
    std::sort(files.begin(), files.end());
    if (files.empty()) { std::cerr << "test: no .vs files found" << std::endl; return 1; }
    char exeBuf[1024] = {0};
#ifdef _WIN32
    GetModuleFileNameA(nullptr, exeBuf, sizeof(exeBuf));
#else
    std::strncpy(exeBuf, self, sizeof(exeBuf) - 1);
#endif
    fs::path work = fs::temp_directory_path() / "verss-tests";
    fs::create_directories(work);
    int pass = 0, fail = 0;
    auto t0 = std::chrono::steady_clock::now();
    for (auto& f : files) {
        std::ifstream in(f);
        std::string line, expectOut, expectErr, flags;
        int expectExit = 0;
        bool hasOut = false;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            auto take = [&](const char* key, std::string& dst) {
                auto p = line.find(key);
                if (p == std::string::npos) return false;
                dst = line.substr(p + std::strlen(key));
                if (!dst.empty() && dst[0] == ' ') dst.erase(0, 1);
                return true;
            };
            std::string v;
            if (take("expect-output:", v)) { expectOut += v + "\n"; hasOut = true; }
            else if (take("expect-exit:", v)) expectExit = std::atoi(v.c_str());
            else if (take("expect-error:", v)) expectErr = v;
            else if (take("flags:", v)) flags = v;
        }
        fs::path out = work / (f.stem().string() + ".out");
        std::string cmd = "\"\"" + std::string(exeBuf) + "\" \"" + f.string() + "\" " + flags + " > \"" + out.string() + "\" 2>&1\"";
        int rc = std::system(cmd.c_str());
        std::ifstream o(out, std::ios::binary);
        std::stringstream ss; ss << o.rdbuf();
        std::string colored = ss.str(), raw, clean, l2;
        for (size_t p = 0; p < colored.size(); ++p) {   // strip ANSI colour codes
            if (colored[p] == '\033' && p + 1 < colored.size() && colored[p + 1] == '[') {
                p += 2;
                while (p < colored.size() && !std::isalpha((unsigned char)colored[p])) ++p;
                continue;
            }
            raw += colored[p];
        }
        std::istringstream ls(raw);
        while (std::getline(ls, l2)) {
            if (!l2.empty() && l2.back() == '\r') l2.pop_back();
            // diagnostics on stderr are checked with expect-error, not expect-output
            if (l2.rfind("warning[", 0) == 0 || l2.rfind("  Add one as", 0) == 0 || l2.rfind("  (silence", 0) == 0 ||
                l2.rfind("[debug", 0) == 0 || l2.rfind("[trace]", 0) == 0) continue;
            clean += l2 + "\n";
        }
        std::string why;
        if (rc != expectExit) why = "exit code " + std::to_string(rc) + ", expected " + std::to_string(expectExit) + "\n        output: " + raw.substr(0, 500);
        else if (!expectErr.empty() && raw.find(expectErr) == std::string::npos) why = "output does not contain '" + expectErr + "'\n        output: " + raw.substr(0, 500);
        else if (hasOut && clean != expectOut) why = "output mismatch\n        expected: " + expectOut + "        actual:   " + clean;
        if (why.empty()) { ++pass; std::cout << "  \033[32mPASS\033[0m  " << f.string() << std::endl; }
        else { ++fail; std::cout << "  \033[31mFAIL\033[0m  " << f.string() << "\n        " << why << std::endl; }
    }
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "\n" << pass << " passed, " << fail << " failed (" << ms << " ms)" << std::endl;
    return fail ? 1 : 0;
}

// ─────────────────────────────────────────────────────────────
// Versatile (.vtile): one file with `versscript { }` and `verslang { }` blocks.
//   * verslang blocks are joined and compiled with `verslang` into a DLL
//     next to the file (name.vtile.dll) — this type-checks them and gives a
//     library the script side can load;
//   * versscript blocks run in order as one script (state is shared).
// Lines belonging to the other language are blanked, so error line numbers
// match the .vtile file.
// ─────────────────────────────────────────────────────────────
static int runVtile(const std::string& path, bool devMode, bool debugMode,
                    const std::vector<std::pair<std::string, std::string>>& cliOverrides) {
    namespace fs = std::filesystem;
    std::ifstream in(path, std::ios::binary);
    if (!in) { std::cerr << "Error: cannot open " << path << std::endl; return 1; }
    std::vector<std::string> lines;
    std::string ln;
    while (std::getline(in, ln)) { if (!ln.empty() && ln.back() == '\r') ln.pop_back(); lines.push_back(ln); }

    std::vector<std::string> vs(lines.size()), vl(lines.size());
    int vsBlocks = 0, vlBlocks = 0;
    for (size_t i = 0; i < lines.size(); ++i) {
        std::string t = lines[i];
        size_t a = t.find_first_not_of(" \t");
        t = a == std::string::npos ? "" : t.substr(a);
        bool isVs = t.rfind("versscript", 0) == 0 && t.find('{') != std::string::npos;
        bool isVl = t.rfind("verslang", 0) == 0 && t.find('{') != std::string::npos;
        if (!isVs && !isVl) {
            if (!t.empty() && t.rfind("\xC2\xA7", 0) != 0 && t.rfind("//", 0) != 0)
                std::cerr << "warning[vtile]: " << path << ":" << (i + 1) << ": code outside a block is ignored" << std::endl;
            continue;
        }
        (isVs ? vsBlocks : vlBlocks)++;
        int depth = 0;
        bool started = false;
        size_t j = i;
        for (; j < lines.size(); ++j) {
            const std::string& L = lines[j];
            bool inStr = false;
            char q = 0;
            size_t from = (j == i) ? L.find('{') : 0;
            std::string body;
            for (size_t k = from; k < L.size(); ++k) {
                char c = L[k];
                if (inStr) { if (c == '\\') { ++k; continue; } if (c == q) inStr = false; continue; }
                if (c == '"' || c == '\'') { inStr = true; q = c; continue; }
                if ((unsigned char)c == 0xC2 && k + 1 < L.size() && (unsigned char)L[k + 1] == 0xA7) break;
                if (c == '/' && k + 1 < L.size() && L[k + 1] == '/') break;
                if (c == '{') { ++depth; started = true; }
                else if (c == '}') --depth;
            }
            if (j != i && !(started && depth == 0)) (isVs ? vs : vl)[j] = L;
            if (started && depth == 0) {
                // closing line: keep anything before the final brace
                if (j != i) {
                    size_t cb = L.rfind('}');
                    (isVs ? vs : vl)[j] = L.substr(0, cb);
                }
                break;
            }
        }
        i = j;
    }

    // Generated files go to a per-user cache (the .vtile may sit in a read-only
    // install folder). Relative imports are rewritten to absolute paths so they
    // still resolve against the .vtile's own folder.
    fs::path abs = fs::absolute(path);
    fs::path home = fs::path(abs).parent_path();
    std::string cacheBase;
    if (const char* la = std::getenv("LOCALAPPDATA")) cacheBase = la; else cacheBase = fs::temp_directory_path().string();
    fs::path cache = fs::path(cacheBase) / "Versscript" / "vtile-cache" /
                     (abs.stem().string() + "_" + std::to_string(std::hash<std::string>{}(abs.string()) & 0xFFFFFF));
    std::error_code mkec; fs::create_directories(cache, mkec);
    auto absolutizeImports = [&](std::vector<std::string>& v) {
        for (auto& l : v) {
            size_t a = l.find_first_not_of(" \t");
            if (a == std::string::npos) continue;
            bool imp = l.compare(a, 7, "import ") == 0;
            bool dimp = l.compare(a, 17, "directive import ") == 0;
            if (!imp && !dimp) continue;
            size_t q1 = l.find('"', a), q2 = q1 == std::string::npos ? q1 : l.find('"', q1 + 1);
            if (q2 == std::string::npos) continue;
            std::string target = l.substr(q1 + 1, q2 - q1 - 1);
            if (target.rfind("std/", 0) == 0 || fs::path(target).is_absolute()) continue;
            if (!fs::exists(home / target)) continue;
            std::string full = (home / target).lexically_normal().string();
            std::replace(full.begin(), full.end(), '\\', '/');
            l = l.substr(0, q1 + 1) + full + l.substr(q2);
        }
    };
    absolutizeImports(vl);
    absolutizeImports(vs);

    int rc = 0;
    if (vlBlocks > 0) {
        fs::path src = cache / (abs.stem().string() + ".vlang");
        { std::ofstream o(src, std::ios::binary); for (auto& l : vl) o << l << "\n"; }
        fs::path dll = cache / (abs.stem().string() + ".dll");
        std::error_code tec;
        bool fresh = fs::exists(dll, tec) && fs::last_write_time(dll, tec) >= fs::last_write_time(abs, tec);
        fs::path compiler = vmod::findTool("verslang");
        if (!fresh || std::getenv("VTILE_REBUILD")) {
            if (compiler.empty()) {
                std::cerr << "\033[1;31m[vtile]\033[0m verslang not found (install Verslang or add it to PATH)" << std::endl;
                return 1;
            }
            std::string cmd = vmod::quoteArg(compiler.string()) + " " + vmod::quoteArg(src.string()) +
                              " --format dll -q -o " + vmod::quoteArg(dll.string());
            std::cout.flush();
            std::cerr << "\033[36m[vtile]\033[0m compiling " << vlBlocks << " verslang block(s) -> " << dll.string() << std::endl;
            int crc = vmod::system(cmd);
            if (crc != 0) {
                std::cerr << "\033[1;31m[vtile]\033[0m verslang blocks failed to compile (line numbers refer to " << path << ")" << std::endl;
                rc = 1;
            }
        }
        vmod::setEnv("VTILE_DLL", dll.string());     // scripts: cpp.load(env.get("VTILE_DLL"))
        versscript::vtileTrustedDll() = dll.string();   // loading it needs no `cpp` permission
    }
    vmod::setEnv("VTILE_DIR", home.string());
    if (vsBlocks > 0) {
        fs::path src = cache / (abs.stem().string() + ".vs");
        {
            std::ofstream o(src, std::ios::binary);
            for (auto& l : vs) o << l << "\n";
        }
        int src_rc = runFile(src.string(), devMode, debugMode, cliOverrides);
        if (src_rc != 0) rc = src_rc;
    }
    if (!vsBlocks && !vlBlocks) { std::cerr << "Error: no versscript { } or verslang { } blocks in " << path << std::endl; return 1; }
    return rc;
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    enableVirtualTerminal();
#endif

    // First: check if we are a packed executable with embedded script
    if (tryRunEmbeddedScript(argv[0])) {
        return 0;
    }
    
    if (argc < 2) {
        printHelp();
        return 0;
    }
    
    std::string command = argv[1];
    std::string self = std::filesystem::path(argv[0]).stem().string();
    std::transform(self.begin(), self.end(), self.begin(), ::tolower);

    // `verss file.vs -- a b c`: everything after -- is passed to the script as ARGV
    for (int i = 2; i < argc; i++) {
        if (std::string(argv[i]) == "--") {
            std::string joined;
            for (int k = i + 1; k < argc; k++) { if (k > i + 1) joined += '\x1F'; joined += argv[k]; }
            vmod::setEnv("VERS_ARGS", joined);
            argc = i;
            break;
        }
    }

    if (command == "module" || command == "modules") {
        std::vector<std::string> rest(argv + 2, argv + argc);
        if (command == "modules") rest.insert(rest.begin(), "list");
        std::vector<std::pair<std::string, std::string>> none;
        return vmod::command(rest, vmod::Kind::Script,
            [&](const vmod::Module& m, const std::vector<std::string>&) -> int {
                if (m.kind == vmod::Kind::Tile) return runVtile(m.entry.string(), false, false, none);
                return runFile(m.entry.string(), false, false, none);
            });
    }
    // Started as vtile.exe: `vtile x` runs x.vtile
    if (self == "vtile" && command != "help" && command != "--help" && command != "-h" &&
        command != "version" && command != "--version" && command != "-v" && command != "test") {
        std::string f = command == "run" && argc > 2 ? argv[2] : command;
        if (!std::filesystem::exists(f) && std::filesystem::exists(f + ".vtile")) f += ".vtile";
        if (std::filesystem::path(f).extension() == ".vtile") {
            std::vector<std::pair<std::string, std::string>> none;
            return runVtile(f, false, false, none);
        }
    }
    bool devMode = false;
    bool debugMode = false;
    bool noWindow = false;
    int optLevel = 0;
    std::string outputFile;
    std::string compileMode = "independent";
    std::vector<std::pair<std::string, std::string>> cliOverrides;
    
    // Parse global flags
    for (int i = 2; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--dev") devMode = true;
        else if (arg == "--debug") debugMode = true;
        else if (arg == "--trace") g_run.trace = true;
        else if (arg == "--time" || arg == "--profile") g_run.timing = true;
        else if (arg == "--step") g_run.step = true;
        else if (arg == "-nowarn" || arg == "--no-warnings") cliOverrides.push_back({"warnings", "off"});
        else if (arg == "--werror") cliOverrides.push_back({"warnings", "error"});
        else if (arg == "--strict") cliOverrides.push_back({"strictMode", "true"});
        else if (arg.rfind("--break=", 0) == 0) {
            std::string spec = arg.substr(8);
            auto c = spec.rfind(':');
            std::string f = c == std::string::npos ? "" : spec.substr(0, c);
            int l = std::atoi((c == std::string::npos ? spec : spec.substr(c + 1)).c_str());
            if (l > 0) g_run.breaks.push_back({f, l});
        }
        else if (arg == "-O0") optLevel = 0;
        else if (arg == "-O1") optLevel = 1;
        else if (arg == "-O2") optLevel = 2;
        else if (arg == "-O3") optLevel = 3;
        else if (arg == "--independent") compileMode = "independent";
        else if (arg == "--dependent") compileMode = "dependent";
        else if (arg == "--no-window") noWindow = true;
        else if (arg == "-o" && i + 1 < argc) outputFile = argv[++i];
        else if (arg[0] == '-' && arg.find(':') != std::string::npos) {
            // CLI setting override: -key:value (e.g., -ram:4096mb -instances:64 -mode:dev)
            auto colonPos = arg.find(':');
            std::string key = arg.substr(1, colonPos - 1);
            std::string val = arg.substr(colonPos + 1);
            // Map common short names to settings keys
            if (key == "ram") key = "ram.limit";
            else if (key == "mode") {
                // -mode:dev is a profile shortcut
                key = "profile";
            }
            cliOverrides.push_back({key, val});
        }
    }
    
    // Handle commands
    if (command == "help" || command == "--help" || command == "-h") {
        printHelp();
        return 0;
    }
    if (command == "version" || command == "--version" || command == "-v") {
        std::cout << Color::BWhite << "Versscript" << Color::Reset << " v" << Color::Green << VERSION << Color::Reset << std::endl;
        return 0;
    }
    if (command == "repl") {
        runREPL();
        return 0;
    }
    if (command == "init") {
        bool isModule = false;
        for (int i = 2; i < argc; i++) {
            std::string arg = argv[i];
            if (arg == "--module" || arg == "-m") isModule = true;
        }
        return initProject(isModule);
    }
    if (command == "install") {
        if (argc < 3) {
            std::cerr << "Error: No module specified" << std::endl;
            std::cerr << "Usage: verss install @author:module" << std::endl;
            return 1;
        }
        return installModule(argv[2]);
    }
    if (command == "debug") {
        // Debug Adapter mode — communicates via JSON lines over stdin/stdout
        std::string filename;
        for (int i = 2; i < argc; i++) {
            std::string arg = argv[i];
            if (arg[0] != '-') { filename = arg; break; }
        }
        if (filename.empty()) {
            std::cerr << "Error: No input file specified" << std::endl;
            std::cerr << "Usage: verss debug <file.vs>" << std::endl;
            return 1;
        }
        if (!std::filesystem::exists(filename)) {
            std::cerr << "Error: File not found: " << filename << std::endl;
            return 1;
        }

        versscript::Debugger debugger;
        try {
            versscript::Runtime runtime;
            runtime.setDevMode(true);
            runtime.setOverridePerms(true);
            runtime.setDebugger(&debugger);
            debugger.setRuntime(&runtime);
            if (!cliOverrides.empty()) {
                runtime.applyCliOverrides(cliOverrides);
            }

            // Initialize debug protocol (waits for configurationDone)
            debugger.run(filename);

            // Execute the script with debug hooks active
            runtime.executeFile(filename);

            // Script finished — send terminated event
            debugger.sendEvent("{\"event\":\"terminated\"}");
            return 0;
        } catch (const std::exception& e) {
            // Send error as output and then terminated
            debugger.sendOutput(std::string("Error: ") + e.what() + "\n", "stderr");
            debugger.sendEvent("{\"event\":\"terminated\"}");
            return 1;
        }
    }
    if (command == "test") {
        std::vector<std::string> targets;
        for (int i = 2; i < argc; i++) if (argv[i][0] != '-') targets.push_back(argv[i]);
        return runTestSuite(argv[0], targets);
    }
    if (command == "run") {
        // Find first non-flag argument as filename
        std::string filename;
        for (int i = 2; i < argc; i++) {
            std::string arg = argv[i];
            if (arg[0] != '-') { filename = arg; break; }
        }
        if (filename.empty()) {
            std::cerr << "Error: No input file specified" << std::endl;
            std::cerr << "Usage: verss run <file.vs | scriptName>" << std::endl;
            return 1;
        }
        // If it's a file, run it directly; otherwise treat as project script name
        if (std::filesystem::exists(filename)) {
            auto ext = std::filesystem::path(filename).extension().string();
            if (ext == ".vsbin" || ext == ".verssbin") {
                try {
                    Runtime runtime;
                    runtime.setDevMode(devMode);
                    if (devMode) runtime.setOverridePerms(true);
                    if (!cliOverrides.empty()) runtime.applyCliOverrides(cliOverrides);
                    if (Compiler::runBinary(filename, runtime)) return 0;
                    return 1;
                } catch (const std::exception& e) {
                    std::cerr << "\033[1;31mError\033[0m: " << e.what() << std::endl;
                    return 1;
                }
            }
            if (ext == ".vtile") return runVtile(filename, devMode, debugMode, cliOverrides);
            return runFile(filename, devMode, debugMode, cliOverrides);
        }
        // Try as project script
        return runProjectScript(filename);
    }
    if (command == "obfuscate") {
        std::string inputFile;
        bool obfRename = true, obfStrings = true, obfDead = true;
        for (int i = 2; i < argc; i++) {
            std::string arg = argv[i];
            if (arg == "--no-rename") obfRename = false;
            else if (arg == "--no-strings") obfStrings = false;
            else if (arg == "--no-deadcode") obfDead = false;
            else if (arg == "-o" && i + 1 < argc) outputFile = argv[++i];
            else if (arg[0] != '-') inputFile = arg;
        }
        if (inputFile.empty()) {
            std::cerr << "Error: No input file specified" << std::endl;
            std::cerr << "Usage: verss obfuscate <file.vs> [-o output.vs]" << std::endl;
            return 1;
        }
        if (outputFile.empty()) {
            auto p = std::filesystem::path(inputFile);
            outputFile = (p.parent_path() / (p.stem().string() + ".obf" + p.extension().string())).string();
        }
        return obfuscateFile(inputFile, outputFile, obfRename, obfStrings, obfDead);
    }
    if (command == "check") {
        if (argc < 3) {
            std::cerr << "Error: No input file specified" << std::endl;
            return 1;
        }
        return checkFile(argv[2]);
    }
    if (command == "compile") {
        if (argc < 3) {
            std::cerr << "Error: No input file specified" << std::endl;
            std::cerr << "Usage: verss compile <file.vs> [-o output]" << std::endl;
            return 1;
        }
        std::string input = argv[2];
        if (outputFile.empty()) {
            outputFile = std::filesystem::path(input).stem().string();
        }
        return compileFile(input, outputFile, optLevel, compileMode, noWindow);
    }
    if (command == "dll") {
        // Compile a Versscript file to a Windows DLL
        std::string inputFile;
        std::string exportList;
        for (int i = 2; i < argc; i++) {
            std::string arg = argv[i];
            if (arg == "-o" && i + 1 < argc) { outputFile = argv[++i]; continue; }
            if (arg == "--exports" && i + 1 < argc) { exportList = argv[++i]; continue; }
            if (arg[0] != '-') { inputFile = arg; continue; }
        }
        if (inputFile.empty()) {
            std::cerr << Color::BRed << "Error" << Color::Reset << ": No input file specified" << std::endl;
            std::cerr << "Usage: verss dll <file.vs> [-o output.dll] [--exports fn1,fn2]" << std::endl;
            return 1;
        }
        if (outputFile.empty()) {
            outputFile = std::filesystem::path(inputFile).stem().string() + ".dll";
        }
        Compiler compiler;
        compiler.setMode("independent");
        compiler.setNoWindow(true);  // DLLs don't have console windows
        if (compiler.compileDLL(inputFile, outputFile, exportList)) {
            return 0;
        } else {
            for (auto& err : compiler.errors()) {
                std::cerr << Color::BRed << "Error" << Color::Reset << ": " << err << std::endl;
            }
            return 1;
        }
    }
    if (command == "build") {
        std::string inputFile;
        bool projectMode = false;
        bool singleBinary = false;
        for (int i = 2; i < argc; i++) {
            std::string arg = argv[i];
            if (arg == "--project" || arg == "--all") projectMode = true;
            else if (arg == "--single") singleBinary = true;
            else if (arg[0] != '-') { inputFile = arg; break; }
        }
        
        if (projectMode) {
            // Build all .vs files in the directory
            std::string dir = inputFile.empty() ? "." : inputFile;
            if (!std::filesystem::is_directory(dir)) {
                std::cerr << "Error: Not a directory: " << dir << std::endl;
                return 1;
            }
            
            std::string outDir = outputFile.empty() ? "dist" : outputFile;
            std::filesystem::create_directories(outDir);
            
            int built = 0, failed = 0;
            std::vector<std::string> vsFiles;
            for (auto& entry : std::filesystem::recursive_directory_iterator(dir)) {
                if (entry.is_regular_file()) {
                    auto ext = entry.path().extension().string();
                    if (ext == ".vs" || ext == ".verss") {
                        vsFiles.push_back(entry.path().string());
                    }
                }
            }
            
            if (vsFiles.empty()) {
                std::cerr << "Error: No .vs files found in " << dir << std::endl;
                return 1;
            }
            
            std::cout << Color::BWhite << "Building project: " << Color::Reset << vsFiles.size() << " files" << std::endl;
            
            if (singleBinary) {
                // Combine all files into a single .vsbin bundle
                std::string bundleSource;
                for (auto& f : vsFiles) {
                    std::ifstream in(f);
                    std::string src((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
                    bundleSource += "// --- " + std::filesystem::path(f).filename().string() + " ---\n" + src + "\n";
                }
                std::string bundlePath = outDir + "/project.vsbin";
                // Write as temp .vs then build
                std::string tempVs = outDir + "/_bundle_temp.vs";
                { std::ofstream tmp(tempVs); tmp << bundleSource; }
                Compiler compiler;
                compiler.setDebug(debugMode);
                if (compiler.buildBinary(tempVs, bundlePath)) {
                    built++;
                    std::cout << Color::BGreen << "\xe2\x9c\x93" << Color::Reset << " Bundle: " << bundlePath << std::endl;
                } else {
                    failed++;
                }
                std::filesystem::remove(tempVs);
            } else {
                // Build each file separately
                for (auto& f : vsFiles) {
                    auto stem = std::filesystem::path(f).stem().string();
                    std::string out = outDir + "/" + stem + ".vsbin";
                    Compiler compiler;
                    compiler.setDebug(debugMode);
                    if (compiler.buildBinary(f, out)) {
                        built++;
                    } else {
                        failed++;
                        for (auto& err : compiler.errors()) {
                            std::cerr << "  " << Color::BRed << "Error" << Color::Reset << " (" << f << "): " << err << std::endl;
                        }
                    }
                }
            }
            
            std::cout << std::endl << Color::BGreen << built << " built" << Color::Reset;
            if (failed > 0) std::cout << ", " << Color::BRed << failed << " failed" << Color::Reset;
            std::cout << " -> " << Color::Cyan << outDir << Color::Reset << std::endl;
            return failed > 0 ? 1 : 0;
        }
        
        if (inputFile.empty()) {
            std::cerr << "Error: No input file specified" << std::endl;
            std::cerr << "Usage: verss build <file.vs> [-o output.vsbin]" << std::endl;
            std::cerr << "       verss build --project [dir] [-o outdir] [--single]" << std::endl;
            return 1;
        }
        Compiler compiler;
        compiler.setDebug(debugMode);
        if (compiler.buildBinary(inputFile, outputFile)) {
            return 0;
        } else {
            for (auto& err : compiler.errors()) {
                std::cerr << err << std::endl;
            }
            return 1;
        }
    }
    
    // If no command matches, try to run as file
    if (std::filesystem::exists(command)) {
        auto ext = std::filesystem::path(command).extension().string();
        // Run .vsbin/.verssbin binary files
        if (ext == ".vsbin" || ext == ".verssbin") {
            try {
                Runtime runtime;
                runtime.setDevMode(devMode);
                if (devMode) runtime.setOverridePerms(true);
                if (!cliOverrides.empty()) runtime.applyCliOverrides(cliOverrides);
                if (Compiler::runBinary(command, runtime)) return 0;
                return 1;
            } catch (const std::exception& e) {
                std::cerr << "\033[1;31mError\033[0m: " << e.what() << std::endl;
                return 1;
            }
        }
        if (ext == ".vtile") return runVtile(command, devMode, debugMode, cliOverrides);
        return runFile(command, devMode, debugMode, cliOverrides);
    }
    
    std::cerr << Color::BRed << "Unknown command" << Color::Reset << ": " << command << std::endl;
    std::cerr << "Run " << Color::BCyan << "'verss help'" << Color::Reset << " for usage information" << std::endl;
    return 1;
}
