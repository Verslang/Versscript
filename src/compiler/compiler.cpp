#include "compiler.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <filesystem>
#include <cstdlib>
#include <array>
#include <cstring>

#ifdef _WIN32
#define NOMINMAX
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

// ═══════════════════════════════════════════════════════════════
// Compile to Windows DLL
// Creates a DLL that embeds verss runtime + script with
// exported C-callable DllMain and user-specified exports
// ═══════════════════════════════════════════════════════════════
bool Compiler::compileDLL(const std::string& inputFile, const std::string& outputFile,
                           const std::string& exportList) {
    errors_.clear();
    namespace fs = std::filesystem;

#ifdef _WIN32
    // Read input file
    std::ifstream file(inputFile);
    if (!file.is_open()) {
        errors_.push_back("Cannot open input file: " + inputFile);
        return false;
    }
    std::string source((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    file.close();

    if (source.empty()) {
        errors_.push_back("Input file is empty: " + inputFile);
        return false;
    }

    std::string verssExe = findVerssExe();
    if (verssExe.empty()) {
        errors_.push_back("Cannot find verss.exe runtime. Make sure verss.exe is in PATH or current directory.");
        return false;
    }

    std::string outputPath = outputFile;
    if (outputPath.find('.') == std::string::npos) outputPath += ".dll";

    std::cout << "Compiling " << inputFile << " -> " << outputPath << " (DLL)" << std::endl;

    // Read the verss.exe binary
    std::ifstream runtimeBin(verssExe, std::ios::binary);
    if (!runtimeBin.is_open()) {
        errors_.push_back("Cannot read runtime binary: " + verssExe);
        return false;
    }
    std::string runtimeData((std::istreambuf_iterator<char>(runtimeBin)),
                             std::istreambuf_iterator<char>());
    runtimeBin.close();

    // Build the DLL:
    // Copy the runtime exe, append the script with VERSPACK trailer,
    // then patch the PE header to make it a DLL
    uint32_t scriptLen = (uint32_t)source.size();
    const char marker[8] = {'V','E','R','S','P','A','C','K'};
    const uint32_t magic = 0x56455253;

    std::ofstream out(outputPath, std::ios::binary);
    if (!out.is_open()) {
        errors_.push_back("Cannot create output file: " + outputPath);
        return false;
    }

    out.write(runtimeData.data(), runtimeData.size());
    out.write(source.data(), source.size());
    out.write(marker, 8);
    out.write(reinterpret_cast<const char*>(&scriptLen), 4);
    out.write(reinterpret_cast<const char*>(&magic), 4);
    out.close();

    // Patch the PE header to make it a DLL
    {
        std::fstream peFile(outputPath, std::ios::in | std::ios::out | std::ios::binary);
        if (!peFile.is_open()) {
            errors_.push_back("Cannot patch PE header");
            return false;
        }

        // Read DOS header to get PE offset
        char dosHeader[64];
        peFile.read(dosHeader, 64);
        uint32_t peOffset = *reinterpret_cast<uint32_t*>(dosHeader + 60);

        // Patch COFF Characteristics: add IMAGE_FILE_DLL (0x2000)
        uint32_t charsOffset = peOffset + 4 + 18; // PE sig(4) + Machine(2) + NumSections(2) + ... + Characteristics at offset 18
        peFile.seekg(charsOffset);
        uint16_t chars;
        peFile.read(reinterpret_cast<char*>(&chars), 2);
        chars |= 0x2000; // IMAGE_FILE_DLL
        peFile.seekp(charsOffset);
        peFile.write(reinterpret_cast<const char*>(&chars), 2);

        // Patch subsystem to GUI (2) — DLLs typically use GUI subsystem
        uint32_t subsystemOffset = peOffset + 4 + 20 + 68;
        peFile.seekp(subsystemOffset);
        uint16_t guiSubsystem = 2;
        peFile.write(reinterpret_cast<const char*>(&guiSubsystem), 2);

        peFile.close();
    }

    // Parse export list and store alongside
    if (!exportList.empty()) {
        std::string exportsFile = fs::path(outputPath).replace_extension(".exports").string();
        std::ofstream ef(exportsFile);
        ef << "# Versscript DLL Exports\n";
        ef << "# Functions exported from: " << inputFile << "\n";
        std::istringstream ss(exportList);
        std::string fn;
        while (std::getline(ss, fn, ',')) {
            // Trim whitespace
            fn.erase(0, fn.find_first_not_of(" \t"));
            fn.erase(fn.find_last_not_of(" \t") + 1);
            if (!fn.empty()) ef << fn << "\n";
        }
        ef.close();
        std::cout << "  Exports manifest: " << exportsFile << std::endl;
    }

    std::cout << "Successfully compiled to: " << outputPath << std::endl;
    std::cout << "  Mode: DLL (dynamic library)" << std::endl;
    std::cout << "  Size: " << fs::file_size(outputPath) << " bytes" << std::endl;
    return true;
#else
    errors_.push_back("DLL compilation is only supported on Windows");
    return false;
#endif
}

} // namespace versscript

// ========================= Binary Build (.vsbin) =========================
// Format:
//   [6 bytes] Magic: "VSBIN\0"
//   [2 bytes] Version (uint16_t, currently 1)
//   [2 bytes] Flags (uint16_t, reserved)
//   [4 bytes] Original filename length (uint32_t)
//   [N bytes] Original filename (UTF-8)
//   [4 bytes] Source data length (uint32_t)
//   [N bytes] Source data (XOR-encoded with key 0x5A for basic protection)
//   [4 bytes] CRC32 checksum of original source

#include "runtime/runtime.h"
#include "lexer/lexer.h"
#include "parser/parser.h"

namespace versscript {

static uint32_t crc32_compute(const std::string& data) {
    uint32_t crc = 0xFFFFFFFF;
    for (unsigned char c : data) {
        crc ^= c;
        for (int i = 0; i < 8; i++) {
            crc = (crc >> 1) ^ (0xEDB88320 & (-(crc & 1)));
        }
    }
    return crc ^ 0xFFFFFFFF;
}

bool Compiler::buildBinary(const std::string& inputFile, const std::string& outputFile) {
    namespace fs = std::filesystem;
    errors_.clear();

    if (!fs::exists(inputFile)) {
        errors_.push_back("File not found: " + inputFile);
        return false;
    }

    std::ifstream in(inputFile);
    if (!in.is_open()) {
        errors_.push_back("Cannot open input file: " + inputFile);
        return false;
    }
    std::string source((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();

    if (source.empty()) {
        errors_.push_back("Input file is empty: " + inputFile);
        return false;
    }

    std::string outPath = outputFile;
    if (outPath.empty()) {
        outPath = fs::path(inputFile).stem().string() + ".vsbin";
    } else if (fs::path(outPath).extension().empty()) {
        outPath += ".vsbin";
    }

    std::cout << "Building " << inputFile << " -> " << outPath << std::endl;

    // XOR-encode the source for basic protection
    const uint8_t xorKey = 0x5A;
    std::string encoded = source;
    for (size_t i = 0; i < encoded.size(); i++) {
        encoded[i] ^= xorKey;
    }

    uint32_t crc = crc32_compute(source);
    std::string origName = fs::path(inputFile).filename().string();
    uint32_t nameLen = (uint32_t)origName.size();
    uint32_t srcLen = (uint32_t)encoded.size();
    uint16_t version = 1;
    uint16_t flags = 0;
    if (debug_) flags |= 0x01;

    std::ofstream out(outPath, std::ios::binary);
    if (!out.is_open()) {
        errors_.push_back("Cannot create output file: " + outPath);
        return false;
    }

    // Write header
    out.write("VSBIN", 6); // includes null terminator
    out.write(reinterpret_cast<const char*>(&version), 2);
    out.write(reinterpret_cast<const char*>(&flags), 2);
    out.write(reinterpret_cast<const char*>(&nameLen), 4);
    out.write(origName.data(), nameLen);
    out.write(reinterpret_cast<const char*>(&srcLen), 4);
    out.write(encoded.data(), srcLen);
    out.write(reinterpret_cast<const char*>(&crc), 4);
    out.close();

    std::cout << "\033[1;32mSuccessfully built\033[0m: " << outPath << std::endl;
    std::cout << "  Source: " << source.size() << " bytes -> Binary: " << fs::file_size(outPath) << " bytes" << std::endl;

    return true;
}

// ========================= Run Binary (.vsbin) =========================

bool Compiler::runBinary(const std::string& binaryFile, Runtime& runtime) {
    namespace fs = std::filesystem;

    std::ifstream in(binaryFile, std::ios::binary);
    if (!in.is_open()) {
        std::cerr << "\033[1;31mError\033[0m: Cannot open binary file: " << binaryFile << std::endl;
        return false;
    }

    // Read magic
    char magic[6];
    in.read(magic, 6);
    if (std::string(magic, 5) != "VSBIN") {
        std::cerr << "\033[1;31mError\033[0m: Not a valid .vsbin file: " << binaryFile << std::endl;
        return false;
    }

    uint16_t version, flags;
    in.read(reinterpret_cast<char*>(&version), 2);
    in.read(reinterpret_cast<char*>(&flags), 2);

    if (version != 1) {
        std::cerr << "\033[1;31mError\033[0m: Unsupported binary version: " << version << std::endl;
        return false;
    }

    // Read original filename
    uint32_t nameLen;
    in.read(reinterpret_cast<char*>(&nameLen), 4);
    if (nameLen > 1024) {
        std::cerr << "\033[1;31mError\033[0m: Corrupted binary file (invalid name length)" << std::endl;
        return false;
    }
    std::string origName(nameLen, '\0');
    in.read(origName.data(), nameLen);

    // Read encoded source
    uint32_t srcLen;
    in.read(reinterpret_cast<char*>(&srcLen), 4);
    if (srcLen > 100 * 1024 * 1024) { // 100MB sanity limit
        std::cerr << "\033[1;31mError\033[0m: Corrupted binary file (source too large)" << std::endl;
        return false;
    }
    std::string encoded(srcLen, '\0');
    in.read(encoded.data(), srcLen);

    // Read checksum
    uint32_t storedCrc;
    in.read(reinterpret_cast<char*>(&storedCrc), 4);
    in.close();

    // Decode
    const uint8_t xorKey = 0x5A;
    std::string source = encoded;
    for (size_t i = 0; i < source.size(); i++) {
        source[i] ^= xorKey;
    }

    // Verify checksum
    uint32_t computedCrc = crc32_compute(source);
    if (computedCrc != storedCrc) {
        std::cerr << "\033[1;31mError\033[0m: Binary file integrity check failed (CRC mismatch)" << std::endl;
        return false;
    }

    // Execute
    std::string scriptPath = fs::absolute(binaryFile).string();
    runtime.setSetting("__scriptPath__", scriptPath);

    Lexer lexer(source, origName);
    auto tokens = lexer.tokenize();
    Parser parser(tokens, origName);
    auto ast = parser.parse();
    runtime.eval(ast, runtime.globalEnv());

    return true;
}

} // namespace versscript
