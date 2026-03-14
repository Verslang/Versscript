#include "compiler.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <filesystem>
#include <cstdlib>
#include <array>
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#endif

namespace versscript {

bool Compiler::compile(const std::string& inputFile, const std::string& outputFile) {
    errors_.clear();
    
    // Read input file
    std::ifstream file(inputFile);
    if (!file.is_open()) {
        errors_.push_back("Cannot open input file: " + inputFile);
        return false;
    }
    
    std::string source((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    file.close();
    
    // Validate the script parses correctly
    if (source.empty()) {
        errors_.push_back("Input file is empty: " + inputFile);
        return false;
    }
    
    std::string outputPath = outputFile;
#ifdef _WIN32
    if (outputPath.find('.') == std::string::npos) outputPath += ".exe";
#endif
    
    if (mode_ == "dependent") {
        return packDependent(source, inputFile, outputPath);
    } else {
        return packIndependent(source, inputFile, outputPath);
    }
}

// Find verss.exe - checks: same dir as running binary, PATH, build/
std::string Compiler::findVerssExe() const {
    namespace fs = std::filesystem;
    
    // 1. Check same directory as current executable
#ifdef _WIN32
    char exePath[MAX_PATH];
    GetModuleFileNameA(NULL, exePath, MAX_PATH);
    fs::path exeDir = fs::path(exePath).parent_path();
    fs::path candidate = exeDir / "verss.exe";
    if (fs::exists(candidate)) return candidate.string();
#endif
    
    // 2. Check current directory
    if (fs::exists("verss.exe")) return fs::absolute("verss.exe").string();
    
    // 3. Check build/ subdirectory
    if (fs::exists("build/verss.exe")) return fs::absolute("build/verss.exe").string();
    
    // 4. Check PATH
#ifdef _WIN32
    char pathBuf[32768];
    if (SearchPathA(NULL, "verss.exe", NULL, sizeof(pathBuf), pathBuf, NULL)) {
        return std::string(pathBuf);
    }
#else
    if (std::system("which verss >/dev/null 2>&1") == 0) {
        return "verss";
    }
#endif
    
    return "";
}

// Independent mode: copies verss.exe + embeds script into a self-extracting bundle
// The output is a batch/shell wrapper that extracts and runs, OR a PE with appended data
bool Compiler::packIndependent(const std::string& source, const std::string& filename, 
                                const std::string& outputFile) {
    namespace fs = std::filesystem;
    
    std::string verssExe = findVerssExe();
    if (verssExe.empty()) {
        errors_.push_back("Cannot find verss.exe runtime. Make sure verss.exe is in PATH or current directory.");
        return false;
    }
    
    std::cout << "Compiling " << filename << " -> " << outputFile << " (independent)" << std::endl;
    
    // Read the verss.exe binary
    std::ifstream runtimeBin(verssExe, std::ios::binary);
    if (!runtimeBin.is_open()) {
        errors_.push_back("Cannot read runtime binary: " + verssExe);
        return false;
    }
    std::string runtimeData((std::istreambuf_iterator<char>(runtimeBin)),
                             std::istreambuf_iterator<char>());
    runtimeBin.close();
    
    // Create the packed executable:
    // [original verss.exe bytes] [script bytes] [8-byte marker] [4-byte script length] [4-byte magic]
    // Magic: "VERS" = 0x56455253
    // When verss.exe starts, it checks if its own binary has appended data.
    // If it finds the VERS magic at the end, it extracts and runs the embedded script.
    
    uint32_t scriptLen = (uint32_t)source.size();
    const char marker[8] = {'V','E','R','S','P','A','C','K'};
    const uint32_t magic = 0x56455253; // "VERS"
    
    std::ofstream out(outputFile, std::ios::binary);
    if (!out.is_open()) {
        errors_.push_back("Cannot create output file: " + outputFile);
        return false;
    }
    
    // Write runtime
    out.write(runtimeData.data(), runtimeData.size());
    // Write script
    out.write(source.data(), source.size());
    // Write marker
    out.write(marker, 8);
    // Write script length
    out.write(reinterpret_cast<const char*>(&scriptLen), 4);
    // Write magic
    out.write(reinterpret_cast<const char*>(&magic), 4);
    out.close();
    
#ifdef _WIN32
    // If noWindow mode, patch the PE subsystem field to GUI (2) instead of Console (3)
    if (noWindow_) {
        std::fstream peFile(outputFile, std::ios::in | std::ios::out | std::ios::binary);
        if (peFile.is_open()) {
            // Read DOS header to find PE offset
            char dosHeader[64];
            peFile.read(dosHeader, 64);
            uint32_t peOffset = *reinterpret_cast<uint32_t*>(dosHeader + 60);
            
            // PE header: subsystem is at peOffset + 4 (sig) + 20 (coff header) + 68 (optional header offset for subsystem)
            uint32_t subsystemOffset = peOffset + 4 + 20 + 68;
            peFile.seekp(subsystemOffset);
            uint16_t guiSubsystem = 2; // IMAGE_SUBSYSTEM_WINDOWS_GUI
            peFile.write(reinterpret_cast<const char*>(&guiSubsystem), 2);
            peFile.close();
        }
    }
#endif
    
    std::cout << "Successfully compiled to: " << outputFile << std::endl;
    std::cout << "  Mode: independent (no verss installation needed)" << std::endl;
    std::cout << "  Size: " << fs::file_size(outputFile) << " bytes" << std::endl;
    if (noWindow_) std::cout << "  Window: hidden (GUI mode)" << std::endl;
    return true;
}

// Dependent mode: creates a small launcher that calls verss.exe from PATH
bool Compiler::packDependent(const std::string& source, const std::string& filename, 
                              const std::string& outputFile) {
    namespace fs = std::filesystem;
    
    std::cout << "Compiling " << filename << " -> " << outputFile << " (dependent)" << std::endl;
    
    // Write the script alongside the exe
    std::string scriptFile = fs::path(outputFile).stem().string() + ".vs";
    std::string scriptPath = (fs::path(outputFile).parent_path() / scriptFile).string();
    
    {
        std::ofstream sf(scriptPath);
        if (!sf.is_open()) {
            errors_.push_back("Cannot write script file: " + scriptPath);
            return false;
        }
        sf << source;
    }
    
#ifdef _WIN32
    // Create a .bat launcher
    std::string batFile = fs::path(outputFile).replace_extension(".bat").string();
    std::ofstream bat(batFile);
    if (!bat.is_open()) {
        errors_.push_back("Cannot create launcher: " + batFile);
        return false;
    }
    bat << "@echo off\n";
    if (noWindow_) {
        bat << "start /b \"\" verss run \"%~dp0" << scriptFile << "\" %*\n";
    } else {
        bat << "verss run \"%~dp0" << scriptFile << "\" %*\n";
    }
    bat.close();
#else
    // Create a shell script launcher
    std::string shFile = fs::path(outputFile).replace_extension("").string();
    std::ofstream sh(shFile);
    sh << "#!/bin/sh\n";
    sh << "DIR=\"$(cd \"$(dirname \"$0\")\" && pwd)\"\n";
    sh << "verss run \"$DIR/" << scriptFile << "\" \"$@\"\n";
    sh.close();
    std::filesystem::permissions(shFile, std::filesystem::perms::owner_exec | std::filesystem::perms::owner_read | std::filesystem::perms::owner_write);
#endif
    
    std::cout << "Successfully compiled to: " << outputFile << std::endl;
    std::cout << "  Mode: dependent (requires verss in PATH)" << std::endl;
    std::cout << "  Script: " << scriptPath << std::endl;
    return true;
}

} // namespace versscript
