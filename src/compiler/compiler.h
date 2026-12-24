#pragma once
#include "parser/ast.h"
#include <string>
#include <vector>

namespace versscript {

class Compiler {
public:
    Compiler() = default;
    
    // Compile a Versscript file to a standalone executable
    bool compile(const std::string& inputFile, const std::string& outputFile);
    
    // Compile a Versscript file to a Windows DLL
    bool compileDLL(const std::string& inputFile, const std::string& outputFile,
                    const std::string& exportList = "");
    
    // Get compilation errors
    const std::vector<std::string>& errors() const { return errors_; }
    
    // Set optimization level (0-3)
    void setOptimization(int level) { optLevel_ = level; }
    
    // Set target platform
    void setTarget(const std::string& target) { target_ = target; }
    
    // Include debug info
    void setDebug(bool debug) { debug_ = debug; }
    
    // Set compilation mode: "independent" or "dependent"
    void setMode(const std::string& mode) { mode_ = mode; }
    
    // Set window mode: true = GUI (no console), false = console
    void setNoWindow(bool noWindow) { noWindow_ = noWindow; }

    // Build a .vsbin binary file from a Versscript source file
    bool buildBinary(const std::string& inputFile, const std::string& outputFile);

    // Run a .vsbin binary file
    static bool runBinary(const std::string& binaryFile, class Runtime& runtime);

private:
    std::vector<std::string> errors_;
    int optLevel_ = 0;
    std::string target_ = "native";
    std::string mode_ = "independent"; // "independent" or "dependent"
    bool debug_ = false;
    bool noWindow_ = false;
    
    // Find the verss.exe runtime binary
    std::string findVerssExe() const;
    
    // Pack script into a self-extracting launcher
    bool packIndependent(const std::string& source, const std::string& filename, const std::string& outputFile);
    
    // Create a dependent launcher (requires verss installed)
    bool packDependent(const std::string& source, const std::string& filename, const std::string& outputFile);
};

} // namespace versscript
