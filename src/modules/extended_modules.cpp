#define _USE_MATH_DEFINES
#include "module_loader.h"
#include "runtime/runtime.h"
#include <fstream>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <random>
#include <regex>
#include <array>
#include <cstdio>
#include <chrono>
#include <thread>
#include <cmath>
#include <algorithm>
#include <numeric>
#include <map>
#include <set>
#include <queue>
#include <stack>
#include <bitset>
#include <ctime>
#include <functional>
#include <atomic>
#include <mutex>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <psapi.h>
#include <tlhelp32.h>
#undef min
#undef max
#else
#include <unistd.h>
#include <sys/utsname.h>
#define _popen popen
#define _pclose pclose
#define _putenv_s(name, value) setenv(name, value, 1)
#endif

namespace versscript {

// Helper to create a simple module object with methods
static ValuePtr makeModule() { return Value::makeObject(); }

static void defFn(ValuePtr mod, const std::string& name, NativeFunction fn) {
    mod->objectValue[name] = Value::makeNativeFunction(name, fn);
}

void ModuleLoader::registerExtendedModules(std::shared_ptr<Environment> env) {
    Runtime* const permRt = runtime_;   // for permission checks in the lambdas below

// ==================== 1. json module (handled by builtins registerJSON) ====================

// ==================== 2. path module ====================
{
    auto mod = makeModule();
    defFn(mod, "join", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::filesystem::path p;
        for (auto& a : args) p /= a->toString();
        return Value::makeString(p.string());
    });
    defFn(mod, "dirname", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeString(std::filesystem::path(args[0]->toString()).parent_path().string());
    });
    defFn(mod, "basename", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeString(std::filesystem::path(args[0]->toString()).filename().string());
    });
    defFn(mod, "ext", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeString(std::filesystem::path(args[0]->toString()).extension().string());
    });
    defFn(mod, "stem", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeString(std::filesystem::path(args[0]->toString()).stem().string());
    });
    defFn(mod, "resolve", [](std::vector<ValuePtr> args) -> ValuePtr {
        try { return Value::makeString(std::filesystem::absolute(args[0]->toString()).string()); }
        catch (...) { return Value::makeString(args[0]->toString()); }
    });
    defFn(mod, "normalize", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeString(std::filesystem::path(args[0]->toString()).lexically_normal().string());
    });
    defFn(mod, "isAbsolute", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeBool(std::filesystem::path(args[0]->toString()).is_absolute());
    });
    defFn(mod, "relative", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeString(args[0]->toString());
        return Value::makeString(std::filesystem::relative(args[0]->toString(), args[1]->toString()).string());
    });
    env->define("path", mod);
}

// ==================== 3. os module ====================
{
    auto mod = makeModule();
    defFn(mod, "platform", [](std::vector<ValuePtr>) -> ValuePtr {
#ifdef _WIN32
        return Value::makeString("windows");
#elif __APPLE__
        return Value::makeString("macos");
#else
        return Value::makeString("linux");
#endif
    });
    defFn(mod, "arch", [](std::vector<ValuePtr>) -> ValuePtr {
#if defined(_M_X64) || defined(__x86_64__)
        return Value::makeString("x64");
#elif defined(_M_ARM64) || defined(__aarch64__)
        return Value::makeString("arm64");
#else
        return Value::makeString("x86");
#endif
    });
    defFn(mod, "env", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        const char* val = std::getenv(args[0]->toString().c_str());
        return val ? Value::makeString(val) : Value::makeNull();
    });
    defFn(mod, "setEnv", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
#ifdef _WIN32
        return Value::makeBool(_putenv_s(args[0]->toString().c_str(), args[1]->toString().c_str()) == 0);
#else
        return Value::makeBool(setenv(args[0]->toString().c_str(), args[1]->toString().c_str(), 1) == 0);
#endif
    });
    defFn(mod, "cwd", [](std::vector<ValuePtr>) -> ValuePtr {
        return Value::makeString(std::filesystem::current_path().string());
    });
    defFn(mod, "home", [](std::vector<ValuePtr>) -> ValuePtr {
#ifdef _WIN32
        const char* h = std::getenv("USERPROFILE");
#else
        const char* h = std::getenv("HOME");
#endif
        return h ? Value::makeString(h) : Value::makeString("");
    });
    defFn(mod, "temp", [](std::vector<ValuePtr>) -> ValuePtr {
        return Value::makeString(std::filesystem::temp_directory_path().string());
    });
    defFn(mod, "exec", [permRt](std::vector<ValuePtr> args) -> ValuePtr {
        if (permRt) permRt->permissions().check("process.exec");
        if (args.empty()) return Value::makeString("");
        std::array<char, 4096> buf;
        std::string result;
#ifdef _WIN32
        auto pipe = _popen(args[0]->toString().c_str(), "r");
#else
        auto pipe = popen(args[0]->toString().c_str(), "r");
#endif
        if (pipe) {
            while (fgets(buf.data(), buf.size(), pipe)) result += buf.data();
#ifdef _WIN32
            _pclose(pipe);
#else
            pclose(pipe);
#endif
        }
        while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
        return Value::makeString(result);
    });
    defFn(mod, "exit", [](std::vector<ValuePtr> args) -> ValuePtr {
        int code = args.empty() ? 0 : (int)args[0]->toInt();
        std::exit(code);
        return Value::makeNull();
    });
    defFn(mod, "sleep", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        std::this_thread::sleep_for(std::chrono::milliseconds(args[0]->toInt()));
        return Value::makeNull();
    });
    defFn(mod, "cpus", [](std::vector<ValuePtr>) -> ValuePtr {
        return Value::makeInt(std::thread::hardware_concurrency());
    });
    defFn(mod, "pid", [](std::vector<ValuePtr>) -> ValuePtr {
#ifdef _WIN32
        return Value::makeInt(GetCurrentProcessId());
#else
        return Value::makeInt(getpid());
#endif
    });
    defFn(mod, "uptime", [](std::vector<ValuePtr>) -> ValuePtr {
#ifdef _WIN32
        return Value::makeInt(GetTickCount64() / 1000);
#else
        return Value::makeInt(0);
#endif
    });
    env->define("os", mod);
    env->define("system", mod);
}

// ==================== 4. process module ====================
{
    auto mod = makeModule();
    defFn(mod, "run", [permRt](std::vector<ValuePtr> args) -> ValuePtr {
        if (permRt) permRt->permissions().check("process.exec");
        if (args.empty()) return Value::makeInt(-1);
        return Value::makeInt(std::system(args[0]->toString().c_str()));
    });
    defFn(mod, "spawn", [permRt](std::vector<ValuePtr> args) -> ValuePtr {
        if (permRt) permRt->permissions().check("process.exec");
        if (args.empty()) return Value::makeNull();
#ifdef _WIN32
        std::string cmd = "start /b " + args[0]->toString();
#else
        std::string cmd = args[0]->toString() + " &";
#endif
        std::system(cmd.c_str());
        return Value::makeBool(true);
    });
    defFn(mod, "argv", [](std::vector<ValuePtr>) -> ValuePtr {
        return Value::makeArray(); // Script args not accessible here
    });
    defFn(mod, "execCapture", [permRt](std::vector<ValuePtr> args) -> ValuePtr {
        if (permRt) permRt->permissions().check("process.exec");
        if (args.empty()) return Value::makeNull();
        std::string cmd = args[0]->toString();
        std::array<char, 4096> buffer;
        std::string output;
        int exitCode = -1;
#ifdef _WIN32
        FILE* pipe = _popen(cmd.c_str(), "r");
#else
        FILE* pipe = popen(cmd.c_str(), "r");
#endif
        if (!pipe) return Value::makeNull();
        while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
            output += buffer.data();
        }
#ifdef _WIN32
        exitCode = _pclose(pipe);
#else
        int status = pclose(pipe);
        exitCode = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
        auto result = Value::makeObject();
        result->objectValue["stdout"] = Value::makeString(output);
        result->objectValue["exitCode"] = Value::makeInt(exitCode);
        return result;
    });
    env->define("process", mod);
}

// ==================== 4b. dll module (Windows only) ====================
// Provides DLL injection and process search capabilities
{
    auto mod = makeModule();

#ifdef _WIN32
    // dll.findProcess(name) -> {pid, name} or null
    // Search for a running process by name (e.g., "notepad.exe")
    defFn(mod, "findProcess", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        std::string targetName = args[0]->toString();

        // Case-insensitive comparison
        std::string targetLower = targetName;
        std::transform(targetLower.begin(), targetLower.end(), targetLower.begin(), ::tolower);

        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return Value::makeNull();

        PROCESSENTRY32 pe;
        pe.dwSize = sizeof(pe);
        if (Process32First(snap, &pe)) {
            do {
                std::string exeName(pe.szExeFile);
                std::string exeLower = exeName;
                std::transform(exeLower.begin(), exeLower.end(), exeLower.begin(), ::tolower);
                if (exeLower == targetLower || exeLower.find(targetLower) != std::string::npos) {
                    CloseHandle(snap);
                    auto result = Value::makeObject();
                    result->objectValue["pid"] = Value::makeInt((int64_t)pe.th32ProcessID);
                    result->objectValue["name"] = Value::makeString(exeName);
                    result->objectValue["parentPid"] = Value::makeInt((int64_t)pe.th32ParentProcessID);
                    result->objectValue["threads"] = Value::makeInt((int64_t)pe.cntThreads);
                    return result;
                }
            } while (Process32Next(snap, &pe));
        }
        CloseHandle(snap);
        return Value::makeNull();
    });

    // dll.findAllProcesses(name) -> [{pid, name}, ...]
    defFn(mod, "findAllProcesses", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeArray();
        std::string targetName = args[0]->toString();
        std::string targetLower = targetName;
        std::transform(targetLower.begin(), targetLower.end(), targetLower.begin(), ::tolower);

        auto results = Value::makeArray();
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return results;

        PROCESSENTRY32 pe;
        pe.dwSize = sizeof(pe);
        if (Process32First(snap, &pe)) {
            do {
                std::string exeName(pe.szExeFile);
                std::string exeLower = exeName;
                std::transform(exeLower.begin(), exeLower.end(), exeLower.begin(), ::tolower);
                if (exeLower == targetLower || exeLower.find(targetLower) != std::string::npos) {
                    auto entry = Value::makeObject();
                    entry->objectValue["pid"] = Value::makeInt((int64_t)pe.th32ProcessID);
                    entry->objectValue["name"] = Value::makeString(exeName);
                    entry->objectValue["parentPid"] = Value::makeInt((int64_t)pe.th32ParentProcessID);
                    entry->objectValue["threads"] = Value::makeInt((int64_t)pe.cntThreads);
                    results->arrayValue.push_back(entry);
                }
            } while (Process32Next(snap, &pe));
        }
        CloseHandle(snap);
        return results;
    });

    // dll.listProcesses() -> [{pid, name}, ...]
    defFn(mod, "listProcesses", [](std::vector<ValuePtr>) -> ValuePtr {
        auto results = Value::makeArray();
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return results;

        PROCESSENTRY32 pe;
        pe.dwSize = sizeof(pe);
        if (Process32First(snap, &pe)) {
            do {
                auto entry = Value::makeObject();
                entry->objectValue["pid"] = Value::makeInt((int64_t)pe.th32ProcessID);
                entry->objectValue["name"] = Value::makeString(std::string(pe.szExeFile));
                entry->objectValue["threads"] = Value::makeInt((int64_t)pe.cntThreads);
                results->arrayValue.push_back(entry);
            } while (Process32Next(snap, &pe));
        }
        CloseHandle(snap);
        return results;
    });

    // dll.inject(pid, dllPath) -> {success, error?}
    // Inject a DLL into a process by PID
    defFn(mod, "inject", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) {
            auto r = Value::makeObject();
            r->objectValue["success"] = Value::makeBool(false);
            r->objectValue["error"] = Value::makeString("Usage: dll.inject(pid, dllPath)");
            return r;
        }

        DWORD pid = (DWORD)args[0]->toInt();
        std::string dllPath = args[1]->toString();

        // Resolve to absolute path
        if (!std::filesystem::path(dllPath).is_absolute()) {
            dllPath = std::filesystem::absolute(dllPath).string();
        }

        // Verify the DLL file exists
        if (!std::filesystem::exists(dllPath)) {
            auto r = Value::makeObject();
            r->objectValue["success"] = Value::makeBool(false);
            r->objectValue["error"] = Value::makeString("DLL file not found: " + dllPath);
            return r;
        }

        // Open target process
        HANDLE hProcess = OpenProcess(
            PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
            PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
            FALSE, pid);
        if (!hProcess) {
            auto r = Value::makeObject();
            r->objectValue["success"] = Value::makeBool(false);
            r->objectValue["error"] = Value::makeString("Cannot open process (PID " + std::to_string(pid) + "). Access denied or process not found.");
            return r;
        }

        // Allocate memory in target process for the DLL path
        size_t pathLen = dllPath.size() + 1;
        LPVOID remoteMem = VirtualAllocEx(hProcess, NULL, pathLen,
            MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!remoteMem) {
            CloseHandle(hProcess);
            auto r = Value::makeObject();
            r->objectValue["success"] = Value::makeBool(false);
            r->objectValue["error"] = Value::makeString("VirtualAllocEx failed");
            return r;
        }

        // Write DLL path to target process memory
        if (!WriteProcessMemory(hProcess, remoteMem, dllPath.c_str(), pathLen, NULL)) {
            VirtualFreeEx(hProcess, remoteMem, 0, MEM_RELEASE);
            CloseHandle(hProcess);
            auto r = Value::makeObject();
            r->objectValue["success"] = Value::makeBool(false);
            r->objectValue["error"] = Value::makeString("WriteProcessMemory failed");
            return r;
        }

        // Get LoadLibraryA address (same across processes)
        HMODULE hKernel32 = GetModuleHandleA("kernel32.dll");
        FARPROC loadLibAddr = GetProcAddress(hKernel32, "LoadLibraryA");
        if (!loadLibAddr) {
            VirtualFreeEx(hProcess, remoteMem, 0, MEM_RELEASE);
            CloseHandle(hProcess);
            auto r = Value::makeObject();
            r->objectValue["success"] = Value::makeBool(false);
            r->objectValue["error"] = Value::makeString("Cannot find LoadLibraryA");
            return r;
        }

        // Create remote thread in target process calling LoadLibraryA(dllPath)
        HANDLE hThread = CreateRemoteThread(hProcess, NULL, 0,
            (LPTHREAD_START_ROUTINE)loadLibAddr, remoteMem, 0, NULL);
        if (!hThread) {
            VirtualFreeEx(hProcess, remoteMem, 0, MEM_RELEASE);
            CloseHandle(hProcess);
            auto r = Value::makeObject();
            r->objectValue["success"] = Value::makeBool(false);
            r->objectValue["error"] = Value::makeString("CreateRemoteThread failed. Error: " + std::to_string(GetLastError()));
            return r;
        }

        // Wait for thread completion
        WaitForSingleObject(hThread, 5000);

        // Check if DLL was loaded successfully
        DWORD exitCode = 0;
        GetExitCodeThread(hThread, &exitCode);

        // Clean up
        VirtualFreeEx(hProcess, remoteMem, 0, MEM_RELEASE);
        CloseHandle(hThread);
        CloseHandle(hProcess);

        auto r = Value::makeObject();
        r->objectValue["success"] = Value::makeBool(exitCode != 0);
        r->objectValue["moduleHandle"] = Value::makeInt((int64_t)exitCode);
        if (exitCode == 0) {
            r->objectValue["error"] = Value::makeString("LoadLibraryA returned NULL — DLL may have failed to load");
        }
        return r;
    });

    // dll.injectByName(processName, dllPath) -> {success, pid, error?}
    // Find process by name, then inject
    defFn(mod, "injectByName", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) {
            auto r = Value::makeObject();
            r->objectValue["success"] = Value::makeBool(false);
            r->objectValue["error"] = Value::makeString("Usage: dll.injectByName(processName, dllPath)");
            return r;
        }

        std::string targetName = args[0]->toString();
        std::string dllPath = args[1]->toString();

        // Resolve to absolute path
        if (!std::filesystem::path(dllPath).is_absolute()) {
            dllPath = std::filesystem::absolute(dllPath).string();
        }

        // Find the process
        std::string targetLower = targetName;
        std::transform(targetLower.begin(), targetLower.end(), targetLower.begin(), ::tolower);

        DWORD foundPid = 0;
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap != INVALID_HANDLE_VALUE) {
            PROCESSENTRY32 pe;
            pe.dwSize = sizeof(pe);
            if (Process32First(snap, &pe)) {
                do {
                    std::string exeName(pe.szExeFile);
                    std::string exeLower = exeName;
                    std::transform(exeLower.begin(), exeLower.end(), exeLower.begin(), ::tolower);
                    if (exeLower == targetLower) {
                        foundPid = pe.th32ProcessID;
                        break;
                    }
                } while (Process32Next(snap, &pe));
            }
            CloseHandle(snap);
        }

        if (foundPid == 0) {
            auto r = Value::makeObject();
            r->objectValue["success"] = Value::makeBool(false);
            r->objectValue["error"] = Value::makeString("Process not found: " + targetName);
            return r;
        }

        // Delegate to inject logic
        auto injectArgs = std::vector<ValuePtr>{Value::makeInt((int64_t)foundPid), Value::makeString(dllPath)};
        // Inline inject — replicate the logic
        HANDLE hProcess = OpenProcess(
            PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
            PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
            FALSE, foundPid);
        if (!hProcess) {
            auto r = Value::makeObject();
            r->objectValue["success"] = Value::makeBool(false);
            r->objectValue["pid"] = Value::makeInt((int64_t)foundPid);
            r->objectValue["error"] = Value::makeString("Cannot open process");
            return r;
        }

        size_t pathLen = dllPath.size() + 1;
        LPVOID remoteMem = VirtualAllocEx(hProcess, NULL, pathLen, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!remoteMem) { CloseHandle(hProcess); auto r = Value::makeObject(); r->objectValue["success"] = Value::makeBool(false); r->objectValue["error"] = Value::makeString("VirtualAllocEx failed"); return r; }

        WriteProcessMemory(hProcess, remoteMem, dllPath.c_str(), pathLen, NULL);

        HMODULE hK32 = GetModuleHandleA("kernel32.dll");
        FARPROC llAddr = GetProcAddress(hK32, "LoadLibraryA");

        HANDLE hThread = CreateRemoteThread(hProcess, NULL, 0, (LPTHREAD_START_ROUTINE)llAddr, remoteMem, 0, NULL);
        if (!hThread) {
            VirtualFreeEx(hProcess, remoteMem, 0, MEM_RELEASE);
            CloseHandle(hProcess);
            auto r = Value::makeObject();
            r->objectValue["success"] = Value::makeBool(false);
            r->objectValue["pid"] = Value::makeInt((int64_t)foundPid);
            r->objectValue["error"] = Value::makeString("CreateRemoteThread failed");
            return r;
        }

        WaitForSingleObject(hThread, 5000);
        DWORD exitCode = 0;
        GetExitCodeThread(hThread, &exitCode);

        VirtualFreeEx(hProcess, remoteMem, 0, MEM_RELEASE);
        CloseHandle(hThread);
        CloseHandle(hProcess);

        auto r = Value::makeObject();
        r->objectValue["success"] = Value::makeBool(exitCode != 0);
        r->objectValue["pid"] = Value::makeInt((int64_t)foundPid);
        r->objectValue["moduleHandle"] = Value::makeInt((int64_t)exitCode);
        return r;
    });

    // dll.load(dllPath) -> {handle, error?}
    // Load a DLL into the current process
    defFn(mod, "load", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        std::string dllPath = args[0]->toString();
        HMODULE hMod = LoadLibraryA(dllPath.c_str());
        auto r = Value::makeObject();
        if (hMod) {
            r->objectValue["handle"] = Value::makeInt((int64_t)(uintptr_t)hMod);
            r->objectValue["success"] = Value::makeBool(true);
        } else {
            r->objectValue["handle"] = Value::makeInt(0);
            r->objectValue["success"] = Value::makeBool(false);
            r->objectValue["error"] = Value::makeString("LoadLibrary failed. Error: " + std::to_string(GetLastError()));
        }
        return r;
    });

    // dll.unload(handle) -> bool
    defFn(mod, "unload", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(false);
        HMODULE hMod = (HMODULE)(uintptr_t)args[0]->toInt();
        return Value::makeBool(FreeLibrary(hMod) != 0);
    });

    // dll.getProc(handle, funcName) -> address (int) or null
    defFn(mod, "getProc", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        HMODULE hMod = (HMODULE)(uintptr_t)args[0]->toInt();
        std::string funcName = args[1]->toString();
        FARPROC addr = GetProcAddress(hMod, funcName.c_str());
        if (addr) return Value::makeInt((int64_t)(uintptr_t)addr);
        return Value::makeNull();
    });

#else
    // Stub for non-Windows platforms
    defFn(mod, "findProcess", [](std::vector<ValuePtr>) -> ValuePtr {
        return Value::makeNull();
    });
    defFn(mod, "inject", [](std::vector<ValuePtr>) -> ValuePtr {
        auto r = Value::makeObject();
        r->objectValue["success"] = Value::makeBool(false);
        r->objectValue["error"] = Value::makeString("DLL injection is only supported on Windows");
        return r;
    });
#endif

    env->define("dll", mod);
}

// ==================== 4c. gui module (Windows: native, others: stub) ====================
// Provides GUI dialogs: messageBox, inputBox, fileDialog, folderDialog, notification
{
    auto mod = makeModule();

#ifdef _WIN32
    // gui.messageBox(text, title?, type?) -> int
    // type: "ok" (default), "okcancel", "yesno", "yesnocancel", "retrycancel", "abortretryignore"
    // Returns: 1=OK, 2=Cancel, 6=Yes, 7=No, 3=Abort, 4=Retry, 5=Ignore
    defFn(mod, "messageBox", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeInt(0);
        std::string text = args[0]->toString();
        std::string title = args.size() > 1 ? args[1]->toString() : "Versscript";
        std::string typeStr = args.size() > 2 ? args[2]->toString() : "ok";
        std::string iconStr = args.size() > 3 ? args[3]->toString() : "";

        UINT flags = 0;
        if (typeStr == "okcancel") flags = MB_OKCANCEL;
        else if (typeStr == "yesno") flags = MB_YESNO;
        else if (typeStr == "yesnocancel") flags = MB_YESNOCANCEL;
        else if (typeStr == "retrycancel") flags = MB_RETRYCANCEL;
        else if (typeStr == "abortretryignore") flags = MB_ABORTRETRYIGNORE;
        else flags = MB_OK;

        if (iconStr == "info") flags |= MB_ICONINFORMATION;
        else if (iconStr == "warning") flags |= MB_ICONWARNING;
        else if (iconStr == "error") flags |= MB_ICONERROR;
        else if (iconStr == "question") flags |= MB_ICONQUESTION;

        int result = MessageBoxA(NULL, text.c_str(), title.c_str(), flags);
        return Value::makeInt(result);
    });

    // gui.confirm(text, title?) -> bool
    defFn(mod, "confirm", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(false);
        std::string text = args[0]->toString();
        std::string title = args.size() > 1 ? args[1]->toString() : "Confirm";
        int result = MessageBoxA(NULL, text.c_str(), title.c_str(), MB_YESNO | MB_ICONQUESTION);
        return Value::makeBool(result == IDYES);
    });

    // gui.alert(text, title?) -> null
    defFn(mod, "alert", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        std::string text = args[0]->toString();
        std::string title = args.size() > 1 ? args[1]->toString() : "Alert";
        MessageBoxA(NULL, text.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION);
        return Value::makeNull();
    });

    // gui.error(text, title?) -> null
    defFn(mod, "error", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        std::string text = args[0]->toString();
        std::string title = args.size() > 1 ? args[1]->toString() : "Error";
        MessageBoxA(NULL, text.c_str(), title.c_str(), MB_OK | MB_ICONERROR);
        return Value::makeNull();
    });

    // gui.inputBox(prompt, title?, defaultValue?) -> string or null (cancelled)
    // Uses a Visual Basic-style input box via PowerShell since Win32 has no native input dialog
    defFn(mod, "inputBox", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        std::string prompt = args[0]->toString();
        std::string title = args.size() > 1 ? args[1]->toString() : "Input";
        std::string defaultVal = args.size() > 2 ? args[2]->toString() : "";

        // Escape single quotes for PowerShell
        auto escape = [](const std::string& s) {
            std::string out;
            for (char c : s) {
                if (c == '\'') out += "''";
                else out += c;
            }
            return out;
        };

        std::string cmd = "powershell -NoProfile -Command \""
            "Add-Type -AssemblyName Microsoft.VisualBasic; "
            "[Microsoft.VisualBasic.Interaction]::InputBox('"
            + escape(prompt) + "', '"
            + escape(title) + "', '"
            + escape(defaultVal) + "')\"";

        FILE* pipe = _popen(cmd.c_str(), "r");
        if (!pipe) return Value::makeNull();

        std::string result;
        char buffer[256];
        while (fgets(buffer, sizeof(buffer), pipe)) {
            result += buffer;
        }
        int exitCode = _pclose(pipe);

        // Trim trailing newline
        while (!result.empty() && (result.back() == '\n' || result.back() == '\r'))
            result.pop_back();

        // Empty result means user cancelled
        if (result.empty() && exitCode != 0) return Value::makeNull();
        return Value::makeString(result);
    });

    // gui.fileDialog(title?, filter?, initialDir?) -> string (path) or null
    // filter format: "Description|*.ext|Description2|*.ext2"
    defFn(mod, "fileDialog", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string title = args.size() > 0 ? args[0]->toString() : "Open File";
        std::string filter = args.size() > 1 ? args[1]->toString() : "All Files|*.*";
        std::string initialDir = args.size() > 2 ? args[2]->toString() : "";

        // Convert pipe-separated filter to double-null-terminated format
        std::string filterBuf = filter;
        for (auto& c : filterBuf) {
            if (c == '|') c = '\0';
        }
        filterBuf.push_back('\0');
        filterBuf.push_back('\0');

        char filename[MAX_PATH] = {0};

        OPENFILENAMEA ofn = {};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = NULL;
        ofn.lpstrFilter = filterBuf.c_str();
        ofn.lpstrFile = filename;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrTitle = title.c_str();
        ofn.lpstrInitialDir = initialDir.empty() ? NULL : initialDir.c_str();
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

        if (GetOpenFileNameA(&ofn)) {
            return Value::makeString(filename);
        }
        return Value::makeNull();
    });

    // gui.saveDialog(title?, filter?, initialDir?, defaultName?) -> string or null
    defFn(mod, "saveDialog", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string title = args.size() > 0 ? args[0]->toString() : "Save File";
        std::string filter = args.size() > 1 ? args[1]->toString() : "All Files|*.*";
        std::string initialDir = args.size() > 2 ? args[2]->toString() : "";
        std::string defaultName = args.size() > 3 ? args[3]->toString() : "";

        std::string filterBuf = filter;
        for (auto& c : filterBuf) {
            if (c == '|') c = '\0';
        }
        filterBuf.push_back('\0');
        filterBuf.push_back('\0');

        char filename[MAX_PATH] = {0};
        if (!defaultName.empty()) {
            strncpy(filename, defaultName.c_str(), MAX_PATH - 1);
        }

        OPENFILENAMEA ofn = {};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = NULL;
        ofn.lpstrFilter = filterBuf.c_str();
        ofn.lpstrFile = filename;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrTitle = title.c_str();
        ofn.lpstrInitialDir = initialDir.empty() ? NULL : initialDir.c_str();
        ofn.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;

        if (GetSaveFileNameA(&ofn)) {
            return Value::makeString(filename);
        }
        return Value::makeNull();
    });

    // gui.folderDialog(title?) -> string or null
    defFn(mod, "folderDialog", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string title = args.size() > 0 ? args[0]->toString() : "Select Folder";

        BROWSEINFOA bi = {};
        bi.hwndOwner = NULL;
        bi.lpszTitle = title.c_str();
        bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;

        LPITEMIDLIST pidl = SHBrowseForFolderA(&bi);
        if (pidl) {
            char path[MAX_PATH];
            if (SHGetPathFromIDListA(pidl, path)) {
                CoTaskMemFree(pidl);
                return Value::makeString(path);
            }
            CoTaskMemFree(pidl);
        }
        return Value::makeNull();
    });

    // gui.notification(title, message, timeout_ms?) -> bool
    defFn(mod, "notification", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        std::string title = args[0]->toString();
        std::string message = args[1]->toString();
        int timeout = args.size() > 2 ? (int)args[2]->toInt() : 5000;

        // Use PowerShell for balloon notification
        auto escape = [](const std::string& s) {
            std::string out;
            for (char c : s) {
                if (c == '\'') out += "''";
                else if (c == '"') out += "`\"";
                else out += c;
            }
            return out;
        };

        std::string cmd = "powershell -NoProfile -Command \""
            "Add-Type -AssemblyName System.Windows.Forms; "
            "$n = New-Object System.Windows.Forms.NotifyIcon; "
            "$n.Icon = [System.Drawing.SystemIcons]::Information; "
            "$n.Visible = $true; "
            "$n.ShowBalloonTip(" + std::to_string(timeout) + ", '"
            + escape(title) + "', '" + escape(message) + "', 'Info'); "
            "Start-Sleep -Milliseconds " + std::to_string(timeout) + "; "
            "$n.Dispose()\"";

        int result = system(cmd.c_str());
        return Value::makeBool(result == 0);
    });

    // gui.listDialog(title, items[]) -> selected index or -1
    defFn(mod, "listDialog", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeInt(-1);
        std::string title = args[0]->toString();

        // Build items string for PowerShell
        std::string items;
        if (args[1]->type == ValueType::ARRAY) {
            for (size_t i = 0; i < args[1]->arrayValue.size(); i++) {
                if (i > 0) items += "|";
                items += args[1]->arrayValue[i]->toString();
            }
        }

        auto escape = [](const std::string& s) {
            std::string out;
            for (char c : s) {
                if (c == '\'') out += "''";
                else out += c;
            }
            return out;
        };

        // Use PowerShell ListBox dialog
        std::string cmd = "powershell -NoProfile -Command \""
            "Add-Type -AssemblyName System.Windows.Forms; "
            "Add-Type -AssemblyName System.Drawing; "
            "$form = New-Object System.Windows.Forms.Form; "
            "$form.Text = '" + escape(title) + "'; "
            "$form.Size = New-Object System.Drawing.Size(350,400); "
            "$form.StartPosition = 'CenterScreen'; "
            "$form.FormBorderStyle = 'FixedDialog'; "
            "$form.MaximizeBox = $false; "
            "$lb = New-Object System.Windows.Forms.ListBox; "
            "$lb.Location = New-Object System.Drawing.Point(10,10); "
            "$lb.Size = New-Object System.Drawing.Size(310,300); "
            "$lb.Font = New-Object System.Drawing.Font('Consolas',10); "
            "$items = '" + escape(items) + "' -split '\\|'; "
            "foreach($i in $items){$lb.Items.Add($i)}; "
            "$ok = New-Object System.Windows.Forms.Button; "
            "$ok.Location = New-Object System.Drawing.Point(120,320); "
            "$ok.Size = New-Object System.Drawing.Size(100,30); "
            "$ok.Text = 'Select'; "
            "$ok.DialogResult = 'OK'; "
            "$form.Controls.Add($lb); "
            "$form.Controls.Add($ok); "
            "$form.AcceptButton = $ok; "
            "if($form.ShowDialog() -eq 'OK' -and $lb.SelectedIndex -ge 0){"
            "Write-Output $lb.SelectedIndex}else{Write-Output -1}\"";

        FILE* pipe = _popen(cmd.c_str(), "r");
        if (!pipe) return Value::makeInt(-1);

        std::string result;
        char buffer[64];
        while (fgets(buffer, sizeof(buffer), pipe)) {
            result += buffer;
        }
        _pclose(pipe);

        // Trim
        while (!result.empty() && (result.back() == '\n' || result.back() == '\r'))
            result.pop_back();

        try { return Value::makeInt(std::stoi(result)); }
        catch (...) { return Value::makeInt(-1); }
    });

#else
    // Non-Windows stubs — console fallbacks
    defFn(mod, "messageBox", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (!args.empty()) std::cout << "[GUI] " << args[0]->toString() << std::endl;
        return Value::makeInt(1);
    });
    defFn(mod, "confirm", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (!args.empty()) std::cout << "[GUI] " << args[0]->toString() << " (y/n): ";
        std::string answer; std::getline(std::cin, answer);
        return Value::makeBool(answer == "y" || answer == "Y");
    });
    defFn(mod, "alert", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (!args.empty()) std::cout << "[GUI] " << args[0]->toString() << std::endl;
        return Value::makeNull();
    });
    defFn(mod, "error", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (!args.empty()) std::cerr << "[ERROR] " << args[0]->toString() << std::endl;
        return Value::makeNull();
    });
    defFn(mod, "inputBox", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (!args.empty()) std::cout << args[0]->toString() << ": ";
        std::string answer; std::getline(std::cin, answer);
        return Value::makeString(answer);
    });
    defFn(mod, "fileDialog", [](std::vector<ValuePtr>) -> ValuePtr {
        std::cout << "Enter file path: "; std::string p; std::getline(std::cin, p);
        return p.empty() ? Value::makeNull() : Value::makeString(p);
    });
    defFn(mod, "saveDialog", [](std::vector<ValuePtr>) -> ValuePtr {
        std::cout << "Enter save path: "; std::string p; std::getline(std::cin, p);
        return p.empty() ? Value::makeNull() : Value::makeString(p);
    });
    defFn(mod, "folderDialog", [](std::vector<ValuePtr>) -> ValuePtr {
        std::cout << "Enter folder path: "; std::string p; std::getline(std::cin, p);
        return p.empty() ? Value::makeNull() : Value::makeString(p);
    });
    defFn(mod, "notification", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() >= 2) std::cout << "[Notification] " << args[0]->toString() << ": " << args[1]->toString() << std::endl;
        return Value::makeBool(true);
    });
    defFn(mod, "listDialog", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() >= 2 && args[1]->type == ValueType::ARRAY) {
            for (size_t i = 0; i < args[1]->arrayValue.size(); i++)
                std::cout << "[" << i << "] " << args[1]->arrayValue[i]->toString() << std::endl;
            std::cout << "Select index: "; std::string s; std::getline(std::cin, s);
            try { return Value::makeInt(std::stoi(s)); } catch(...) {}
        }
        return Value::makeInt(-1);
    });
#endif

    env->define("gui", mod);
}

// ==================== 5. time module ====================
{
    auto mod = makeModule();
    defFn(mod, "now", [](std::vector<ValuePtr>) -> ValuePtr {
        return Value::makeInt(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
    });
    defFn(mod, "unix", [](std::vector<ValuePtr>) -> ValuePtr {
        return Value::makeInt(std::time(nullptr));
    });
    defFn(mod, "date", [](std::vector<ValuePtr>) -> ValuePtr {
        auto t = std::time(nullptr);
        auto tm = std::localtime(&t);
        char buf[64];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d", tm);
        return Value::makeString(buf);
    });
    defFn(mod, "time", [](std::vector<ValuePtr>) -> ValuePtr {
        auto t = std::time(nullptr);
        auto tm = std::localtime(&t);
        char buf[64];
        std::strftime(buf, sizeof(buf), "%H:%M:%S", tm);
        return Value::makeString(buf);
    });
    defFn(mod, "datetime", [](std::vector<ValuePtr>) -> ValuePtr {
        auto t = std::time(nullptr);
        auto tm = std::localtime(&t);
        char buf[64];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tm);
        return Value::makeString(buf);
    });
    defFn(mod, "format", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string fmt = args.empty() ? "%Y-%m-%d %H:%M:%S" : args[0]->toString();
        auto t = std::time(nullptr);
        auto tm = std::localtime(&t);
        char buf[256];
        std::strftime(buf, sizeof(buf), fmt.c_str(), tm);
        return Value::makeString(buf);
    });
    defFn(mod, "year", [](std::vector<ValuePtr>) -> ValuePtr {
        auto t = std::time(nullptr); return Value::makeInt(std::localtime(&t)->tm_year + 1900);
    });
    defFn(mod, "month", [](std::vector<ValuePtr>) -> ValuePtr {
        auto t = std::time(nullptr); return Value::makeInt(std::localtime(&t)->tm_mon + 1);
    });
    defFn(mod, "day", [](std::vector<ValuePtr>) -> ValuePtr {
        auto t = std::time(nullptr); return Value::makeInt(std::localtime(&t)->tm_mday);
    });
    defFn(mod, "hour", [](std::vector<ValuePtr>) -> ValuePtr {
        auto t = std::time(nullptr); return Value::makeInt(std::localtime(&t)->tm_hour);
    });
    defFn(mod, "minute", [](std::vector<ValuePtr>) -> ValuePtr {
        auto t = std::time(nullptr); return Value::makeInt(std::localtime(&t)->tm_min);
    });
    defFn(mod, "second", [](std::vector<ValuePtr>) -> ValuePtr {
        auto t = std::time(nullptr); return Value::makeInt(std::localtime(&t)->tm_sec);
    });
    defFn(mod, "weekday", [](std::vector<ValuePtr>) -> ValuePtr {
        auto t = std::time(nullptr); return Value::makeInt(std::localtime(&t)->tm_wday);
    });
    defFn(mod, "elapsed", [](std::vector<ValuePtr> args) -> ValuePtr {
        static auto start = std::chrono::high_resolution_clock::now();
        auto now = std::chrono::high_resolution_clock::now();
        double ms = std::chrono::duration<double, std::milli>(now - start).count();
        if (!args.empty() && args[0]->toString() == "reset") start = now;
        return Value::makeFloat(ms);
    });
    defFn(mod, "measure", [](std::vector<ValuePtr>) -> ValuePtr {
        static auto mark = std::chrono::high_resolution_clock::now();
        auto now = std::chrono::high_resolution_clock::now();
        double ms = std::chrono::duration<double, std::milli>(now - mark).count();
        mark = now;
        return Value::makeFloat(ms);
    });
    env->define("time", mod);
    env->define("datetime", mod);
    env->define("clock", mod);
}

// ==================== 6. regex module ====================
{
    auto mod = makeModule();
    defFn(mod, "match", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        try {
            std::regex re(args[1]->toString());
            return Value::makeBool(std::regex_search(args[0]->toString(), re));
        } catch (...) { return Value::makeBool(false); }
    });
    defFn(mod, "find", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeArray();
        try {
            std::regex re(args[1]->toString());
            auto arr = Value::makeArray();
            std::string s = args[0]->toString();
            std::sregex_iterator it(s.begin(), s.end(), re), end;
            for (; it != end; ++it) arr->arrayValue.push_back(Value::makeString(it->str()));
            return arr;
        } catch (...) { return Value::makeArray(); }
    });
    defFn(mod, "replace", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 3) return args.empty() ? Value::makeString("") : args[0];
        try {
            std::regex re(args[1]->toString());
            return Value::makeString(std::regex_replace(args[0]->toString(), re, args[2]->toString()));
        } catch (...) { return args[0]; }
    });
    defFn(mod, "split", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeArray();
        try {
            std::regex re(args[1]->toString());
            auto arr = Value::makeArray();
            std::string s = args[0]->toString();
            std::sregex_token_iterator it(s.begin(), s.end(), re, -1), end;
            for (; it != end; ++it) arr->arrayValue.push_back(Value::makeString(it->str()));
            return arr;
        } catch (...) { return Value::makeArray(); }
    });
    defFn(mod, "test", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        try {
            std::regex re(args[1]->toString());
            return Value::makeBool(std::regex_match(args[0]->toString(), re));
        } catch (...) { return Value::makeBool(false); }
    });
    env->define("regex", mod);
    env->define("re", mod);
}

// ==================== 7. uuid module ====================
{
    auto mod = makeModule();
    defFn(mod, "v4", [](std::vector<ValuePtr>) -> ValuePtr {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, 15);
        std::uniform_int_distribution<> dis2(8, 11);
        std::string uuid = "";
        const char* hex = "0123456789abcdef";
        for (int i = 0; i < 36; i++) {
            if (i == 8 || i == 13 || i == 18 || i == 23) uuid += '-';
            else if (i == 14) uuid += '4';
            else if (i == 19) uuid += hex[dis2(gen)];
            else uuid += hex[dis(gen)];
        }
        return Value::makeString(uuid);
    });
    defFn(mod, "generate", [](std::vector<ValuePtr> args) -> ValuePtr {
        // Same as v4
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, 15);
        std::string uuid; const char* hex = "0123456789abcdef";
        for (int i = 0; i < 36; i++) {
            if (i == 8 || i == 13 || i == 18 || i == 23) uuid += '-';
            else if (i == 14) uuid += '4';
            else uuid += hex[dis(gen)];
        }
        return Value::makeString(uuid);
    });
    env->define("uuid", mod);
}

// ==================== 8. base64 module ====================
{
    auto mod = makeModule();
    static const std::string b64chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    defFn(mod, "encode", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string in = args[0]->toString(), out;
        int val = 0, valb = -6;
        for (unsigned char c : in) {
            val = (val << 8) + c; valb += 8;
            while (valb >= 0) { out += b64chars[(val >> valb) & 0x3F]; valb -= 6; }
        }
        if (valb > -6) out += b64chars[((val << 8) >> (valb + 8)) & 0x3F];
        while (out.size() % 4) out += '=';
        return Value::makeString(out);
    });
    defFn(mod, "decode", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string in = args[0]->toString(), out;
        std::vector<int> T(256, -1);
        for (int i = 0; i < 64; i++) T[b64chars[i]] = i;
        int val = 0, valb = -8;
        for (unsigned char c : in) {
            if (T[c] == -1) break;
            val = (val << 6) + T[c]; valb += 6;
            if (valb >= 0) { out += char((val >> valb) & 0xFF); valb -= 8; }
        }
        return Value::makeString(out);
    });
    env->define("base64", mod);
}

// ==================== 9. hex module ====================
{
    auto mod = makeModule();
    defFn(mod, "encode", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::ostringstream out;
        for (unsigned char c : args[0]->toString()) out << std::hex << std::setw(2) << std::setfill('0') << (int)c;
        return Value::makeString(out.str());
    });
    defFn(mod, "decode", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string in = args[0]->toString(), out;
        for (size_t i = 0; i + 1 < in.size(); i += 2) {
            out += (char)std::stoi(in.substr(i, 2), nullptr, 16);
        }
        return Value::makeString(out);
    });
    env->define("hex", mod);
}

// ==================== 10. url module ====================
{
    auto mod = makeModule();
    defFn(mod, "encode", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::ostringstream out;
        for (unsigned char c : args[0]->toString()) {
            if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out << c;
            else out << '%' << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << (int)c;
        }
        return Value::makeString(out.str());
    });
    defFn(mod, "decode", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string in = args[0]->toString(), out;
        for (size_t i = 0; i < in.size(); i++) {
            if (in[i] == '%' && i + 2 < in.size()) {
                out += (char)std::stoi(in.substr(i + 1, 2), nullptr, 16); i += 2;
            } else if (in[i] == '+') out += ' ';
            else out += in[i];
        }
        return Value::makeString(out);
    });
    defFn(mod, "parse", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeObject();
        std::string url = args[0]->toString();
        auto obj = Value::makeObject();
        // Extract protocol
        auto protoEnd = url.find("://");
        if (protoEnd != std::string::npos) {
            obj->objectValue["protocol"] = Value::makeString(url.substr(0, protoEnd));
            url = url.substr(protoEnd + 3);
        }
        // Extract host/path
        auto pathStart = url.find('/');
        if (pathStart != std::string::npos) {
            obj->objectValue["host"] = Value::makeString(url.substr(0, pathStart));
            obj->objectValue["path"] = Value::makeString(url.substr(pathStart));
        } else {
            obj->objectValue["host"] = Value::makeString(url);
            obj->objectValue["path"] = Value::makeString("/");
        }
        return obj;
    });
    env->define("url", mod);
}

// ==================== 11. color module ====================
{
    auto mod = makeModule();
    defFn(mod, "rgb", [](std::vector<ValuePtr> args) -> ValuePtr {
        int r = args.size() > 0 ? (int)args[0]->toInt() : 0;
        int g = args.size() > 1 ? (int)args[1]->toInt() : 0;
        int b = args.size() > 2 ? (int)args[2]->toInt() : 0;
        std::ostringstream out;
        out << "#" << std::hex << std::setw(2) << std::setfill('0') << r
            << std::setw(2) << g << std::setw(2) << b;
        return Value::makeString(out.str());
    });
    defFn(mod, "hex", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeArray();
        std::string h = args[0]->toString();
        if (!h.empty() && h[0] == '#') h = h.substr(1);
        auto arr = Value::makeArray();
        if (h.size() >= 6) {
            arr->arrayValue.push_back(Value::makeInt(std::stoi(h.substr(0, 2), nullptr, 16)));
            arr->arrayValue.push_back(Value::makeInt(std::stoi(h.substr(2, 2), nullptr, 16)));
            arr->arrayValue.push_back(Value::makeInt(std::stoi(h.substr(4, 2), nullptr, 16)));
        }
        return arr;
    });
    defFn(mod, "random", [](std::vector<ValuePtr>) -> ValuePtr {
        std::random_device rd; std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, 255);
        std::ostringstream out;
        out << "#" << std::hex << std::setw(2) << std::setfill('0') << dis(gen)
            << std::setw(2) << dis(gen) << std::setw(2) << dis(gen);
        return Value::makeString(out.str());
    });
    env->define("color", mod);
}

// ==================== 12. math (extended) module ====================
{
    auto mod = makeModule();
    defFn(mod, "solve", [](std::vector<ValuePtr> args) -> ValuePtr {
        // Quadratic solver: "ax^2 + bx + c = 0" 
        if (args.empty()) return Value::makeNull();
        std::string eq = args[0]->toString();
        // Strip all spaces
        std::string clean;
        for (char ch : eq) if (ch != ' ') clean += ch;
        // Only take left side of = 
        auto eqPos = clean.find('=');
        if (eqPos != std::string::npos) clean = clean.substr(0, eqPos);
        
        double a = 0, b = 0, c = 0;
        // Parse terms: split on +/- (keeping the sign)
        std::vector<std::string> terms;
        std::string current;
        for (size_t i = 0; i < clean.size(); i++) {
            if (i > 0 && (clean[i] == '+' || clean[i] == '-')) {
                if (!current.empty()) terms.push_back(current);
                current = std::string(1, clean[i]);
            } else {
                current += clean[i];
            }
        }
        if (!current.empty()) terms.push_back(current);
        
        for (auto& term : terms) {
            auto xsq = term.find("x^2");
            auto xp = term.find('x');
            if (xsq != std::string::npos) {
                std::string coeff = term.substr(0, xsq);
                if (coeff.empty() || coeff == "+") a = 1;
                else if (coeff == "-") a = -1;
                else { try { a = std::stod(coeff); } catch (...) {} }
            } else if (xp != std::string::npos) {
                std::string coeff = term.substr(0, xp);
                if (coeff.empty() || coeff == "+") b = 1;
                else if (coeff == "-") b = -1;
                else { try { b = std::stod(coeff); } catch (...) {} }
            } else {
                try { c = std::stod(term); } catch (...) {}
            }
        }
        
        double disc = b * b - 4 * a * c;
        auto result = Value::makeObject();
        result->objectValue["a"] = Value::makeFloat(a);
        result->objectValue["b"] = Value::makeFloat(b);
        result->objectValue["c"] = Value::makeFloat(c);
        result->objectValue["discriminant"] = Value::makeFloat(disc);
        if (disc >= 0) {
            double x1 = (-b + std::sqrt(disc)) / (2 * a);
            double x2 = (-b - std::sqrt(disc)) / (2 * a);
            result->objectValue["x1"] = Value::makeFloat(x1);
            result->objectValue["x2"] = Value::makeFloat(x2);
            auto solutions = Value::makeArray();
            solutions->arrayValue.push_back(Value::makeFloat(x1));
            solutions->arrayValue.push_back(Value::makeFloat(x2));
            result->objectValue["solutions"] = solutions;
        } else {
            result->objectValue["complex"] = Value::makeBool(true);
            double real = -b / (2 * a);
            double imag = std::sqrt(-disc) / (2 * a);
            result->objectValue["x1"] = Value::makeString(std::to_string(real) + " + " + std::to_string(imag) + "i");
            result->objectValue["x2"] = Value::makeString(std::to_string(real) + " - " + std::to_string(imag) + "i");
        }
        return result;
    });
    defFn(mod, "lerp", [](std::vector<ValuePtr> args) -> ValuePtr {
        double a = args[0]->toNumber(), b = args[1]->toNumber(), t = args[2]->toNumber();
        return Value::makeFloat(a + (b - a) * t);
    });
    defFn(mod, "clamp", [](std::vector<ValuePtr> args) -> ValuePtr {
        double val = args[0]->toNumber(), lo = args[1]->toNumber(), hi = args[2]->toNumber();
        return Value::makeFloat(std::max(lo, std::min(val, hi)));
    });
    defFn(mod, "mapRange", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 5) return Value::makeFloat(0);
        double val = args[0]->toNumber(), inMin = args[1]->toNumber(), inMax = args[2]->toNumber(),
               outMin = args[3]->toNumber(), outMax = args[4]->toNumber();
        return Value::makeFloat((val - inMin) / (inMax - inMin) * (outMax - outMin) + outMin);
    });
    defFn(mod, "distance", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 4) return Value::makeFloat(0);
        double dx = args[2]->toNumber() - args[0]->toNumber();
        double dy = args[3]->toNumber() - args[1]->toNumber();
        return Value::makeFloat(std::sqrt(dx * dx + dy * dy));
    });
    defFn(mod, "radians", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeFloat(args[0]->toNumber() * M_PI / 180.0);
    });
    defFn(mod, "degrees", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeFloat(args[0]->toNumber() * 180.0 / M_PI);
    });
    defFn(mod, "isPrime", [](std::vector<ValuePtr> args) -> ValuePtr {
        int64_t n = args[0]->toInt();
        if (n < 2) return Value::makeBool(false);
        for (int64_t i = 2; i * i <= n; i++) if (n % i == 0) return Value::makeBool(false);
        return Value::makeBool(true);
    });
    defFn(mod, "gcd", [](std::vector<ValuePtr> args) -> ValuePtr {
        int64_t a = args[0]->toInt(), b = args[1]->toInt();
        while (b) { int64_t t = b; b = a % b; a = t; } return Value::makeInt(std::abs(a));
    });
    defFn(mod, "lcm", [](std::vector<ValuePtr> args) -> ValuePtr {
        int64_t a = args[0]->toInt(), b = args[1]->toInt();
        int64_t g = a; int64_t t = b; while (t) { int64_t tmp = t; t = g % t; g = tmp; }
        return Value::makeInt(std::abs(a / g * b));
    });
    defFn(mod, "factorial", [](std::vector<ValuePtr> args) -> ValuePtr {
        int64_t n = args[0]->toInt(), r = 1;
        for (int64_t i = 2; i <= n; i++) r *= i;
        return Value::makeInt(r);
    });
    defFn(mod, "fibonacci", [](std::vector<ValuePtr> args) -> ValuePtr {
        int64_t n = args[0]->toInt(), a = 0, b = 1;
        for (int64_t i = 0; i < n; i++) { int64_t t = b; b = a + b; a = t; }
        return Value::makeInt(a);
    });
    defFn(mod, "matrix", [](std::vector<ValuePtr> args) -> ValuePtr {
        int rows = args.size() > 0 ? (int)args[0]->toInt() : 3;
        int cols = args.size() > 1 ? (int)args[1]->toInt() : 3;
        auto mat = Value::makeArray();
        for (int i = 0; i < rows; i++) {
            auto row = Value::makeArray();
            for (int j = 0; j < cols; j++) row->arrayValue.push_back(Value::makeFloat(0));
            mat->arrayValue.push_back(row);
        }
        return mat;
    });
    defFn(mod, "sum", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeFloat(0);
        if (args[0]->type == ValueType::ARRAY) {
            double sum = 0;
            for (auto& v : args[0]->arrayValue) sum += v->toNumber();
            return Value::makeFloat(sum);
        }
        double sum = 0; for (auto& a : args) sum += a->toNumber();
        return Value::makeFloat(sum);
    });
    defFn(mod, "avg", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeFloat(0);
        if (args[0]->type == ValueType::ARRAY && !args[0]->arrayValue.empty()) {
            double sum = 0;
            for (auto& v : args[0]->arrayValue) sum += v->toNumber();
            return Value::makeFloat(sum / args[0]->arrayValue.size());
        }
        return Value::makeFloat(0);
    });
    defFn(mod, "min", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args[0]->type == ValueType::ARRAY) {
            double m = args[0]->arrayValue[0]->toNumber();
            for (auto& v : args[0]->arrayValue) m = std::min(m, v->toNumber());
            return Value::makeFloat(m);
        }
        return Value::makeFloat(std::min(args[0]->toNumber(), args[1]->toNumber()));
    });
    defFn(mod, "max", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args[0]->type == ValueType::ARRAY) {
            double m = args[0]->arrayValue[0]->toNumber();
            for (auto& v : args[0]->arrayValue) m = std::max(m, v->toNumber());
            return Value::makeFloat(m);
        }
        return Value::makeFloat(std::max(args[0]->toNumber(), args[1]->toNumber()));
    });
    defFn(mod, "median", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeFloat(0);
        std::vector<double> vals;
        for (auto& v : args[0]->arrayValue) vals.push_back(v->toNumber());
        std::sort(vals.begin(), vals.end());
        size_t n = vals.size();
        return Value::makeFloat(n % 2 ? vals[n / 2] : (vals[n / 2 - 1] + vals[n / 2]) / 2.0);
    });
    defFn(mod, "stddev", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeFloat(0);
        double sum = 0, sq = 0; int n = (int)args[0]->arrayValue.size();
        for (auto& v : args[0]->arrayValue) { double x = v->toNumber(); sum += x; sq += x * x; }
        double mean = sum / n;
        return Value::makeFloat(std::sqrt(sq / n - mean * mean));
    });
    // Merge extended math functions into existing builtin math object
    auto existing = env->get("math");
    if (existing && existing->type == ValueType::OBJECT) {
        for (auto& [key, val] : mod->objectValue) {
            existing->objectValue[key] = val;
        }
    } else {
        env->define("math", mod);
    }
    env->define("mathx", mod);
}

// ==================== 13. random module ====================
{
    auto mod = makeModule();
    defFn(mod, "int", [](std::vector<ValuePtr> args) -> ValuePtr {
        int lo = args.size() > 0 ? (int)args[0]->toInt() : 0;
        int hi = args.size() > 1 ? (int)args[1]->toInt() : 100;
        std::random_device rd; std::mt19937 gen(rd());
        return Value::makeInt(std::uniform_int_distribution<>(lo, hi)(gen));
    });
    defFn(mod, "float", [](std::vector<ValuePtr> args) -> ValuePtr {
        double lo = args.size() > 0 ? args[0]->toNumber() : 0;
        double hi = args.size() > 1 ? args[1]->toNumber() : 1;
        std::random_device rd; std::mt19937 gen(rd());
        return Value::makeFloat(std::uniform_real_distribution<>(lo, hi)(gen));
    });
    defFn(mod, "bool", [](std::vector<ValuePtr>) -> ValuePtr {
        std::random_device rd; return Value::makeBool(rd() % 2 == 0);
    });
    defFn(mod, "choice", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY || args[0]->arrayValue.empty()) return Value::makeNull();
        std::random_device rd; std::mt19937 gen(rd());
        return args[0]->arrayValue[std::uniform_int_distribution<>(0, (int)args[0]->arrayValue.size() - 1)(gen)];
    });
    defFn(mod, "shuffle", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return args.empty() ? Value::makeArray() : args[0];
        auto arr = Value::makeArray();
        arr->arrayValue = args[0]->arrayValue;
        std::random_device rd; std::mt19937 gen(rd());
        std::shuffle(arr->arrayValue.begin(), arr->arrayValue.end(), gen);
        return arr;
    });
    defFn(mod, "string", [](std::vector<ValuePtr> args) -> ValuePtr {
        int len = args.size() > 0 ? (int)args[0]->toInt() : 16;
        std::string chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
        std::random_device rd; std::mt19937 gen(rd());
        std::string result;
        for (int i = 0; i < len; i++) result += chars[std::uniform_int_distribution<>(0, (int)chars.size() - 1)(gen)];
        return Value::makeString(result);
    });
    env->define("random", mod);
    env->define("rand", mod);
}

// ==================== 14. log module ====================
{
    auto mod = makeModule();
    defFn(mod, "info", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::cout << "[INFO] ";
        for (auto& a : args) std::cout << a->toString() << " ";
        std::cout << std::endl;
        return Value::makeNull();
    });
    defFn(mod, "warn", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::cerr << "[WARN] ";
        for (auto& a : args) std::cerr << a->toString() << " ";
        std::cerr << std::endl;
        return Value::makeNull();
    });
    defFn(mod, "error", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::cerr << "[ERROR] ";
        for (auto& a : args) std::cerr << a->toString() << " ";
        std::cerr << std::endl;
        return Value::makeNull();
    });
    defFn(mod, "debug", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::cout << "[DEBUG] ";
        for (auto& a : args) std::cout << a->toString() << " ";
        std::cout << std::endl;
        return Value::makeNull();
    });
    defFn(mod, "trace", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto t = std::time(nullptr); auto tm = std::localtime(&t);
        char buf[32]; std::strftime(buf, sizeof(buf), "%H:%M:%S", tm);
        std::cout << "[" << buf << "] ";
        for (auto& a : args) std::cout << a->toString() << " ";
        std::cout << std::endl;
        return Value::makeNull();
    });
    defFn(mod, "toFile", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        std::ofstream f(args[0]->toString(), std::ios::app);
        auto t = std::time(nullptr); auto tm = std::localtime(&t);
        char buf[32]; std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tm);
        f << "[" << buf << "] ";
        for (size_t i = 1; i < args.size(); i++) f << args[i]->toString() << " ";
        f << "\n";
        return Value::makeBool(true);
    });
    env->define("log", mod);
    env->define("logger", mod);
}

// ==================== 15. assert module ====================
{
    auto mod = makeModule();
    defFn(mod, "equal", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("assert.equal requires 2 arguments");
        if (args[0]->toString() != args[1]->toString())
            throw std::runtime_error("Assertion failed: " + args[0]->toString() + " != " + args[1]->toString());
        return Value::makeBool(true);
    });
    defFn(mod, "notEqual", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("assert.notEqual requires 2 arguments");
        if (args[0]->toString() == args[1]->toString())
            throw std::runtime_error("Assertion failed: values are equal: " + args[0]->toString());
        return Value::makeBool(true);
    });
    defFn(mod, "isTrue", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || !args[0]->toBool())
            throw std::runtime_error("Assertion failed: expected true");
        return Value::makeBool(true);
    });
    defFn(mod, "isFalse", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->toBool())
            throw std::runtime_error("Assertion failed: expected false");
        return Value::makeBool(true);
    });
    defFn(mod, "isNull", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::NULL_VALUE)
            throw std::runtime_error("Assertion failed: expected null");
        return Value::makeBool(true);
    });
    defFn(mod, "throws", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeBool(true); // Stub
    });
    defFn(mod, "type", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("assert.type requires 2 arguments");
        std::string expected = args[1]->toString();
        std::string actual;
        switch (args[0]->type) {
            case ValueType::STRING: actual = "string"; break;
            case ValueType::INTEGER: actual = "int"; break;
            case ValueType::FLOAT: actual = "float"; break;
            case ValueType::BOOLEAN: actual = "bool"; break;
            case ValueType::ARRAY: actual = "array"; break;
            case ValueType::OBJECT: actual = "object"; break;
            case ValueType::NULL_VALUE: actual = "null"; break;
            case ValueType::FUNCTION: actual = "function"; break;
            default: actual = "unknown"; break;
        }
        if (actual != expected)
            throw std::runtime_error("Assertion failed: expected type " + expected + ", got " + actual);
        return Value::makeBool(true);
    });
    env->define("assert", mod);
    env->define("test", mod);
}

// ==================== 16. event module ====================
{
    auto mod = makeModule();
    static std::unordered_map<std::string, std::vector<ValuePtr>> eventHandlers;
    defFn(mod, "on", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        eventHandlers[args[0]->toString()].push_back(args[1]);
        return Value::makeBool(true);
    });
    defFn(mod, "off", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(false);
        eventHandlers.erase(args[0]->toString());
        return Value::makeBool(true);
    });
    defFn(mod, "emit", [this](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(false);
        std::string name = args[0]->toString();
        std::vector<ValuePtr> eventArgs(args.begin() + 1, args.end());
        if (eventHandlers.count(name)) {
            for (auto& handler : eventHandlers[name]) {
                if (runtime_) runtime_->callFunction(handler, eventArgs, runtime_->globalEnv());
            }
        }
        return Value::makeBool(true);
    });
    defFn(mod, "once", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        // Store with a marker for single-use
        eventHandlers[args[0]->toString()].push_back(args[1]);
        return Value::makeBool(true);
    });
    defFn(mod, "listeners", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeInt(0);
        return Value::makeInt(eventHandlers[args[0]->toString()].size());
    });
    env->define("event", mod);
    env->define("events", mod);
    env->define("emitter", mod);
}

// ==================== 17. promise/async module ====================
{
    auto mod = makeModule();
    defFn(mod, "resolve", [](std::vector<ValuePtr> args) -> ValuePtr {
        return args.empty() ? Value::makeNull() : args[0];
    });
    defFn(mod, "reject", [](std::vector<ValuePtr> args) -> ValuePtr {
        throw std::runtime_error(args.empty() ? "Promise rejected" : args[0]->toString());
        return Value::makeNull();
    });
    defFn(mod, "all", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeArray();
        return args[0]; // In sync mode, all values are already resolved
    });
    defFn(mod, "delay", [](std::vector<ValuePtr> args) -> ValuePtr {
        int ms = args.size() > 0 ? (int)args[0]->toInt() : 1000;
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        return args.size() > 1 ? args[1] : Value::makeNull();
    });
    env->define("async", mod);
    env->define("promise", mod);
}

// ==================== 18. buffer module ====================
{
    auto mod = makeModule();
    defFn(mod, "create", [](std::vector<ValuePtr> args) -> ValuePtr {
        int size = args.size() > 0 ? (int)args[0]->toInt() : 256;
        auto buf = Value::makeObject();
        buf->objectValue["_data"] = Value::makeString(std::string(size, '\0'));
        buf->objectValue["size"] = Value::makeInt(size);
        buf->objectValue["type"] = Value::makeString("buffer");
        return buf;
    });
    defFn(mod, "from", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        auto buf = Value::makeObject();
        buf->objectValue["_data"] = Value::makeString(args[0]->toString());
        buf->objectValue["size"] = Value::makeInt((int)args[0]->toString().size());
        buf->objectValue["type"] = Value::makeString("buffer");
        return buf;
    });
    defFn(mod, "toString", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::OBJECT) return Value::makeString("");
        auto it = args[0]->objectValue.find("_data");
        return it != args[0]->objectValue.end() ? it->second : Value::makeString("");
    });
    defFn(mod, "concat", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string result;
        for (auto& a : args) {
            if (a->type == ValueType::OBJECT && a->objectValue.count("_data"))
                result += a->objectValue["_data"]->toString();
            else result += a->toString();
        }
        auto buf = Value::makeObject();
        buf->objectValue["_data"] = Value::makeString(result);
        buf->objectValue["size"] = Value::makeInt((int)result.size());
        buf->objectValue["type"] = Value::makeString("buffer");
        return buf;
    });
    env->define("buffer", mod);
    env->define("buf", mod);
}

// ==================== 19. stream module ====================
{
    auto mod = makeModule();
    defFn(mod, "readable", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto stream = Value::makeObject();
        stream->objectValue["type"] = Value::makeString("readable");
        stream->objectValue["buffer"] = Value::makeArray();
        stream->objectValue["ended"] = Value::makeBool(false);
        return stream;
    });
    defFn(mod, "writable", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto stream = Value::makeObject();
        stream->objectValue["type"] = Value::makeString("writable");
        stream->objectValue["buffer"] = Value::makeArray();
        stream->objectValue["ended"] = Value::makeBool(false);
        return stream;
    });
    defFn(mod, "pipe", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        // Copy buffer from readable to writable
        if (args[0]->type == ValueType::OBJECT && args[1]->type == ValueType::OBJECT) {
            args[1]->objectValue["buffer"] = args[0]->objectValue["buffer"];
        }
        return args[1];
    });
    env->define("stream", mod);
}

// ==================== 20. config module ====================
{
    auto mod = makeModule();
    static std::unordered_map<std::string, ValuePtr> configStore;
    defFn(mod, "set", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        configStore[args[0]->toString()] = args[1];
        return Value::makeBool(true);
    });
    defFn(mod, "get", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        auto it = configStore.find(args[0]->toString());
        if (it != configStore.end()) return it->second;
        return args.size() > 1 ? args[1] : Value::makeNull();
    });
    defFn(mod, "load", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(false);
        std::ifstream f(args[0]->toString());
        if (!f) return Value::makeBool(false);
        std::string line;
        while (std::getline(f, line)) {
            auto eq = line.find('=');
            if (eq != std::string::npos && !line.empty() && line[0] != '#')
                configStore[line.substr(0, eq)] = Value::makeString(line.substr(eq + 1));
        }
        return Value::makeBool(true);
    });
    defFn(mod, "save", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(false);
        std::ofstream f(args[0]->toString());
        for (auto& [k, v] : configStore) f << k << "=" << v->toString() << "\n";
        return Value::makeBool(true);
    });
    defFn(mod, "has", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeBool(!args.empty() && configStore.count(args[0]->toString()));
    });
    defFn(mod, "keys", [](std::vector<ValuePtr>) -> ValuePtr {
        auto arr = Value::makeArray();
        for (auto& [k, v] : configStore) arr->arrayValue.push_back(Value::makeString(k));
        return arr;
    });
    env->define("config", mod);
    env->define("cfg", mod);
    env->define("ini", mod);
}

// ==================== 20b. settings module (vconf system) ====================
{
    auto mod = makeModule();
    Runtime* rt = runtime_;
    
    // settings.get(key) - get a setting value
    defFn(mod, "get", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || !rt) return Value::makeNull();
        std::string val = rt->getSetting(args[0]->toString());
        if (val.empty()) return args.size() > 1 ? args[1] : Value::makeNull();
        return Value::makeString(val);
    });
    
    // settings.set(key, value) - set a runtime setting
    defFn(mod, "set", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2 || !rt) return Value::makeBool(false);
        rt->setSetting(args[0]->toString(), args[1]->toString());
        return Value::makeBool(true);
    });
    
    // settings.load(path) - load a .vconf file
    defFn(mod, "load", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || !rt) return Value::makeBool(false);
        return Value::makeBool(rt->loadVconfFile(args[0]->toString()));
    });
    
    // settings.reload() - reload entire settings hierarchy
    defFn(mod, "reload", [rt](std::vector<ValuePtr>) -> ValuePtr {
        if (!rt) return Value::makeBool(false);
        rt->reloadSettings();
        return Value::makeBool(true);
    });
    
    // settings.all() - get all settings as object
    defFn(mod, "all", [rt](std::vector<ValuePtr>) -> ValuePtr {
        if (!rt) return Value::makeObject();
        auto obj = Value::makeObject();
        for (auto& [k, v] : rt->allSettings()) {
            obj->objectValue[k] = Value::makeString(v);
        }
        return obj;
    });
    
    // settings.keys() - get all setting keys
    defFn(mod, "keys", [rt](std::vector<ValuePtr>) -> ValuePtr {
        if (!rt) return Value::makeArray();
        auto arr = Value::makeArray();
        for (auto& [k, v] : rt->allSettings()) {
            arr->arrayValue.push_back(Value::makeString(k));
        }
        return arr;
    });
    
    // settings.has(key) - check if a setting exists
    defFn(mod, "has", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || !rt) return Value::makeBool(false);
        return Value::makeBool(!rt->getSetting(args[0]->toString()).empty());
    });
    
    // settings.profile(name) - apply a named profile
    defFn(mod, "profile", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || !rt) return Value::makeBool(false);
        rt->applyProfile(args[0]->toString());
        return Value::makeBool(true);
    });
    
    // settings.remove(key) - remove a setting
    defFn(mod, "remove", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || !rt) return Value::makeBool(false);
        rt->setSetting(args[0]->toString(), "");
        return Value::makeBool(true);
    });
    
    env->define("settings", mod);
}

// ==================== 21-30: Data structure modules ====================

// 21. stack
{
    auto mod = makeModule();
    defFn(mod, "create", [](std::vector<ValuePtr>) -> ValuePtr {
        auto s = Value::makeObject();
        s->objectValue["_items"] = Value::makeArray();
        s->objectValue["type"] = Value::makeString("stack");
        return s;
    });
    defFn(mod, "push", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2 || args[0]->type != ValueType::OBJECT) return Value::makeNull();
        args[0]->objectValue["_items"]->arrayValue.push_back(args[1]);
        return args[0];
    });
    defFn(mod, "pop", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->objectValue["_items"]->arrayValue.empty()) return Value::makeNull();
        auto& items = args[0]->objectValue["_items"]->arrayValue;
        auto val = items.back(); items.pop_back();
        return val;
    });
    defFn(mod, "peek", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->objectValue["_items"]->arrayValue.empty()) return Value::makeNull();
        return args[0]->objectValue["_items"]->arrayValue.back();
    });
    defFn(mod, "size", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeInt(0);
        return Value::makeInt(args[0]->objectValue["_items"]->arrayValue.size());
    });
    defFn(mod, "isEmpty", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(true);
        return Value::makeBool(args[0]->objectValue["_items"]->arrayValue.empty());
    });
    env->define("stack", mod);
}

// 22. queue
{
    auto mod = makeModule();
    defFn(mod, "create", [](std::vector<ValuePtr>) -> ValuePtr {
        auto q = Value::makeObject();
        q->objectValue["_items"] = Value::makeArray();
        return q;
    });
    defFn(mod, "enqueue", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        args[0]->objectValue["_items"]->arrayValue.push_back(args[1]);
        return args[0];
    });
    defFn(mod, "dequeue", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->objectValue["_items"]->arrayValue.empty()) return Value::makeNull();
        auto& items = args[0]->objectValue["_items"]->arrayValue;
        auto val = items.front(); items.erase(items.begin());
        return val;
    });
    defFn(mod, "front", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->objectValue["_items"]->arrayValue.empty()) return Value::makeNull();
        return args[0]->objectValue["_items"]->arrayValue.front();
    });
    defFn(mod, "size", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeInt(args.empty() ? 0 : args[0]->objectValue["_items"]->arrayValue.size());
    });
    env->define("queue", mod);
}

// 23. linkedlist, 24. set, 25. map, 26. graph, 27. tree, 28. heap, 29. trie, 30. bitset
{
    auto set = makeModule();
    static std::unordered_map<int, std::set<std::string>> sets;
    static int setId = 0;
    defFn(set, "create", [](std::vector<ValuePtr>) -> ValuePtr { sets[++setId] = {}; return Value::makeInt(setId); });
    defFn(set, "add", [](std::vector<ValuePtr> args) -> ValuePtr { sets[(int)args[0]->toInt()].insert(args[1]->toString()); return Value::makeBool(true); });
    defFn(set, "has", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeBool(sets[(int)args[0]->toInt()].count(args[1]->toString())); });
    defFn(set, "remove", [](std::vector<ValuePtr> args) -> ValuePtr { sets[(int)args[0]->toInt()].erase(args[1]->toString()); return Value::makeBool(true); });
    defFn(set, "size", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeInt(sets[(int)args[0]->toInt()].size()); });
    defFn(set, "toArray", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto arr = Value::makeArray();
        for (auto& s : sets[(int)args[0]->toInt()]) arr->arrayValue.push_back(Value::makeString(s));
        return arr;
    });
    env->define("set", set);
    
    auto hmap = makeModule();
    defFn(hmap, "create", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeObject(); });
    defFn(hmap, "set", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 3) return Value::makeNull();
        args[0]->objectValue[args[1]->toString()] = args[2]; return args[0];
    });
    defFn(hmap, "get", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        auto it = args[0]->objectValue.find(args[1]->toString());
        return it != args[0]->objectValue.end() ? it->second : Value::makeNull();
    });
    defFn(hmap, "keys", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto arr = Value::makeArray();
        if (args[0]->type == ValueType::OBJECT)
            for (auto& [k, v] : args[0]->objectValue) arr->arrayValue.push_back(Value::makeString(k));
        return arr;
    });
    defFn(hmap, "values", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto arr = Value::makeArray();
        if (args[0]->type == ValueType::OBJECT)
            for (auto& [k, v] : args[0]->objectValue) arr->arrayValue.push_back(v);
        return arr;
    });
    env->define("hashmap", hmap);
    env->define("dict", hmap);
    
    auto graph = makeModule();
    defFn(graph, "create", [](std::vector<ValuePtr>) -> ValuePtr {
        auto g = Value::makeObject();
        g->objectValue["nodes"] = Value::makeArray();
        g->objectValue["edges"] = Value::makeArray();
        return g;
    });
    defFn(graph, "addNode", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        args[0]->objectValue["nodes"]->arrayValue.push_back(args[1]);
        return args[0];
    });
    defFn(graph, "addEdge", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 3) return Value::makeNull();
        auto edge = Value::makeObject();
        edge->objectValue["from"] = args[1];
        edge->objectValue["to"] = args[2];
        if (args.size() > 3) edge->objectValue["weight"] = args[3];
        args[0]->objectValue["edges"]->arrayValue.push_back(edge);
        return args[0];
    });
    env->define("graph", graph);
    
    auto tree = makeModule();
    defFn(tree, "create", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto node = Value::makeObject();
        node->objectValue["value"] = args.empty() ? Value::makeNull() : args[0];
        node->objectValue["children"] = Value::makeArray();
        return node;
    });
    defFn(tree, "addChild", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        args[0]->objectValue["children"]->arrayValue.push_back(args[1]);
        return args[0];
    });
    env->define("tree", tree);

    auto heap = makeModule();
    defFn(heap, "create", [](std::vector<ValuePtr>) -> ValuePtr {
        auto h = Value::makeObject();
        h->objectValue["_items"] = Value::makeArray();
        h->objectValue["type"] = Value::makeString("min-heap");
        return h;
    });
    defFn(heap, "push", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        args[0]->objectValue["_items"]->arrayValue.push_back(args[1]);
        // Sort (simple approach)
        auto& items = args[0]->objectValue["_items"]->arrayValue;
        std::sort(items.begin(), items.end(), [](auto& a, auto& b) { return a->toNumber() < b->toNumber(); });
        return args[0];
    });
    defFn(heap, "pop", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->objectValue["_items"]->arrayValue.empty()) return Value::makeNull();
        auto& items = args[0]->objectValue["_items"]->arrayValue;
        auto val = items.front(); items.erase(items.begin());
        return val;
    });
    env->define("heap", heap);
    env->define("priorityqueue", heap);
}

// ==================== 31-50: String/Text processing modules ====================

// 31. string (extended) — merge into existing string namespace
{
    auto existing = env->get("string");
    auto mod = (existing && existing->type == ValueType::OBJECT) ? existing : makeModule();
    defFn(mod, "capitalize", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        if (!s.empty()) s[0] = (char)std::toupper(s[0]);
        return Value::makeString(s);
    });
    defFn(mod, "camelCase", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString(), result;
        bool next = false;
        for (char c : s) {
            if (c == ' ' || c == '_' || c == '-') { next = true; continue; }
            result += next ? (char)std::toupper(c) : c;
            next = false;
        }
        return Value::makeString(result);
    });
    defFn(mod, "snakeCase", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString(), result;
        for (size_t i = 0; i < s.size(); i++) {
            if (std::isupper(s[i]) && i > 0) result += '_';
            result += (char)std::tolower(s[i]);
        }
        return Value::makeString(result);
    });
    defFn(mod, "kebabCase", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString(), result;
        for (size_t i = 0; i < s.size(); i++) {
            if (std::isupper(s[i]) && i > 0) result += '-';
            result += (char)std::tolower(s[i]);
        }
        return Value::makeString(result);
    });
    defFn(mod, "pad", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        int targetLen = (int)args[1]->toInt();
        char padChar = args.size() > 2 ? args[2]->toString()[0] : ' ';
        while ((int)s.size() < targetLen) s += padChar;
        return Value::makeString(s);
    });
    defFn(mod, "padStart", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        int targetLen = (int)args[1]->toInt();
        char padChar = args.size() > 2 ? args[2]->toString()[0] : ' ';
        while ((int)s.size() < targetLen) s = padChar + s;
        return Value::makeString(s);
    });
    defFn(mod, "repeat", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString(), result;
        int n = (int)args[1]->toInt();
        for (int i = 0; i < n; i++) result += s;
        return Value::makeString(result);
    });
    defFn(mod, "reverse", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        std::reverse(s.begin(), s.end());
        return Value::makeString(s);
    });
    defFn(mod, "truncate", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        int maxLen = (int)args[1]->toInt();
        std::string suffix = args.size() > 2 ? args[2]->toString() : "...";
        if ((int)s.size() > maxLen) s = s.substr(0, maxLen - (int)suffix.size()) + suffix;
        return Value::makeString(s);
    });
    defFn(mod, "count", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString(), sub = args[1]->toString();
        int count = 0; size_t pos = 0;
        while (!sub.empty() && (pos = s.find(sub, pos)) != std::string::npos) { count++; pos += sub.size(); }
        return Value::makeInt(count);
    });
    defFn(mod, "words", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::istringstream iss(args[0]->toString());
        auto arr = Value::makeArray();
        std::string word;
        while (iss >> word) arr->arrayValue.push_back(Value::makeString(word));
        return arr;
    });
    defFn(mod, "lines", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::istringstream iss(args[0]->toString());
        auto arr = Value::makeArray();
        std::string line;
        while (std::getline(iss, line)) arr->arrayValue.push_back(Value::makeString(line));
        return arr;
    });
    defFn(mod, "isNumeric", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        try { std::stod(s); return Value::makeBool(true); }
        catch (...) { return Value::makeBool(false); }
    });
    defFn(mod, "isAlpha", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        return Value::makeBool(std::all_of(s.begin(), s.end(), ::isalpha));
    });
    defFn(mod, "isAlphaNum", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        return Value::makeBool(std::all_of(s.begin(), s.end(), ::isalnum));
    });
    defFn(mod, "template", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return args.empty() ? Value::makeString("") : args[0];
        std::string tmpl = args[0]->toString();
        if (args[1]->type == ValueType::OBJECT) {
            for (auto& [k, v] : args[1]->objectValue) {
                std::string placeholder = "{{" + k + "}}";
                size_t pos = 0;
                const std::string val_ = v->toString();
                while ((pos = tmpl.find(placeholder, pos)) != std::string::npos) {
                    tmpl.replace(pos, placeholder.size(), val_);
                    pos += val_.size();   // never re-scan the inserted text
                }
            }
        }
        return Value::makeString(tmpl);
    });
    env->define("str", mod);
    if (!existing) env->define("string", mod);
    env->define("text", mod);
}

// 32. csv module
{
    auto mod = makeModule();
    defFn(mod, "parse", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeArray();
        std::istringstream iss(args[0]->toString());
        auto result = Value::makeArray();
        std::string line;
        while (std::getline(iss, line)) {
            auto row = Value::makeArray();
            std::istringstream lineStream(line);
            std::string cell;
            while (std::getline(lineStream, cell, ',')) {
                while (!cell.empty() && cell[0] == ' ') cell = cell.substr(1);
                row->arrayValue.push_back(Value::makeString(cell));
            }
            result->arrayValue.push_back(row);
        }
        return result;
    });
    defFn(mod, "stringify", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeString("");
        std::ostringstream out;
        for (auto& row : args[0]->arrayValue) {
            if (row->type == ValueType::ARRAY) {
                for (size_t i = 0; i < row->arrayValue.size(); i++) {
                    if (i > 0) out << ",";
                    out << row->arrayValue[i]->toString();
                }
            }
            out << "\n";
        }
        return Value::makeString(out.str());
    });
    defFn(mod, "readFile", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeArray();
        std::ifstream f(args[0]->toString());
        auto result = Value::makeArray();
        std::string line;
        while (std::getline(f, line)) {
            auto row = Value::makeArray();
            std::istringstream ls(line); std::string cell;
            while (std::getline(ls, cell, ',')) row->arrayValue.push_back(Value::makeString(cell));
            result->arrayValue.push_back(row);
        }
        return result;
    });
    env->define("csv", mod);
}

// ==================== 33-50: More utility modules ====================

// 33. html module
{
    auto mod = makeModule();
    defFn(mod, "escape", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString(), out;
        for (char c : s) {
            switch (c) {
                case '<': out += "&lt;"; break;
                case '>': out += "&gt;"; break;
                case '&': out += "&amp;"; break;
                case '"': out += "&quot;"; break;
                case '\'': out += "&#39;"; break;
                default: out += c;
            }
        }
        return Value::makeString(out);
    });
    defFn(mod, "unescape", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        auto rep = [&s](const std::string& from, const std::string& to) {
            size_t pos = 0;
            while (!from.empty() && (pos = s.find(from, pos)) != std::string::npos) { s.replace(pos, from.size(), to); pos += to.size(); }
        };
        rep("&lt;", "<"); rep("&gt;", ">"); rep("&amp;", "&"); rep("&quot;", "\""); rep("&#39;", "'");
        return Value::makeString(s);
    });
    defFn(mod, "tag", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string tagName = args[0]->toString();
        std::string content = args.size() > 1 ? args[1]->toString() : "";
        std::string attrs = "";
        if (args.size() > 2 && args[2]->type == ValueType::OBJECT) {
            for (auto& [k, v] : args[2]->objectValue) attrs += " " + k + "=\"" + v->toString() + "\"";
        }
        return Value::makeString("<" + tagName + attrs + ">" + content + "</" + tagName + ">");
    });
    defFn(mod, "page", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string title = args.size() > 0 ? args[0]->toString() : "Page";
        std::string body = args.size() > 1 ? args[1]->toString() : "";
        std::string css = args.size() > 2 ? args[2]->toString() : "body{font-family:system-ui;margin:0;padding:20px;}";
        return Value::makeString("<!DOCTYPE html><html><head><meta charset='utf-8'><title>" + title + "</title><style>" + css + "</style></head><body>" + body + "</body></html>");
    });
    defFn(mod, "link", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string href = args[0]->toString(), text = args.size() > 1 ? args[1]->toString() : href;
        return Value::makeString("<a href=\"" + href + "\">" + text + "</a>");
    });
    defFn(mod, "img", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string src = args[0]->toString(), alt = args.size() > 1 ? args[1]->toString() : "";
        return Value::makeString("<img src=\"" + src + "\" alt=\"" + alt + "\">");
    });
    defFn(mod, "list", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeString("");
        std::string result = "<ul>";
        for (auto& item : args[0]->arrayValue) result += "<li>" + item->toString() + "</li>";
        result += "</ul>";
        return Value::makeString(result);
    });
    defFn(mod, "table", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeString("");
        std::string result = "<table border='1' cellpadding='5'>";
        for (auto& row : args[0]->arrayValue) {
            result += "<tr>";
            if (row->type == ValueType::ARRAY)
                for (auto& cell : row->arrayValue) result += "<td>" + cell->toString() + "</td>";
            else result += "<td>" + row->toString() + "</td>";
            result += "</tr>";
        }
        result += "</table>";
        return Value::makeString(result);
    });
    defFn(mod, "form", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string action = args.size() > 0 ? args[0]->toString() : "#";
        std::string method = args.size() > 1 ? args[1]->toString() : "POST";
        std::string content = args.size() > 2 ? args[2]->toString() : "";
        return Value::makeString("<form action=\"" + action + "\" method=\"" + method + "\">" + content + "</form>");
    });
    defFn(mod, "input", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string type = args.size() > 0 ? args[0]->toString() : "text";
        std::string name = args.size() > 1 ? args[1]->toString() : "";
        std::string placeholder = args.size() > 2 ? args[2]->toString() : "";
        return Value::makeString("<input type=\"" + type + "\" name=\"" + name + "\" placeholder=\"" + placeholder + "\">");
    });
    defFn(mod, "script", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeString("<script>" + (args.empty() ? "" : args[0]->toString()) + "</script>");
    });
    defFn(mod, "style", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeString("<style>" + (args.empty() ? "" : args[0]->toString()) + "</style>");
    });
    env->define("html", mod);
}

// 34. template module
{
    auto mod = makeModule();
    defFn(mod, "render", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return args.empty() ? Value::makeString("") : args[0];
        std::string tmpl = args[0]->toString();
        if (args[1]->type == ValueType::OBJECT) {
            for (auto& [k, v] : args[1]->objectValue) {
                std::string ph = "{{" + k + "}}";
                size_t pos = 0;
                const std::string val_ = v->toString();
                while ((pos = tmpl.find(ph, pos)) != std::string::npos) {
                    tmpl.replace(pos, ph.size(), val_);
                    pos += val_.size();   // never re-scan the inserted text
                }
            }
        }
        return Value::makeString(tmpl);
    });
    defFn(mod, "renderFile", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeString("");
        std::ifstream f(args[0]->toString());
        if (!f) return Value::makeString("");
        std::string tmpl((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        if (args[1]->type == ValueType::OBJECT) {
            for (auto& [k, v] : args[1]->objectValue) {
                std::string ph = "{{" + k + "}}";
                size_t pos = 0;
                const std::string val_ = v->toString();
                while ((pos = tmpl.find(ph, pos)) != std::string::npos) {
                    tmpl.replace(pos, ph.size(), val_);
                    pos += val_.size();   // never re-scan the inserted text
                }
            }
        }
        return Value::makeString(tmpl);
    });
    env->define("template", mod);
    env->define("tmpl", mod);
}

// 35. validate module
{
    auto mod = makeModule();
    defFn(mod, "email", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        return Value::makeBool(s.find('@') != std::string::npos && s.find('.', s.find('@')) != std::string::npos);
    });
    defFn(mod, "url", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        return Value::makeBool(s.find("://") != std::string::npos);
    });
    defFn(mod, "ip", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        int dots = 0; for (char c : s) if (c == '.') dots++;
        return Value::makeBool(dots == 3);
    });
    defFn(mod, "number", [](std::vector<ValuePtr> args) -> ValuePtr {
        try { std::stod(args[0]->toString()); return Value::makeBool(true); }
        catch (...) { return Value::makeBool(false); }
    });
    defFn(mod, "notEmpty", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeBool(!args[0]->toString().empty());
    });
    defFn(mod, "minLength", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeBool((int)args[0]->toString().size() >= (int)args[1]->toInt());
    });
    defFn(mod, "maxLength", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeBool((int)args[0]->toString().size() <= (int)args[1]->toInt());
    });
    defFn(mod, "range", [](std::vector<ValuePtr> args) -> ValuePtr {
        double v = args[0]->toNumber();
        return Value::makeBool(v >= args[1]->toNumber() && v <= args[2]->toNumber());
    });
    defFn(mod, "pattern", [](std::vector<ValuePtr> args) -> ValuePtr {
        try {
            std::regex re(args[1]->toString());
            return Value::makeBool(std::regex_match(args[0]->toString(), re));
        } catch (...) { return Value::makeBool(false); }
    });
    env->define("validate", mod);
    env->define("validator", mod);
}

// 36. cache module
{
    auto mod = makeModule();
    static std::unordered_map<std::string, std::pair<ValuePtr, std::chrono::steady_clock::time_point>> cacheStore;
    defFn(mod, "set", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        int ttlMs = args.size() > 2 ? (int)args[2]->toInt() : 0;
        auto expiry = ttlMs > 0 ? std::chrono::steady_clock::now() + std::chrono::milliseconds(ttlMs)
                                : (std::chrono::steady_clock::time_point::max)();
        cacheStore[args[0]->toString()] = {args[1], expiry};
        return Value::makeBool(true);
    });
    defFn(mod, "get", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        auto it = cacheStore.find(args[0]->toString());
        if (it == cacheStore.end()) return Value::makeNull();
        if (std::chrono::steady_clock::now() > it->second.second) { cacheStore.erase(it); return Value::makeNull(); }
        return it->second.first;
    });
    defFn(mod, "has", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(false);
        auto it = cacheStore.find(args[0]->toString());
        if (it == cacheStore.end()) return Value::makeBool(false);
        if (std::chrono::steady_clock::now() > it->second.second) { cacheStore.erase(it); return Value::makeBool(false); }
        return Value::makeBool(true);
    });
    defFn(mod, "remove", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(false);
        cacheStore.erase(args[0]->toString());
        return Value::makeBool(true);
    });
    defFn(mod, "clear", [](std::vector<ValuePtr>) -> ValuePtr { cacheStore.clear(); return Value::makeBool(true); });
    defFn(mod, "size", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeInt(cacheStore.size()); });
    env->define("cache", mod);
}

// 37-50: env, clipboard, compress, diff, scheduler, semver, mime, hash, encoding, router, middleware, cors, session, jwt
{
    // 37. clipboard
    auto clip = makeModule();
    defFn(clip, "copy", [](std::vector<ValuePtr> args) -> ValuePtr {
#ifdef _WIN32
        std::string cmd = "echo " + args[0]->toString() + " | clip";
        return Value::makeBool(std::system(cmd.c_str()) == 0);
#else
        return Value::makeBool(false);
#endif
    });
    defFn(clip, "paste", [](std::vector<ValuePtr>) -> ValuePtr {
#ifdef _WIN32
        std::string cmd = "powershell -NoProfile -Command \"Get-Clipboard\"";
        std::array<char, 4096> buf; std::string result;
        auto pipe = _popen(cmd.c_str(), "r");
        if (pipe) { while (fgets(buf.data(), buf.size(), pipe)) result += buf.data(); _pclose(pipe); }
        while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
        return Value::makeString(result);
#else
        return Value::makeString("");
#endif
    });
    env->define("clipboard", clip);
    
    // 38. semver
    auto semver = makeModule();
    defFn(semver, "parse", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string v = args[0]->toString();
        auto obj = Value::makeObject();
        size_t dot1 = v.find('.'), dot2 = v.find('.', dot1 + 1);
        if (v[0] == 'v') v = v.substr(1);
        obj->objectValue["major"] = Value::makeInt(dot1 != std::string::npos ? std::stoi(v.substr(0, dot1)) : 0);
        obj->objectValue["minor"] = Value::makeInt(dot1 != std::string::npos && dot2 != std::string::npos ? std::stoi(v.substr(dot1 + 1, dot2 - dot1 - 1)) : 0);
        obj->objectValue["patch"] = Value::makeInt(dot2 != std::string::npos ? std::stoi(v.substr(dot2 + 1)) : 0);
        return obj;
    });
    defFn(semver, "compare", [](std::vector<ValuePtr> args) -> ValuePtr {
        // Returns -1, 0, or 1
        return Value::makeInt(args[0]->toString() < args[1]->toString() ? -1 : args[0]->toString() > args[1]->toString() ? 1 : 0);
    });
    env->define("semver", semver);
    
    // 39. mime
    auto mime = makeModule();
    defFn(mime, "lookup", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string ext = args[0]->toString();
        if (ext[0] == '.') ext = ext.substr(1);
        static std::unordered_map<std::string, std::string> types = {
            {"html", "text/html"}, {"htm", "text/html"}, {"css", "text/css"}, {"js", "application/javascript"},
            {"json", "application/json"}, {"xml", "application/xml"}, {"txt", "text/plain"},
            {"png", "image/png"}, {"jpg", "image/jpeg"}, {"jpeg", "image/jpeg"}, {"gif", "image/gif"},
            {"svg", "image/svg+xml"}, {"ico", "image/x-icon"}, {"webp", "image/webp"},
            {"pdf", "application/pdf"}, {"zip", "application/zip"}, {"mp3", "audio/mpeg"},
            {"mp4", "video/mp4"}, {"woff", "font/woff"}, {"woff2", "font/woff2"},
            {"csv", "text/csv"}, {"md", "text/markdown"}, {"vs", "text/x-versscript"},
        };
        auto it = types.find(ext);
        return Value::makeString(it != types.end() ? it->second : "application/octet-stream");
    });
    env->define("mime", mime);
    
    // 40. hash (extended beyond crypto)
    auto hash = makeModule();
    defFn(hash, "djb2", [](std::vector<ValuePtr> args) -> ValuePtr {
        unsigned long hash = 5381;
        for (char c : args[0]->toString()) hash = ((hash << 5) + hash) + c;
        return Value::makeInt(hash);
    });
    defFn(hash, "fnv1a", [](std::vector<ValuePtr> args) -> ValuePtr {
        uint64_t hash = 14695981039346656037ULL;
        for (char c : args[0]->toString()) { hash ^= (uint64_t)c; hash *= 1099511628211ULL; }
        return Value::makeInt(hash);
    });
    defFn(hash, "crc32", [](std::vector<ValuePtr> args) -> ValuePtr {
        uint32_t crc = 0xFFFFFFFF;
        for (unsigned char c : args[0]->toString()) {
            crc ^= c;
            for (int i = 0; i < 8; i++) crc = (crc >> 1) ^ (0xEDB88320 & -(crc & 1));
        }
        std::ostringstream out;
        out << std::hex << std::setw(8) << std::setfill('0') << (crc ^ 0xFFFFFFFF);
        return Value::makeString(out.str());
    });
    env->define("hash", hash);
    
    // 41. encoding
    auto enc = makeModule();
    defFn(enc, "utf8encode", [](std::vector<ValuePtr> args) -> ValuePtr { return args[0]; }); // Already UTF-8
    defFn(enc, "utf8decode", [](std::vector<ValuePtr> args) -> ValuePtr { return args[0]; });
    defFn(enc, "rot13", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString(), result;
        for (char c : s) {
            if (c >= 'a' && c <= 'z') result += (char)('a' + (c - 'a' + 13) % 26);
            else if (c >= 'A' && c <= 'Z') result += (char)('A' + (c - 'A' + 13) % 26);
            else result += c;
        }
        return Value::makeString(result);
    });
    defFn(enc, "xor", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return args[0];
        std::string s = args[0]->toString(), key = args[1]->toString(), result;
        for (size_t i = 0; i < s.size(); i++) result += (char)(s[i] ^ key[i % key.size()]);
        return Value::makeString(result);
    });
    env->define("encoding", enc);
    
    // 42. router module (for web servers)
    auto router = makeModule();
    defFn(router, "create", [](std::vector<ValuePtr>) -> ValuePtr {
        auto r = Value::makeObject();
        r->objectValue["routes"] = Value::makeArray();
        return r;
    });
    defFn(router, "get", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 3) return Value::makeNull();
        auto route = Value::makeObject();
        route->objectValue["method"] = Value::makeString("GET");
        route->objectValue["path"] = args[1];
        route->objectValue["handler"] = args[2];
        args[0]->objectValue["routes"]->arrayValue.push_back(route);
        return args[0];
    });
    defFn(router, "post", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 3) return Value::makeNull();
        auto route = Value::makeObject();
        route->objectValue["method"] = Value::makeString("POST");
        route->objectValue["path"] = args[1];
        route->objectValue["handler"] = args[2];
        args[0]->objectValue["routes"]->arrayValue.push_back(route);
        return args[0];
    });
    env->define("router", router);
    
    // 43. middleware
    auto mw = makeModule();
    defFn(mw, "create", [](std::vector<ValuePtr>) -> ValuePtr {
        auto chain = Value::makeObject();
        chain->objectValue["handlers"] = Value::makeArray();
        return chain;
    });
    defFn(mw, "use", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        args[0]->objectValue["handlers"]->arrayValue.push_back(args[1]);
        return args[0];
    });
    env->define("middleware", mw);
    
    // 44. cors
    auto cors = makeModule();
    defFn(cors, "headers", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto headers = Value::makeObject();
        std::string origin = args.size() > 0 ? args[0]->toString() : "*";
        headers->objectValue["Access-Control-Allow-Origin"] = Value::makeString(origin);
        headers->objectValue["Access-Control-Allow-Methods"] = Value::makeString("GET, POST, PUT, DELETE, OPTIONS");
        headers->objectValue["Access-Control-Allow-Headers"] = Value::makeString("Content-Type, Authorization");
        return headers;
    });
    env->define("cors", cors);
    
    // 45. session
    auto session = makeModule();
    static std::unordered_map<std::string, std::unordered_map<std::string, ValuePtr>> sessions;
    defFn(session, "create", [](std::vector<ValuePtr>) -> ValuePtr {
        std::random_device rd; std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, 15);
        std::string id; const char* hex = "0123456789abcdef";
        for (int i = 0; i < 32; i++) id += hex[dis(gen)];
        sessions[id] = {};
        return Value::makeString(id);
    });
    defFn(session, "set", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 3) return Value::makeBool(false);
        sessions[args[0]->toString()][args[1]->toString()] = args[2];
        return Value::makeBool(true);
    });
    defFn(session, "get", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        auto it = sessions.find(args[0]->toString());
        if (it == sessions.end()) return Value::makeNull();
        auto vit = it->second.find(args[1]->toString());
        return vit != it->second.end() ? vit->second : Value::makeNull();
    });
    defFn(session, "destroy", [](std::vector<ValuePtr> args) -> ValuePtr {
        sessions.erase(args[0]->toString());
        return Value::makeBool(true);
    });
    env->define("session", session);
    
    // 46. jwt (simplified)
    auto jwt = makeModule();
    defFn(jwt, "encode", [](std::vector<ValuePtr> args) -> ValuePtr {
        // Simplified: base64(header).base64(payload).signature
        std::string payload = args.size() > 0 ? args[0]->toString() : "{}";
        std::string secret = args.size() > 1 ? args[1]->toString() : "secret";
        // Simple base64-like encoding
        std::string header = "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9"; // static header
        // Simple encode payload
        std::string b64chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
        std::string encoded;
        int val = 0, valb = -6;
        for (unsigned char c : payload) {
            val = (val << 8) + c; valb += 8;
            while (valb >= 0) { encoded += b64chars[(val >> valb) & 0x3F]; valb -= 6; }
        }
        if (valb > -6) encoded += b64chars[((val << 8) >> (valb + 8)) & 0x3F];
        // Simple signature
        unsigned long hash = 5381;
        for (char c : encoded + secret) hash = ((hash << 5) + hash) + c;
        std::ostringstream sig;
        sig << std::hex << hash;
        return Value::makeString(header + "." + encoded + "." + sig.str());
    });
    defFn(jwt, "decode", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string token = args[0]->toString();
        auto dot1 = token.find('.');
        auto dot2 = token.find('.', dot1 + 1);
        if (dot1 == std::string::npos || dot2 == std::string::npos) return Value::makeNull();
        std::string payload = token.substr(dot1 + 1, dot2 - dot1 - 1);
        // Basic base64url decode
        std::string b64chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
        std::vector<int> T(256, -1);
        for (int i = 0; i < 64; i++) T[(unsigned char)b64chars[i]] = i;
        std::string decoded;
        int val2 = 0, valb2 = -8;
        for (unsigned char c : payload) {
            if (T[c] == -1) break;
            val2 = (val2 << 6) + T[c]; valb2 += 6;
            if (valb2 >= 0) { decoded += char((val2 >> valb2) & 0xFF); valb2 -= 8; }
        }
        return Value::makeString(decoded);
    });
    env->define("jwt", jwt);
    
    // 47. diff
    auto diff = makeModule();
    defFn(diff, "lines", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeArray();
        std::istringstream is1(args[0]->toString()), is2(args[1]->toString());
        std::vector<std::string> l1, l2;
        std::string line;
        while (std::getline(is1, line)) l1.push_back(line);
        while (std::getline(is2, line)) l2.push_back(line);
        auto result = Value::makeArray();
        size_t maxLines = std::max(l1.size(), l2.size());
        for (size_t i = 0; i < maxLines; i++) {
            if (i >= l1.size()) {
                auto d = Value::makeObject();
                d->objectValue["type"] = Value::makeString("added");
                d->objectValue["line"] = Value::makeInt(i + 1);
                d->objectValue["content"] = Value::makeString(l2[i]);
                result->arrayValue.push_back(d);
            } else if (i >= l2.size()) {
                auto d = Value::makeObject();
                d->objectValue["type"] = Value::makeString("removed");
                d->objectValue["line"] = Value::makeInt(i + 1);
                d->objectValue["content"] = Value::makeString(l1[i]);
                result->arrayValue.push_back(d);
            } else if (l1[i] != l2[i]) {
                auto d = Value::makeObject();
                d->objectValue["type"] = Value::makeString("changed");
                d->objectValue["line"] = Value::makeInt(i + 1);
                d->objectValue["old"] = Value::makeString(l1[i]);
                d->objectValue["new"] = Value::makeString(l2[i]);
                result->arrayValue.push_back(d);
            }
        }
        return result;
    });
    env->define("diff", diff);
    
    // 48. scheduler
    auto sched = makeModule();
    defFn(sched, "after", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        int ms = (int)args[0]->toInt();
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        return args[1]; // Return the callback (caller should invoke it)
    });
    defFn(sched, "interval", [](std::vector<ValuePtr> args) -> ValuePtr {
        // Returns config object (actual interval requires runtime support)
        auto obj = Value::makeObject();
        obj->objectValue["delay"] = args.size() > 0 ? args[0] : Value::makeInt(1000);
        obj->objectValue["callback"] = args.size() > 1 ? args[1] : Value::makeNull();
        obj->objectValue["active"] = Value::makeBool(true);
        return obj;
    });
    env->define("scheduler", sched);
    env->define("timer", sched);
    
    // 49. Iterator/functional module
    auto iter = makeModule();
    defFn(iter, "range", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto arr = Value::makeArray();
        int start = 0, end = 0, step = 1;
        if (args.size() == 1) { end = (int)args[0]->toInt(); }
        else if (args.size() >= 2) { start = (int)args[0]->toInt(); end = (int)args[1]->toInt(); }
        if (args.size() >= 3) step = (int)args[2]->toInt();
        if (step == 0) step = 1;
        if (step > 0) for (int i = start; i < end; i += step) arr->arrayValue.push_back(Value::makeInt(i));
        else for (int i = start; i > end; i += step) arr->arrayValue.push_back(Value::makeInt(i));
        return arr;
    });
    defFn(iter, "zip", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeArray();
        auto result = Value::makeArray();
        size_t len = std::min(args[0]->arrayValue.size(), args[1]->arrayValue.size());
        for (size_t i = 0; i < len; i++) {
            auto pair = Value::makeArray();
            pair->arrayValue.push_back(args[0]->arrayValue[i]);
            pair->arrayValue.push_back(args[1]->arrayValue[i]);
            result->arrayValue.push_back(pair);
        }
        return result;
    });
    defFn(iter, "enumerate", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeArray();
        auto result = Value::makeArray();
        for (size_t i = 0; i < args[0]->arrayValue.size(); i++) {
            auto pair = Value::makeArray();
            pair->arrayValue.push_back(Value::makeInt(i));
            pair->arrayValue.push_back(args[0]->arrayValue[i]);
            result->arrayValue.push_back(pair);
        }
        return result;
    });
    defFn(iter, "flatten", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeArray();
        auto result = Value::makeArray();
        std::function<void(ValuePtr)> flat = [&](ValuePtr v) {
            if (v->type == ValueType::ARRAY) for (auto& item : v->arrayValue) flat(item);
            else result->arrayValue.push_back(v);
        };
        flat(args[0]);
        return result;
    });
    defFn(iter, "chunk", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2 || args[0]->type != ValueType::ARRAY) return Value::makeArray();
        int size = (int)args[1]->toInt();
        auto result = Value::makeArray();
        auto& items = args[0]->arrayValue;
        for (size_t i = 0; i < items.size(); i += size) {
            auto chunk = Value::makeArray();
            for (size_t j = i; j < std::min(i + (size_t)size, items.size()); j++)
                chunk->arrayValue.push_back(items[j]);
            result->arrayValue.push_back(chunk);
        }
        return result;
    });
    defFn(iter, "unique", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeArray();
        auto result = Value::makeArray();
        std::set<std::string> seen;
        for (auto& v : args[0]->arrayValue) {
            if (seen.insert(v->toString()).second) result->arrayValue.push_back(v);
        }
        return result;
    });
    defFn(iter, "groupBy", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2 || args[0]->type != ValueType::ARRAY) return Value::makeObject();
        std::string key = args[1]->toString();
        auto result = Value::makeObject();
        for (auto& item : args[0]->arrayValue) {
            if (item->type == ValueType::OBJECT && item->objectValue.count(key)) {
                std::string groupKey = item->objectValue[key]->toString();
                if (!result->objectValue.count(groupKey)) result->objectValue[groupKey] = Value::makeArray();
                result->objectValue[groupKey]->arrayValue.push_back(item);
            }
        }
        return result;
    });
    defFn(iter, "sortBy", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2 || args[0]->type != ValueType::ARRAY) return args.empty() ? Value::makeArray() : args[0];
        std::string key = args[1]->toString();
        auto result = Value::makeArray();
        result->arrayValue = args[0]->arrayValue;
        std::sort(result->arrayValue.begin(), result->arrayValue.end(), [&key](auto& a, auto& b) {
            if (a->type == ValueType::OBJECT && b->type == ValueType::OBJECT)
                return a->objectValue[key]->toString() < b->objectValue[key]->toString();
            return a->toString() < b->toString();
        });
        return result;
    });
    env->define("iter", iter);
    env->define("collections", iter);
    env->define("functional", iter);
    env->define("linq", iter);
}

// ==================== 50-100: Domain-specific modules ====================

// 50. image module
{
    auto mod = makeModule();
    defFn(mod, "create", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto img = Value::makeObject();
        img->objectValue["width"] = args.size() > 0 ? args[0] : Value::makeInt(100);
        img->objectValue["height"] = args.size() > 1 ? args[1] : Value::makeInt(100);
        img->objectValue["format"] = Value::makeString("png");
        return img;
    });
    defFn(mod, "info", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto info = Value::makeObject();
        if (args.empty()) return info;
        std::string path = args[0]->toString();
        info->objectValue["path"] = Value::makeString(path);
        info->objectValue["ext"] = Value::makeString(std::filesystem::path(path).extension().string());
        try { info->objectValue["size"] = Value::makeInt(std::filesystem::file_size(path)); }
        catch (...) { info->objectValue["size"] = Value::makeInt(0); }
        return info;
    });
    env->define("image", mod);
    env->define("img", mod);
}

// 51. audio module
{
    auto mod = makeModule();
    defFn(mod, "play", [](std::vector<ValuePtr> args) -> ValuePtr {
#ifdef _WIN32
        std::string cmd = "powershell -NoProfile -Command \"(New-Object Media.SoundPlayer '" + args[0]->toString() + "').PlaySync()\"";
        std::system(cmd.c_str());
#endif
        return Value::makeBool(true);
    });
    defFn(mod, "beep", [](std::vector<ValuePtr> args) -> ValuePtr {
#ifdef _WIN32
        int freq = args.size() > 0 ? (int)args[0]->toInt() : 800;
        int dur = args.size() > 1 ? (int)args[1]->toInt() : 200;
        Beep(freq, dur);
#endif
        return Value::makeBool(true);
    });
    env->define("audio", mod);
    env->define("sound", mod);
}

// 52. notification module
{
    auto mod = makeModule();
    defFn(mod, "show", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string title = args.size() > 0 ? args[0]->toString() : "Notification";
        std::string msg = args.size() > 1 ? args[1]->toString() : "";
#ifdef _WIN32
        std::string cmd = "powershell -NoProfile -Command \"[System.Reflection.Assembly]::LoadWithPartialName('System.Windows.Forms') | Out-Null;"
            "$n = New-Object System.Windows.Forms.NotifyIcon; $n.Icon = [System.Drawing.SystemIcons]::Information;"
            "$n.BalloonTipTitle = '" + title + "'; $n.BalloonTipText = '" + msg + "';"
            "$n.Visible = $true; $n.ShowBalloonTip(3000); Start-Sleep -Seconds 3; $n.Dispose()\"";
        std::system(cmd.c_str());
#endif
        return Value::makeBool(true);
    });
    defFn(mod, "toast", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeBool(true); // Same as show
    });
    env->define("notification", mod);
    env->define("notify", mod);
}

// 53-70: More modules with aliases grouped
{
    // 53. compress — VersCompress: custom lossless compression (LZ77 + Huffman + RLE hybrid)
    auto compress = makeModule();

    // ---- Internal compression engine (static lambdas) ----
    // Huffman tree node
    struct HuffNode {
        uint8_t byte;
        uint32_t freq;
        HuffNode *left, *right;
        HuffNode(uint8_t b, uint32_t f) : byte(b), freq(f), left(nullptr), right(nullptr) {}
        HuffNode(HuffNode* l, HuffNode* r) : byte(0), freq(l->freq + r->freq), left(l), right(r) {}
    };

    // Encode bits as bytes
    struct BitWriter {
        std::vector<uint8_t> data;
        uint8_t current = 0;
        int bitPos = 0;
        void writeBit(bool b) {
            if (b) current |= (1 << (7 - bitPos));
            bitPos++;
            if (bitPos == 8) { data.push_back(current); current = 0; bitPos = 0; }
        }
        void writeBits(uint32_t val, int count) {
            for (int i = count - 1; i >= 0; i--) writeBit((val >> i) & 1);
        }
        void flush() { if (bitPos > 0) data.push_back(current); }
    };

    struct BitReader {
        const uint8_t* data;
        size_t size;
        size_t bytePos = 0;
        int bitPos = 0;
        BitReader(const uint8_t* d, size_t s) : data(d), size(s) {}
        bool readBit() {
            if (bytePos >= size) return false;
            bool b = (data[bytePos] >> (7 - bitPos)) & 1;
            bitPos++;
            if (bitPos == 8) { bitPos = 0; bytePos++; }
            return b;
        }
        uint32_t readBits(int count) {
            uint32_t val = 0;
            for (int i = 0; i < count; i++) val = (val << 1) | (readBit() ? 1 : 0);
            return val;
        }
        bool atEnd() const { return bytePos >= size; }
    };

    // VersCompress format:
    // [4 bytes magic: "VCMP"] [1 byte version] [1 byte method]
    // [4 bytes original size] [4 bytes compressed size] [4 bytes checksum]
    // [compressed data...]

    // compress.deflate(data) — compress string using VersCompress
    defFn(compress, "deflate", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) throw std::runtime_error("compress.deflate(data) requires a string");
        std::string input = args[0]->toString();
        if (input.empty()) return Value::makeString("");

        const uint8_t* src = reinterpret_cast<const uint8_t*>(input.data());
        size_t srcLen = input.size();

        // Phase 1: LZ77 encoding with 32KB sliding window
        struct LZ77Token { bool isLiteral; uint8_t literal; uint16_t offset; uint16_t length; };
        std::vector<LZ77Token> tokens;
        const size_t WINDOW = 32768;
        const size_t MAX_MATCH = 258;
        const size_t MIN_MATCH = 3;

        // Hash table for fast match finding (3-byte hash)
        std::unordered_map<uint32_t, std::vector<size_t>> hashTable;
        auto hash3 = [](const uint8_t* p) -> uint32_t {
            return (uint32_t(p[0]) << 16) | (uint32_t(p[1]) << 8) | p[2];
        };

        size_t pos = 0;
        while (pos < srcLen) {
            size_t bestLen = 0, bestOff = 0;

            if (pos + MIN_MATCH <= srcLen) {
                uint32_t h = hash3(src + pos);
                auto it = hashTable.find(h);
                if (it != hashTable.end()) {
                    for (auto rit = it->second.rbegin(); rit != it->second.rend(); ++rit) {
                        size_t mpos = *rit;
                        if (pos - mpos > WINDOW) break;
                        size_t len = 0;
                        while (len < MAX_MATCH && pos + len < srcLen && src[mpos + len] == src[pos + len]) len++;
                        if (len > bestLen) { bestLen = len; bestOff = pos - mpos; }
                        if (bestLen >= MAX_MATCH) break;
                    }
                }
                hashTable[h].push_back(pos);
                // Limit hash chain length
                if (hashTable[h].size() > 64) {
                    hashTable[h].erase(hashTable[h].begin(), hashTable[h].begin() + 32);
                }
            }

            if (bestLen >= MIN_MATCH) {
                tokens.push_back({false, 0, (uint16_t)bestOff, (uint16_t)bestLen});
                // Update hash table for skipped positions
                for (size_t i = 1; i < bestLen && pos + i + MIN_MATCH <= srcLen; i++) {
                    uint32_t h = hash3(src + pos + i);
                    hashTable[h].push_back(pos + i);
                    if (hashTable[h].size() > 64) {
                        hashTable[h].erase(hashTable[h].begin(), hashTable[h].begin() + 32);
                    }
                }
                pos += bestLen;
            } else {
                tokens.push_back({true, src[pos], 0, 0});
                pos++;
            }
        }

        // Phase 2: RLE on literal runs
        std::vector<uint8_t> intermediate;
        // Token stream: 0x00 = literal byte follows, 0x01 = match (offset:16, length:16), 0x02 = RLE (byte, count:16)
        for (size_t i = 0; i < tokens.size(); i++) {
            if (tokens[i].isLiteral) {
                // Check for RLE run
                size_t runLen = 1;
                while (i + runLen < tokens.size() && tokens[i + runLen].isLiteral &&
                       tokens[i + runLen].literal == tokens[i].literal && runLen < 65535) {
                    runLen++;
                }
                if (runLen >= 4) {
                    intermediate.push_back(0x02);
                    intermediate.push_back(tokens[i].literal);
                    intermediate.push_back((runLen >> 8) & 0xFF);
                    intermediate.push_back(runLen & 0xFF);
                    i += runLen - 1;
                } else {
                    for (size_t j = 0; j < runLen; j++) {
                        intermediate.push_back(0x00);
                        intermediate.push_back(tokens[i + j].literal);
                    }
                    i += runLen - 1;
                }
            } else {
                intermediate.push_back(0x01);
                intermediate.push_back((tokens[i].offset >> 8) & 0xFF);
                intermediate.push_back(tokens[i].offset & 0xFF);
                intermediate.push_back((tokens[i].length >> 8) & 0xFF);
                intermediate.push_back(tokens[i].length & 0xFF);
            }
        }

        // Phase 3: Huffman coding on intermediate stream
        uint32_t freq[256] = {};
        for (uint8_t b : intermediate) freq[b]++;

        // Build Huffman tree
        struct HN { uint32_t freq; int id; bool operator>(const HN& o) const { return freq > o.freq; } };
        std::priority_queue<HN, std::vector<HN>, std::greater<HN>> pq;
        for (int i = 0; i < 256; i++) {
            if (freq[i] > 0) pq.push({freq[i], i});
        }

        // Store Huffman codes
        std::string codes[256];
        if (pq.size() == 1) {
            codes[pq.top().id] = "0";
        } else {
            // Build tree using array-based approach
            struct TreeNode { uint32_t freq; int left, right, parent; uint8_t byte; bool isLeaf; };
            std::vector<TreeNode> tree;
            std::priority_queue<std::pair<uint32_t,int>, std::vector<std::pair<uint32_t,int>>,
                std::greater<std::pair<uint32_t,int>>> tpq;
            for (int i = 0; i < 256; i++) {
                if (freq[i] > 0) {
                    int idx = (int)tree.size();
                    tree.push_back({freq[i], -1, -1, -1, (uint8_t)i, true});
                    tpq.push({freq[i], idx});
                }
            }
            while (tpq.size() > 1) {
                auto [f1, i1] = tpq.top(); tpq.pop();
                auto [f2, i2] = tpq.top(); tpq.pop();
                int idx = (int)tree.size();
                tree.push_back({f1 + f2, i1, i2, -1, 0, false});
                tree[i1].parent = idx;
                tree[i2].parent = idx;
                tpq.push({f1 + f2, idx});
            }
            // Extract codes by walking from leaves to root
            for (int i = 0; i < (int)tree.size(); i++) {
                if (!tree[i].isLeaf) continue;
                std::string code;
                int cur = i;
                while (tree[cur].parent != -1) {
                    int p = tree[cur].parent;
                    code = (tree[p].left == cur ? "0" : "1") + code;
                    cur = p;
                }
                codes[tree[i].byte] = code;
            }
        }

        // Write compressed output
        BitWriter bw;
        for (uint8_t b : intermediate) {
            for (char c : codes[b]) bw.writeBit(c == '1');
        }
        bw.flush();

        // Build header + code table + compressed data
        std::vector<uint8_t> output;
        // Magic: VCMP
        output.push_back('V'); output.push_back('C'); output.push_back('M'); output.push_back('P');
        // Version
        output.push_back(1);
        // Method (1 = LZ77+RLE+Huffman)
        output.push_back(1);
        // Original size (4 bytes, big-endian)
        output.push_back((srcLen >> 24) & 0xFF);
        output.push_back((srcLen >> 16) & 0xFF);
        output.push_back((srcLen >> 8) & 0xFF);
        output.push_back(srcLen & 0xFF);
        // Compressed huffman data size (4 bytes)
        uint32_t huffSize = (uint32_t)bw.data.size();
        output.push_back((huffSize >> 24) & 0xFF);
        output.push_back((huffSize >> 16) & 0xFF);
        output.push_back((huffSize >> 8) & 0xFF);
        output.push_back(huffSize & 0xFF);
        // Intermediate stream size (4 bytes) — needed for decoding bit count
        uint32_t intSize = (uint32_t)intermediate.size();
        output.push_back((intSize >> 24) & 0xFF);
        output.push_back((intSize >> 16) & 0xFF);
        output.push_back((intSize >> 8) & 0xFF);
        output.push_back(intSize & 0xFF);
        // Checksum (simple FNV-1a hash of original data)
        uint32_t hash = 2166136261u;
        for (size_t i = 0; i < srcLen; i++) { hash ^= src[i]; hash *= 16777619u; }
        output.push_back((hash >> 24) & 0xFF);
        output.push_back((hash >> 16) & 0xFF);
        output.push_back((hash >> 8) & 0xFF);
        output.push_back(hash & 0xFF);
        // Huffman code table: [num_entries:16] then for each: [byte:8] [code_len:8] [code bits padded to bytes]
        uint16_t numCodes = 0;
        for (int i = 0; i < 256; i++) if (!codes[i].empty()) numCodes++;
        output.push_back((numCodes >> 8) & 0xFF);
        output.push_back(numCodes & 0xFF);
        for (int i = 0; i < 256; i++) {
            if (codes[i].empty()) continue;
            output.push_back((uint8_t)i);
            output.push_back((uint8_t)codes[i].size());
            // Pack code bits
            BitWriter cbw;
            for (char c : codes[i]) cbw.writeBit(c == '1');
            cbw.flush();
            output.push_back((uint8_t)cbw.data.size());
            for (uint8_t b : cbw.data) output.push_back(b);
        }
        // Compressed data
        for (uint8_t b : bw.data) output.push_back(b);

        // Return as string (binary-safe in Versscript)
        return Value::makeString(std::string(output.begin(), output.end()));
    });

    // compress.inflate(data) — decompress VersCompress data
    defFn(compress, "inflate", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) throw std::runtime_error("compress.inflate(data) requires compressed data");
        std::string input = args[0]->toString();
        if (input.empty()) return Value::makeString("");
        if (input.size() < 22) throw std::runtime_error("compress.inflate: invalid data (too short)");

        const uint8_t* d = reinterpret_cast<const uint8_t*>(input.data());
        size_t dLen = input.size();

        // Verify magic
        if (d[0] != 'V' || d[1] != 'C' || d[2] != 'M' || d[3] != 'P')
            throw std::runtime_error("compress.inflate: not VersCompress format (bad magic)");
        if (d[4] != 1) throw std::runtime_error("compress.inflate: unsupported version");

        // Read header
        uint32_t origSize = (d[6] << 24) | (d[7] << 16) | (d[8] << 8) | d[9];
        // uint32_t huffDataSize = (d[10] << 24) | (d[11] << 16) | (d[12] << 8) | d[13]; // available if needed
        uint32_t intStreamSize = (d[14] << 24) | (d[15] << 16) | (d[16] << 8) | d[17];
        uint32_t storedHash = (d[18] << 24) | (d[19] << 16) | (d[20] << 8) | d[21];

        // Read Huffman code table
        size_t pos = 22;
        if (pos + 2 > dLen) throw std::runtime_error("compress.inflate: truncated code table header");
        uint16_t numCodes = (d[pos] << 8) | d[pos + 1]; pos += 2;

        // Build decode tree
        struct DecNode { int left, right; uint8_t byte; bool isLeaf; };
        std::vector<DecNode> dtree;
        dtree.push_back({-1, -1, 0, false}); // root

        for (int ci = 0; ci < numCodes; ci++) {
            if (pos + 3 > dLen) throw std::runtime_error("compress.inflate: truncated code table");
            uint8_t byte = d[pos++];
            uint8_t codeLen = d[pos++];
            uint8_t codeBytes = d[pos++];
            if (pos + codeBytes > dLen) throw std::runtime_error("compress.inflate: truncated code bits");

            // Read code bits
            BitReader cbr(d + pos, codeBytes);
            pos += codeBytes;

            // Insert into tree
            int node = 0;
            for (int bi = 0; bi < codeLen; bi++) {
                bool bit = cbr.readBit();
                if (!bit) {
                    if (dtree[node].left == -1) {
                        dtree[node].left = (int)dtree.size();
                        dtree.push_back({-1, -1, 0, false});
                    }
                    node = dtree[node].left;
                } else {
                    if (dtree[node].right == -1) {
                        dtree[node].right = (int)dtree.size();
                        dtree.push_back({-1, -1, 0, false});
                    }
                    node = dtree[node].right;
                }
            }
            dtree[node].isLeaf = true;
            dtree[node].byte = byte;
        }

        // Decode Huffman stream → intermediate
        BitReader br(d + pos, dLen - pos);
        std::vector<uint8_t> intermediate;
        intermediate.reserve(intStreamSize);

        // Special case: single code
        bool singleCode = (numCodes == 1);

        for (uint32_t si = 0; si < intStreamSize; si++) {
            if (singleCode) {
                if (!br.atEnd()) br.readBit();
                intermediate.push_back(dtree[0].isLeaf ? dtree[0].byte :
                    (dtree[0].left != -1 && dtree[dtree[0].left].isLeaf ? dtree[dtree[0].left].byte : 0));
            } else {
                int node = 0;
                while (!dtree[node].isLeaf) {
                    bool bit = br.readBit();
                    node = bit ? dtree[node].right : dtree[node].left;
                    if (node == -1) throw std::runtime_error("compress.inflate: corrupt Huffman data");
                }
                intermediate.push_back(dtree[node].byte);
            }
        }

        // Decode intermediate → original via LZ77+RLE
        std::vector<uint8_t> output;
        output.reserve(origSize);
        size_t ipos = 0;

        while (ipos < intermediate.size()) {
            uint8_t tag = intermediate[ipos++];
            if (tag == 0x00) {
                // Literal
                if (ipos >= intermediate.size()) break;
                output.push_back(intermediate[ipos++]);
            } else if (tag == 0x01) {
                // LZ77 match: offset:16, length:16
                if (ipos + 4 > intermediate.size()) break;
                uint16_t offset = (intermediate[ipos] << 8) | intermediate[ipos + 1]; ipos += 2;
                uint16_t length = (intermediate[ipos] << 8) | intermediate[ipos + 1]; ipos += 2;
                if (offset > output.size()) throw std::runtime_error("compress.inflate: invalid back-reference");
                size_t start = output.size() - offset;
                for (uint16_t li = 0; li < length; li++) {
                    output.push_back(output[start + (li % offset)]);
                }
            } else if (tag == 0x02) {
                // RLE: byte, count:16
                if (ipos + 3 > intermediate.size()) break;
                uint8_t byte = intermediate[ipos++];
                uint16_t count = (intermediate[ipos] << 8) | intermediate[ipos + 1]; ipos += 2;
                for (uint16_t ri = 0; ri < count; ri++) output.push_back(byte);
            }
        }

        // Verify checksum
        uint32_t chk = 2166136261u;
        for (uint8_t b : output) { chk ^= b; chk *= 16777619u; }
        if (chk != storedHash)
            throw std::runtime_error("compress.inflate: checksum mismatch — data corrupted");

        return Value::makeString(std::string(output.begin(), output.end()));
    });

    // compress.ratio(original, compressed) — calculate compression ratio as percentage
    defFn(compress, "ratio", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("compress.ratio(original, compressed) requires 2 strings");
        double origLen = (double)args[0]->toString().size();
        double compLen = (double)args[1]->toString().size();
        if (origLen == 0) return Value::makeFloat(0.0);
        return Value::makeFloat((1.0 - compLen / origLen) * 100.0);
    });

    // compress.rle(data) — simple run-length encoding
    defFn(compress, "rle", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString(), result;
        for (size_t i = 0; i < s.size();) {
            char c = s[i]; int count = 0;
            while (i < s.size() && s[i] == c) { count++; i++; }
            result += std::to_string(count) + c;
        }
        return Value::makeString(result);
    });

    // compress.unrle(data) — decode run-length encoding
    defFn(compress, "unrle", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString(), result;
        for (size_t i = 0; i < s.size();) {
            int count = 0;
            while (i < s.size() && std::isdigit(s[i])) { count = count * 10 + (s[i] - '0'); i++; }
            if (i < s.size()) { result += std::string(count, s[i]); i++; }
        }
        return Value::makeString(result);
    });

    // compress.compressFile(inputPath, outputPath) — compress a file
    defFn(compress, "compressFile", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("compress.compressFile(inputPath, outputPath)");
        std::string inPath = args[0]->toString();
        std::string outPath = args[1]->toString();
        std::ifstream in(inPath, std::ios::binary);
        if (!in) throw std::runtime_error("compress.compressFile: cannot open " + inPath);
        std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        in.close();

        // Call deflate internally
        auto deflateArgs = std::vector<ValuePtr>{Value::makeString(data)};
        // Re-implement compression inline (same algorithm)
        const uint8_t* src = reinterpret_cast<const uint8_t*>(data.data());
        size_t srcLen = data.size();

        struct LZ77Token { bool isLiteral; uint8_t literal; uint16_t offset; uint16_t length; };
        std::vector<LZ77Token> tokens;
        const size_t WINDOW = 32768, MAX_MATCH = 258, MIN_MATCH = 3;
        std::unordered_map<uint32_t, std::vector<size_t>> hashTable;
        auto hash3 = [](const uint8_t* p) -> uint32_t {
            return (uint32_t(p[0]) << 16) | (uint32_t(p[1]) << 8) | p[2];
        };

        size_t fpos = 0;
        while (fpos < srcLen) {
            size_t bestLen = 0, bestOff = 0;
            if (fpos + MIN_MATCH <= srcLen) {
                uint32_t h = hash3(src + fpos);
                auto it = hashTable.find(h);
                if (it != hashTable.end()) {
                    for (auto rit = it->second.rbegin(); rit != it->second.rend(); ++rit) {
                        size_t mpos = *rit;
                        if (fpos - mpos > WINDOW) break;
                        size_t len = 0;
                        while (len < MAX_MATCH && fpos + len < srcLen && src[mpos + len] == src[fpos + len]) len++;
                        if (len > bestLen) { bestLen = len; bestOff = fpos - mpos; }
                        if (bestLen >= MAX_MATCH) break;
                    }
                }
                hashTable[h].push_back(fpos);
                if (hashTable[h].size() > 64) hashTable[h].erase(hashTable[h].begin(), hashTable[h].begin() + 32);
            }
            if (bestLen >= MIN_MATCH) {
                tokens.push_back({false, 0, (uint16_t)bestOff, (uint16_t)bestLen});
                for (size_t i = 1; i < bestLen && fpos + i + MIN_MATCH <= srcLen; i++) {
                    uint32_t h = hash3(src + fpos + i);
                    hashTable[h].push_back(fpos + i);
                    if (hashTable[h].size() > 64) hashTable[h].erase(hashTable[h].begin(), hashTable[h].begin() + 32);
                }
                fpos += bestLen;
            } else { tokens.push_back({true, src[fpos], 0, 0}); fpos++; }
        }

        std::vector<uint8_t> intermediate;
        for (size_t i = 0; i < tokens.size(); i++) {
            if (tokens[i].isLiteral) {
                size_t runLen = 1;
                while (i + runLen < tokens.size() && tokens[i + runLen].isLiteral &&
                       tokens[i + runLen].literal == tokens[i].literal && runLen < 65535) runLen++;
                if (runLen >= 4) {
                    intermediate.push_back(0x02);
                    intermediate.push_back(tokens[i].literal);
                    intermediate.push_back((runLen >> 8) & 0xFF);
                    intermediate.push_back(runLen & 0xFF);
                    i += runLen - 1;
                } else {
                    for (size_t j = 0; j < runLen; j++) { intermediate.push_back(0x00); intermediate.push_back(tokens[i + j].literal); }
                    i += runLen - 1;
                }
            } else {
                intermediate.push_back(0x01);
                intermediate.push_back((tokens[i].offset >> 8) & 0xFF); intermediate.push_back(tokens[i].offset & 0xFF);
                intermediate.push_back((tokens[i].length >> 8) & 0xFF); intermediate.push_back(tokens[i].length & 0xFF);
            }
        }

        uint32_t freq[256] = {};
        for (uint8_t b : intermediate) freq[b]++;

        std::string codes[256];
        struct TreeNode { uint32_t freq; int left, right, parent; uint8_t byte; bool isLeaf; };
        std::vector<TreeNode> tree;
        std::priority_queue<std::pair<uint32_t,int>, std::vector<std::pair<uint32_t,int>>,
            std::greater<std::pair<uint32_t,int>>> tpq;
        for (int i = 0; i < 256; i++) {
            if (freq[i] > 0) {
                int idx = (int)tree.size();
                tree.push_back({freq[i], -1, -1, -1, (uint8_t)i, true});
                tpq.push({freq[i], idx});
            }
        }
        if (tpq.size() == 1) {
            codes[tree[0].byte] = "0";
        } else {
            while (tpq.size() > 1) {
                auto [f1, i1] = tpq.top(); tpq.pop();
                auto [f2, i2] = tpq.top(); tpq.pop();
                int idx = (int)tree.size();
                tree.push_back({f1 + f2, i1, i2, -1, 0, false});
                tree[i1].parent = idx; tree[i2].parent = idx;
                tpq.push({f1 + f2, idx});
            }
            for (int i = 0; i < (int)tree.size(); i++) {
                if (!tree[i].isLeaf) continue;
                std::string code;
                int cur = i;
                while (tree[cur].parent != -1) {
                    int p = tree[cur].parent;
                    code = (tree[p].left == cur ? "0" : "1") + code;
                    cur = p;
                }
                codes[tree[i].byte] = code;
            }
        }

        struct BWr { std::vector<uint8_t> data; uint8_t cur = 0; int bp = 0;
            void wb(bool b) { if (b) cur |= (1 << (7 - bp)); bp++; if (bp == 8) { data.push_back(cur); cur = 0; bp = 0; } }
            void flush() { if (bp > 0) data.push_back(cur); }
        } bw;
        for (uint8_t b : intermediate) for (char c : codes[b]) bw.wb(c == '1');
        bw.flush();

        std::vector<uint8_t> output;
        output.push_back('V'); output.push_back('C'); output.push_back('M'); output.push_back('P');
        output.push_back(1); output.push_back(1);
        for (int s = 24; s >= 0; s -= 8) output.push_back((srcLen >> s) & 0xFF);
        uint32_t hs = (uint32_t)bw.data.size();
        for (int s = 24; s >= 0; s -= 8) output.push_back((hs >> s) & 0xFF);
        uint32_t is = (uint32_t)intermediate.size();
        for (int s = 24; s >= 0; s -= 8) output.push_back((is >> s) & 0xFF);
        uint32_t hash = 2166136261u;
        for (size_t i = 0; i < srcLen; i++) { hash ^= src[i]; hash *= 16777619u; }
        for (int s = 24; s >= 0; s -= 8) output.push_back((hash >> s) & 0xFF);
        uint16_t nc = 0;
        for (int i = 0; i < 256; i++) if (!codes[i].empty()) nc++;
        output.push_back((nc >> 8) & 0xFF); output.push_back(nc & 0xFF);
        for (int i = 0; i < 256; i++) {
            if (codes[i].empty()) continue;
            output.push_back((uint8_t)i); output.push_back((uint8_t)codes[i].size());
            BWr cbw;
            for (char c : codes[i]) cbw.wb(c == '1');
            cbw.flush();
            output.push_back((uint8_t)cbw.data.size());
            for (uint8_t b : cbw.data) output.push_back(b);
        }
        for (uint8_t b : bw.data) output.push_back(b);

        std::ofstream out(outPath, std::ios::binary);
        if (!out) throw std::runtime_error("compress.compressFile: cannot write " + outPath);
        out.write(reinterpret_cast<const char*>(output.data()), output.size());
        out.close();

        auto result = Value::makeObject();
        result->objectValue["originalSize"] = Value::makeInt((int)srcLen);
        result->objectValue["compressedSize"] = Value::makeInt((int)output.size());
        result->objectValue["ratio"] = Value::makeFloat(srcLen > 0 ? (1.0 - (double)output.size() / srcLen) * 100.0 : 0.0);
        result->objectValue["path"] = Value::makeString(outPath);
        return result;
    });

    // compress.decompressFile(inputPath, outputPath) — decompress a file
    defFn(compress, "decompressFile", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("compress.decompressFile(inputPath, outputPath)");
        std::string inPath = args[0]->toString();
        std::string outPath = args[1]->toString();
        std::ifstream in(inPath, std::ios::binary);
        if (!in) throw std::runtime_error("compress.decompressFile: cannot open " + inPath);
        std::string compressed((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        in.close();

        // Verify magic
        if (compressed.size() < 22 || compressed[0] != 'V' || compressed[1] != 'C' || compressed[2] != 'M' || compressed[3] != 'P')
            throw std::runtime_error("compress.decompressFile: not VersCompress format");

        const uint8_t* d = reinterpret_cast<const uint8_t*>(compressed.data());
        size_t dLen = compressed.size();
        uint32_t origSize = (d[6] << 24) | (d[7] << 16) | (d[8] << 8) | d[9];
        uint32_t intStreamSize = (d[14] << 24) | (d[15] << 16) | (d[16] << 8) | d[17];
        uint32_t storedHash = (d[18] << 24) | (d[19] << 16) | (d[20] << 8) | d[21];

        size_t fpos = 22;
        uint16_t numCodes = (d[fpos] << 8) | d[fpos + 1]; fpos += 2;

        struct DecNode { int left, right; uint8_t byte; bool isLeaf; };
        std::vector<DecNode> dtree;
        dtree.push_back({-1, -1, 0, false});

        for (int ci = 0; ci < numCodes; ci++) {
            uint8_t byte = d[fpos++];
            uint8_t codeLen = d[fpos++];
            uint8_t codeBytes = d[fpos++];
            struct BR2 { const uint8_t* data; size_t sz; size_t bp2 = 0; int bit2 = 0;
                BR2(const uint8_t* p, size_t s) : data(p), sz(s) {}
                bool rb() { if (bp2 >= sz) return false; bool b = (data[bp2] >> (7 - bit2)) & 1; bit2++; if (bit2 == 8) { bit2 = 0; bp2++; } return b; }
            } cbr(d + fpos, codeBytes);
            fpos += codeBytes;
            int node = 0;
            for (int bi = 0; bi < codeLen; bi++) {
                bool bit = cbr.rb();
                if (!bit) {
                    if (dtree[node].left == -1) { dtree[node].left = (int)dtree.size(); dtree.push_back({-1, -1, 0, false}); }
                    node = dtree[node].left;
                } else {
                    if (dtree[node].right == -1) { dtree[node].right = (int)dtree.size(); dtree.push_back({-1, -1, 0, false}); }
                    node = dtree[node].right;
                }
            }
            dtree[node].isLeaf = true; dtree[node].byte = byte;
        }

        struct BR3 { const uint8_t* data; size_t sz; size_t bp3 = 0; int bit3 = 0;
            BR3(const uint8_t* p, size_t s) : data(p), sz(s) {}
            bool rb() { if (bp3 >= sz) return false; bool b = (data[bp3] >> (7 - bit3)) & 1; bit3++; if (bit3 == 8) { bit3 = 0; bp3++; } return b; }
            bool atEnd() const { return bp3 >= sz; }
        } br(d + fpos, dLen - fpos);

        bool singleCode = (numCodes == 1);
        std::vector<uint8_t> intermediate;
        intermediate.reserve(intStreamSize);
        for (uint32_t si = 0; si < intStreamSize; si++) {
            if (singleCode) {
                if (!br.atEnd()) br.rb();
                intermediate.push_back(dtree[0].isLeaf ? dtree[0].byte :
                    (dtree[0].left != -1 && dtree[dtree[0].left].isLeaf ? dtree[dtree[0].left].byte : 0));
            } else {
                int node = 0;
                while (!dtree[node].isLeaf) {
                    bool bit = br.rb();
                    node = bit ? dtree[node].right : dtree[node].left;
                    if (node == -1) throw std::runtime_error("compress.decompressFile: corrupt data");
                }
                intermediate.push_back(dtree[node].byte);
            }
        }

        std::vector<uint8_t> output;
        output.reserve(origSize);
        size_t ipos = 0;
        while (ipos < intermediate.size()) {
            uint8_t tag = intermediate[ipos++];
            if (tag == 0x00) { if (ipos >= intermediate.size()) break; output.push_back(intermediate[ipos++]); }
            else if (tag == 0x01) {
                if (ipos + 4 > intermediate.size()) break;
                uint16_t offset = (intermediate[ipos] << 8) | intermediate[ipos + 1]; ipos += 2;
                uint16_t length = (intermediate[ipos] << 8) | intermediate[ipos + 1]; ipos += 2;
                size_t start = output.size() - offset;
                for (uint16_t li = 0; li < length; li++) output.push_back(output[start + (li % offset)]);
            }
            else if (tag == 0x02) {
                if (ipos + 3 > intermediate.size()) break;
                uint8_t byte = intermediate[ipos++];
                uint16_t count = (intermediate[ipos] << 8) | intermediate[ipos + 1]; ipos += 2;
                for (uint16_t ri = 0; ri < count; ri++) output.push_back(byte);
            }
        }

        uint32_t chk = 2166136261u;
        for (uint8_t b : output) { chk ^= b; chk *= 16777619u; }
        if (chk != storedHash) throw std::runtime_error("compress.decompressFile: checksum mismatch");

        std::ofstream out(outPath, std::ios::binary);
        if (!out) throw std::runtime_error("compress.decompressFile: cannot write " + outPath);
        out.write(reinterpret_cast<const char*>(output.data()), output.size());
        out.close();

        auto result = Value::makeObject();
        result->objectValue["originalSize"] = Value::makeInt((int)output.size());
        result->objectValue["compressedSize"] = Value::makeInt((int)compressed.size());
        result->objectValue["path"] = Value::makeString(outPath);
        return result;
    });

    // compress.info(compressedData) — get compression metadata without decompressing
    defFn(compress, "info", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) throw std::runtime_error("compress.info(data) requires compressed data");
        std::string input = args[0]->toString();
        if (input.size() < 22) throw std::runtime_error("compress.info: invalid data");
        const uint8_t* d = reinterpret_cast<const uint8_t*>(input.data());
        if (d[0] != 'V' || d[1] != 'C' || d[2] != 'M' || d[3] != 'P')
            throw std::runtime_error("compress.info: not VersCompress format");

        auto result = Value::makeObject();
        result->objectValue["format"] = Value::makeString("VersCompress");
        result->objectValue["version"] = Value::makeInt(d[4]);
        std::string methods[] = {"none", "LZ77+RLE+Huffman"};
        result->objectValue["method"] = Value::makeString(d[5] < 2 ? methods[d[5]] : "unknown");
        uint32_t origSize = (d[6] << 24) | (d[7] << 16) | (d[8] << 8) | d[9];
        result->objectValue["originalSize"] = Value::makeInt((int)origSize);
        result->objectValue["compressedSize"] = Value::makeInt((int)input.size());
        result->objectValue["ratio"] = Value::makeFloat(origSize > 0 ? (1.0 - (double)input.size() / origSize) * 100.0 : 0.0);
        // Checksum
        uint32_t hash = (d[18] << 24) | (d[19] << 16) | (d[20] << 8) | d[21];
        std::ostringstream oss;
        oss << std::hex << std::setfill('0') << std::setw(8) << hash;
        result->objectValue["checksum"] = Value::makeString(oss.str());
        return result;
    });

    env->define("compress", compress);
    env->define("zip", compress);
    
    // 54. cron-like scheduler
    auto cron = makeModule();
    defFn(cron, "parse", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto obj = Value::makeObject();
        obj->objectValue["expression"] = args.empty() ? Value::makeString("* * * * *") : args[0];
        return obj;
    });
    env->define("cron", cron);
    
    // 55. i18n
    auto i18n = makeModule();
    static std::unordered_map<std::string, std::unordered_map<std::string, std::string>> translations;
    defFn(i18n, "add", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 3) return Value::makeBool(false);
        translations[args[0]->toString()][args[1]->toString()] = args[2]->toString();
        return Value::makeBool(true);
    });
    defFn(i18n, "t", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return args.empty() ? Value::makeString("") : args[0];
        auto it = translations.find(args[0]->toString());
        if (it != translations.end()) {
            auto vit = it->second.find(args[1]->toString());
            if (vit != it->second.end()) return Value::makeString(vit->second);
        }
        return args.size() > 2 ? args[2] : args[1]; // fallback
    });
    env->define("i18n", i18n);
    env->define("locale", i18n);
    
    // 56. color terminal / ansi
    auto ansi = makeModule();
    defFn(ansi, "red", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeString("\033[31m" + args[0]->toString() + "\033[0m"); });
    defFn(ansi, "green", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeString("\033[32m" + args[0]->toString() + "\033[0m"); });
    defFn(ansi, "blue", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeString("\033[34m" + args[0]->toString() + "\033[0m"); });
    defFn(ansi, "yellow", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeString("\033[33m" + args[0]->toString() + "\033[0m"); });
    defFn(ansi, "bold", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeString("\033[1m" + args[0]->toString() + "\033[0m"); });
    defFn(ansi, "underline", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeString("\033[4m" + args[0]->toString() + "\033[0m"); });
    defFn(ansi, "reset", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeString("\033[0m"); });
    defFn(ansi, "cyan", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeString("\033[36m" + args[0]->toString() + "\033[0m"); });
    defFn(ansi, "magenta", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeString("\033[35m" + args[0]->toString() + "\033[0m"); });
    defFn(ansi, "white", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeString("\033[37m" + args[0]->toString() + "\033[0m"); });
    defFn(ansi, "black", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeString("\033[30m" + args[0]->toString() + "\033[0m"); });
    defFn(ansi, "bgRed", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeString("\033[41m" + args[0]->toString() + "\033[0m"); });
    defFn(ansi, "bgGreen", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeString("\033[42m" + args[0]->toString() + "\033[0m"); });
    defFn(ansi, "bgBlue", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeString("\033[44m" + args[0]->toString() + "\033[0m"); });
    env->define("ansi", ansi);
    env->define("chalk", ansi);
    env->define("colors", ansi);
    
    // 57. table formatting
    auto tbl = makeModule();
    defFn(tbl, "print", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeNull();
        for (auto& row : args[0]->arrayValue) {
            if (row->type == ValueType::ARRAY) {
                for (size_t i = 0; i < row->arrayValue.size(); i++) {
                    if (i > 0) std::cout << "\t";
                    std::cout << row->arrayValue[i]->toString();
                }
            } else std::cout << row->toString();
            std::cout << std::endl;
        }
        return Value::makeNull();
    });
    env->define("table", tbl);
    
    // 58-70: More modules
    auto perf = makeModule();
    defFn(perf, "mark", [](std::vector<ValuePtr>) -> ValuePtr {
        return Value::makeInt(std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::high_resolution_clock::now().time_since_epoch()).count());
    });
    defFn(perf, "measure", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto now = std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::high_resolution_clock::now().time_since_epoch()).count();
        return Value::makeFloat((now - args[0]->toInt()) / 1000.0);
    });
    env->define("perf", perf);
    env->define("performance", perf);
    env->define("benchmark", perf);
    
    auto progressMod = makeModule();
    defFn(progressMod, "bar", [](std::vector<ValuePtr> args) -> ValuePtr {
        int current = (int)args[0]->toInt();
        int total = args.size() > 1 ? (int)args[1]->toInt() : 100;
        int width = args.size() > 2 ? (int)args[2]->toInt() : 40;
        int filled = (int)((double)current / total * width);
        std::string bar = "[" + std::string(filled, '#') + std::string(width - filled, '-') + "] "
            + std::to_string((int)(100.0 * current / total)) + "%";
        std::cout << "\r" << bar << std::flush;
        if (current >= total) std::cout << std::endl;
        return Value::makeString(bar);
    });
    env->define("progress", progressMod);
    
    auto args = makeModule();
    defFn(args, "parse", [](std::vector<ValuePtr> argsList) -> ValuePtr {
        // Parse command-line style arguments
        auto result = Value::makeObject();
        if (argsList.empty() || argsList[0]->type != ValueType::ARRAY) return result;
        for (size_t i = 0; i < argsList[0]->arrayValue.size(); i++) {
            std::string arg = argsList[0]->arrayValue[i]->toString();
            if (arg.substr(0, 2) == "--") {
                std::string key = arg.substr(2);
                auto eq = key.find('=');
                if (eq != std::string::npos) {
                    result->objectValue[key.substr(0, eq)] = Value::makeString(key.substr(eq + 1));
                } else {
                    result->objectValue[key] = Value::makeBool(true);
                }
            } else if (arg[0] == '-') {
                result->objectValue[arg.substr(1)] = Value::makeBool(true);
            }
        }
        return result;
    });
    env->define("args", args);
    env->define("cli", args);

    // Signal/Slot
    auto signal = makeModule();
    static std::unordered_map<std::string, std::vector<ValuePtr>> signals;
    defFn(signal, "create", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string name = args.size() > 0 ? args[0]->toString() : "signal";
        signals[name] = {};
        return Value::makeString(name);
    });
    defFn(signal, "connect", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        signals[args[0]->toString()].push_back(args[1]);
        return Value::makeBool(true);
    });
    env->define("signal", signal);
    
    // Pipe module
    auto pipe = makeModule();
    defFn(pipe, "create", [](std::vector<ValuePtr>) -> ValuePtr {
        auto p = Value::makeObject();
        p->objectValue["steps"] = Value::makeArray();
        return p;
    });
    defFn(pipe, "then", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        args[0]->objectValue["steps"]->arrayValue.push_back(args[1]);
        return args[0];
    });
    env->define("pipe", pipe);
    env->define("pipeline", pipe);
    
    // Debug module
    auto debug = makeModule();
    defFn(debug, "inspect", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("null");
        auto val = args[0];
        std::ostringstream out;
        out << "Type: ";
        switch (val->type) {
            case ValueType::STRING: out << "string"; break;
            case ValueType::INTEGER: out << "integer"; break;
            case ValueType::FLOAT: out << "float"; break;
            case ValueType::BOOLEAN: out << "boolean"; break;
            case ValueType::ARRAY: out << "array[" << val->arrayValue.size() << "]"; break;
            case ValueType::OBJECT: out << "object{" << val->objectValue.size() << "}"; break;
            case ValueType::FUNCTION: out << "function"; break;
            case ValueType::NULL_VALUE: out << "null"; break;
            default: out << "unknown"; break;
        }
        out << ", Value: " << val->toString();
        return Value::makeString(out.str());
    });
    defFn(debug, "type", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("null");
        switch (args[0]->type) {
            case ValueType::STRING: return Value::makeString("string");
            case ValueType::INTEGER: return Value::makeString("integer");
            case ValueType::FLOAT: return Value::makeString("float");
            case ValueType::BOOLEAN: return Value::makeString("boolean");
            case ValueType::ARRAY: return Value::makeString("array");
            case ValueType::OBJECT: return Value::makeString("object");
            case ValueType::FUNCTION: return Value::makeString("function");
            case ValueType::NULL_VALUE: return Value::makeString("null");
            default: return Value::makeString("unknown");
        }
    });
    defFn(debug, "stackTrace", [](std::vector<ValuePtr>) -> ValuePtr {
        return Value::makeString("[stack trace not available in interpreted mode]");
    });
    defFn(debug, "memoryUsage", [](std::vector<ValuePtr>) -> ValuePtr {
        auto obj = Value::makeObject();
#ifdef _WIN32
        PROCESS_MEMORY_COUNTERS_EX pmc;
        if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
            obj->objectValue["workingSet"] = Value::makeInt(pmc.WorkingSetSize);
            obj->objectValue["peak"] = Value::makeInt(pmc.PeakWorkingSetSize);
        }
#endif
        return obj;
    });
    env->define("debug", debug);
    env->define("inspect", debug);
    
    // Console module
    auto console = makeModule();
    defFn(console, "log", [](std::vector<ValuePtr> args) -> ValuePtr {
        for (size_t i = 0; i < args.size(); i++) { if (i > 0) std::cout << " "; std::cout << args[i]->toString(); }
        std::cout << std::endl;
        return Value::makeNull();
    });
    defFn(console, "error", [](std::vector<ValuePtr> args) -> ValuePtr {
        for (auto& a : args) std::cerr << a->toString() << " ";
        std::cerr << std::endl;
        return Value::makeNull();
    });
    defFn(console, "warn", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::cout << "\033[33m";
        for (auto& a : args) std::cout << a->toString() << " ";
        std::cout << "\033[0m" << std::endl;
        return Value::makeNull();
    });
    defFn(console, "clear", [](std::vector<ValuePtr>) -> ValuePtr {
#ifdef _WIN32
        std::system("cls");
#else
        std::system("clear");
#endif
        return Value::makeNull();
    });
    defFn(console, "input", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (!args.empty()) std::cout << args[0]->toString();
        std::string line;
        std::getline(std::cin, line);
        return Value::makeString(line);
    });
    env->define("console", console);
    
    // Convert module
    auto convert = makeModule();
    defFn(convert, "toInt", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeInt(args[0]->toInt()); });
    defFn(convert, "toFloat", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeFloat(args[0]->toNumber()); });
    defFn(convert, "toString", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeString(args[0]->toString()); });
    defFn(convert, "toBool", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeBool(args[0]->toBool()); });
    defFn(convert, "toArray", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args[0]->type == ValueType::ARRAY) return args[0];
        if (args[0]->type == ValueType::STRING) {
            auto arr = Value::makeArray();
            for (char c : args[0]->toString()) arr->arrayValue.push_back(Value::makeString(std::string(1, c)));
            return arr;
        }
        auto arr = Value::makeArray();
        arr->arrayValue.push_back(args[0]);
        return arr;
    });
    defFn(convert, "toJson", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeString(args[0]->toString()); });
    defFn(convert, "toHex", [](std::vector<ValuePtr> args) -> ValuePtr {
        int64_t n = args[0]->toInt();
        std::ostringstream out; out << std::hex << n;
        return Value::makeString("0x" + out.str());
    });
    defFn(convert, "toBin", [](std::vector<ValuePtr> args) -> ValuePtr {
        int64_t n = args[0]->toInt();
        std::string result;
        if (n == 0) return Value::makeString("0b0");
        int64_t v = std::abs(n);
        while (v > 0) { result = (char)('0' + (v & 1)) + result; v >>= 1; }
        return Value::makeString("0b" + result);
    });
    defFn(convert, "toOct", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::ostringstream out; out << std::oct << args[0]->toInt();
        return Value::makeString("0o" + out.str());
    });
    env->define("convert", convert);
    env->define("cast", convert);
    
    // Format module
    auto fmt = makeModule();
    defFn(fmt, "number", [](std::vector<ValuePtr> args) -> ValuePtr {
        double n = args[0]->toNumber();
        int decimals = args.size() > 1 ? (int)args[1]->toInt() : 2;
        std::ostringstream out;
        out << std::fixed << std::setprecision(decimals) << n;
        return Value::makeString(out.str());
    });
    defFn(fmt, "percent", [](std::vector<ValuePtr> args) -> ValuePtr {
        double n = args[0]->toNumber() * 100;
        int dec = args.size() > 1 ? (int)args[1]->toInt() : 1;
        std::ostringstream out; out << std::fixed << std::setprecision(dec) << n << "%";
        return Value::makeString(out.str());
    });
    defFn(fmt, "currency", [](std::vector<ValuePtr> args) -> ValuePtr {
        double n = args[0]->toNumber();
        std::string symbol = args.size() > 1 ? args[1]->toString() : "$";
        std::ostringstream out; out << symbol << std::fixed << std::setprecision(2) << n;
        return Value::makeString(out.str());
    });
    defFn(fmt, "bytes", [](std::vector<ValuePtr> args) -> ValuePtr {
        int64_t bytes = args[0]->toInt();
        const char* units[] = {"B", "KB", "MB", "GB", "TB"};
        int u = 0; double size = (double)bytes;
        while (size >= 1024 && u < 4) { size /= 1024; u++; }
        std::ostringstream out; out << std::fixed << std::setprecision(u > 0 ? 2 : 0) << size << " " << units[u];
        return Value::makeString(out.str());
    });
    defFn(fmt, "duration", [](std::vector<ValuePtr> args) -> ValuePtr {
        int64_t ms = args[0]->toInt();
        int64_t s = ms / 1000, m = s / 60, h = m / 60;
        s %= 60; m %= 60;
        std::ostringstream out;
        if (h > 0) out << h << "h ";
        if (m > 0) out << m << "m ";
        out << s << "s";
        return Value::makeString(out.str());
    });
    defFn(fmt, "sprintf", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string tmpl = args[0]->toString(), result;
        size_t argIdx = 1;
        for (size_t i = 0; i < tmpl.size(); i++) {
            if (tmpl[i] == '%' && i + 1 < tmpl.size() && argIdx < args.size()) {
                char spec = tmpl[i + 1];
                if (spec == 's') result += args[argIdx++]->toString();
                else if (spec == 'd') result += std::to_string(args[argIdx++]->toInt());
                else if (spec == 'f') result += std::to_string(args[argIdx++]->toNumber());
                else if (spec == '%') result += '%';
                else { result += tmpl[i]; continue; }
                i++;
            } else result += tmpl[i];
        }
        return Value::makeString(result);
    });
    env->define("fmt", fmt);
    env->define("format", fmt);
    
    // Env module
    auto envMod = makeModule();
    
    // env.load(path?) — loads a .env file, sets each KEY=VALUE as environment variable
    // If no path given, searches for .env in script dir, then cwd
    defFn(envMod, "load", [this](std::vector<ValuePtr> args) -> ValuePtr {
        std::string envPath;
        if (!args.empty() && args[0]->type != ValueType::NULL_VALUE) {
            envPath = args[0]->toString();
        } else {
            // Auto-detect .env location: script dir first, then cwd
            namespace fs = std::filesystem;
            if (runtime_) {
                std::string scriptPath = runtime_->getSetting("__scriptPath__");
                if (!scriptPath.empty()) {
                    auto p = fs::absolute(fs::path(scriptPath)).parent_path() / ".env";
                    if (fs::exists(p)) envPath = p.string();
                }
            }
            if (envPath.empty()) {
                if (fs::exists(".env")) envPath = ".env";
            }
        }
        if (envPath.empty()) return Value::makeBool(false);
        
        std::ifstream f(envPath);
        if (!f.is_open()) return Value::makeBool(false);
        
        int count = 0;
        std::string line;
        while (std::getline(f, line)) {
            // Skip empty lines and comments
            if (line.empty() || line[0] == '#') continue;
            // Trim leading whitespace
            size_t start = line.find_first_not_of(" \t");
            if (start == std::string::npos || line[start] == '#') continue;
            line = line.substr(start);
            
            auto eq = line.find('=');
            if (eq == std::string::npos) continue;
            
            std::string key = line.substr(0, eq);
            std::string val = line.substr(eq + 1);
            // Trim whitespace from key
            while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) key.pop_back();
            // Strip optional quotes from value
            if (val.size() >= 2 && ((val.front() == '"' && val.back() == '"') || 
                (val.front() == '\'' && val.back() == '\''))) {
                val = val.substr(1, val.size() - 2);
            }
#ifdef _WIN32
            _putenv_s(key.c_str(), val.c_str());
#else
            setenv(key.c_str(), val.c_str(), 1);
#endif
            count++;
        }
        return Value::makeInt(count);
    });
    
    defFn(envMod, "get", [](std::vector<ValuePtr> args) -> ValuePtr {
        const char* v = std::getenv(args[0]->toString().c_str());
        return v ? Value::makeString(v) : (args.size() > 1 ? args[1] : Value::makeNull());
    });
    defFn(envMod, "set", [](std::vector<ValuePtr> args) -> ValuePtr {
#ifdef _WIN32
        return Value::makeBool(_putenv_s(args[0]->toString().c_str(), args[1]->toString().c_str()) == 0);
#else
        return Value::makeBool(setenv(args[0]->toString().c_str(), args[1]->toString().c_str(), 1) == 0);
#endif
    });
    defFn(envMod, "has", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeBool(std::getenv(args[0]->toString().c_str()) != nullptr);
    });
    // env.keys() - names of all environment variables of this process
    defFn(envMod, "keys", [](std::vector<ValuePtr>) -> ValuePtr {
        auto arr = Value::makeArray();
#ifdef _WIN32
        char** e = _environ;
#else
        extern char** environ;
        char** e = environ;
#endif
        for (; e && *e; ++e) {
            std::string kv = *e;
            auto eq = kv.find('=', 1);                    // Windows has "=C:=..." entries
            if (eq == std::string::npos || kv[0] == '=') continue;
            arr->arrayValue.push_back(Value::makeString(kv.substr(0, eq)));
        }
        return arr;
    });
    env->define("env", envMod);
    
    // Shell module
    auto shell = makeModule();
    defFn(shell, "exec", [permRt](std::vector<ValuePtr> args) -> ValuePtr {
        if (permRt) permRt->permissions().check("process.exec");
        if (args.empty()) return Value::makeString("");
        std::array<char, 4096> buf; std::string result;
#ifdef _WIN32
        auto p = _popen(args[0]->toString().c_str(), "r");
#else
        auto p = popen(args[0]->toString().c_str(), "r");
#endif
        if (p) {
            while (fgets(buf.data(), buf.size(), p)) result += buf.data();
#ifdef _WIN32
            _pclose(p);
#else
            pclose(p);
#endif
        }
        while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
        return Value::makeString(result);
    });
    defFn(shell, "run", [permRt](std::vector<ValuePtr> args) -> ValuePtr {
        if (permRt) permRt->permissions().check("process.exec");
        return Value::makeInt(std::system(args[0]->toString().c_str()));
    });
    env->define("shell", shell);
    env->define("exec", shell);
    env->define("cmd", shell);
    
    // Crypto aliases
    env->define("crypt", env->get("crypto"));
    
    // Network aliases  
    env->define("http", env->get("http"));
    env->define("client", env->get("net"));
    
    // Input/Keyboard
    auto input = makeModule();
    defFn(input, "read", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (!args.empty()) std::cout << args[0]->toString();
        std::string line; std::getline(std::cin, line);
        return Value::makeString(line);
    });
    defFn(input, "readInt", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (!args.empty()) std::cout << args[0]->toString();
        std::string line; std::getline(std::cin, line);
        try { return Value::makeInt(std::stoll(line)); }
        catch (...) { return Value::makeInt(0); }
    });
    defFn(input, "readFloat", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (!args.empty()) std::cout << args[0]->toString();
        std::string line; std::getline(std::cin, line);
        try { return Value::makeFloat(std::stod(line)); }
        catch (...) { return Value::makeFloat(0); }
    });
    defFn(input, "confirm", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::cout << (args.empty() ? "Confirm? (y/n): " : args[0]->toString() + " (y/n): ");
        std::string line; std::getline(std::cin, line);
        return Value::makeBool(line == "y" || line == "Y" || line == "yes");
    });
    defFn(input, "menu", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeInt(-1);
        for (size_t i = 0; i < args[0]->arrayValue.size(); i++)
            std::cout << "  " << (i + 1) << ". " << args[0]->arrayValue[i]->toString() << std::endl;
        std::cout << "Choose: ";
        std::string line; std::getline(std::cin, line);
        try { return Value::makeInt(std::stoi(line)); }
        catch (...) { return Value::makeInt(0); }
    });
    env->define("input", input);
    env->define("keyboard", input);
    env->define("io", input);
    
    // WebSocket stub
    auto ws = makeModule();
    defFn(ws, "create", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto obj = Value::makeObject();
        obj->objectValue["url"] = args.empty() ? Value::makeString("") : args[0];
        obj->objectValue["connected"] = Value::makeBool(false);
        return obj;
    });
    defFn(ws, "send", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeBool(true); });
    defFn(ws, "close", [](std::vector<ValuePtr> args) -> ValuePtr { return Value::makeBool(true); });
    env->define("websocket", ws);
    env->define("ws", ws);
    
    // XML
    auto xml = makeModule();
    defFn(xml, "parse", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto obj = Value::makeObject();
        obj->objectValue["raw"] = args.empty() ? Value::makeString("") : args[0];
        return obj;
    });
    defFn(xml, "stringify", [](std::vector<ValuePtr> args) -> ValuePtr {
        return args.empty() ? Value::makeString("") : Value::makeString(args[0]->toString());
    });
    env->define("xml", xml);
    
    // YAML
    auto yaml = makeModule();
    defFn(yaml, "parse", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeObject();
        auto obj = Value::makeObject();
        std::istringstream iss(args[0]->toString());
        std::string line;
        while (std::getline(iss, line)) {
            auto colon = line.find(':');
            if (colon != std::string::npos && line[0] != '#') {
                std::string key = line.substr(0, colon);
                std::string val = line.substr(colon + 1);
                while (!key.empty() && key.back() == ' ') key.pop_back();
                while (!val.empty() && val[0] == ' ') val = val.substr(1);
                obj->objectValue[key] = Value::makeString(val);
            }
        }
        return obj;
    });
    defFn(yaml, "stringify", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::OBJECT) return Value::makeString("");
        std::ostringstream out;
        for (auto& [k, v] : args[0]->objectValue) out << k << ": " << v->toString() << "\n";
        return Value::makeString(out.str());
    });
    env->define("yaml", yaml);
    env->define("yml", yaml);
    
    // TOML
    auto toml = makeModule();
    defFn(toml, "parse", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeObject();
        auto obj = Value::makeObject();
        std::istringstream iss(args[0]->toString());
        std::string line;
        while (std::getline(iss, line)) {
            if (line.empty() || line[0] == '#' || line[0] == '[') continue;
            auto eq = line.find('=');
            if (eq != std::string::npos) {
                std::string key = line.substr(0, eq), val = line.substr(eq + 1);
                while (!key.empty() && key.back() == ' ') key.pop_back();
                while (!val.empty() && val[0] == ' ') val = val.substr(1);
                if (val.front() == '"' && val.back() == '"') val = val.substr(1, val.size() - 2);
                obj->objectValue[key] = Value::makeString(val);
            }
        }
        return obj;
    });
    env->define("toml", toml);
    
    // INI
    env->define("ini", toml); // Same format essentially
    
    // Markdown
    auto md = makeModule();
    defFn(md, "heading", [](std::vector<ValuePtr> args) -> ValuePtr {
        int level = args.size() > 1 ? (int)args[1]->toInt() : 1;
        return Value::makeString(std::string(level, '#') + " " + args[0]->toString());
    });
    defFn(md, "bold", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeString("**" + args[0]->toString() + "**");
    });
    defFn(md, "italic", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeString("*" + args[0]->toString() + "*");
    });
    defFn(md, "link", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeString("[" + (args.size() > 1 ? args[1]->toString() : args[0]->toString()) + "](" + args[0]->toString() + ")");
    });
    defFn(md, "code", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string lang = args.size() > 1 ? args[1]->toString() : "";
        return Value::makeString("```" + lang + "\n" + args[0]->toString() + "\n```");
    });
    defFn(md, "list", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeString("");
        std::string result;
        for (auto& item : args[0]->arrayValue) result += "- " + item->toString() + "\n";
        return Value::makeString(result);
    });
    defFn(md, "table", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeString("");
        std::string result;
        bool first = true;
        for (auto& row : args[0]->arrayValue) {
            if (row->type == ValueType::ARRAY) {
                result += "|";
                for (auto& cell : row->arrayValue) result += " " + cell->toString() + " |";
                result += "\n";
                if (first) {
                    result += "|";
                    for (size_t i = 0; i < row->arrayValue.size(); i++) result += " --- |";
                    result += "\n";
                    first = false;
                }
            }
        }
        return Value::makeString(result);
    });
    env->define("md", md);
    env->define("markdown", md);
    
    // Registry / state machine
    auto state = makeModule();
    defFn(state, "create", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto sm = Value::makeObject();
        sm->objectValue["current"] = args.empty() ? Value::makeString("initial") : args[0];
        sm->objectValue["transitions"] = Value::makeObject();
        sm->objectValue["history"] = Value::makeArray();
        return sm;
    });
    defFn(state, "addTransition", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 4) return Value::makeNull();
        // sm, fromState, event, toState
        auto key = args[1]->toString() + ":" + args[2]->toString();
        args[0]->objectValue["transitions"]->objectValue[key] = args[3];
        return args[0];
    });
    defFn(state, "send", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        auto sm = args[0];
        std::string event = args[1]->toString();
        std::string current = sm->objectValue["current"]->toString();
        std::string key = current + ":" + event;
        auto it = sm->objectValue["transitions"]->objectValue.find(key);
        if (it != sm->objectValue["transitions"]->objectValue.end()) {
            sm->objectValue["history"]->arrayValue.push_back(sm->objectValue["current"]);
            sm->objectValue["current"] = it->second;
        }
        return sm->objectValue["current"];
    });
    defFn(state, "current", [](std::vector<ValuePtr> args) -> ValuePtr {
        return args[0]->objectValue["current"];
    });
    env->define("state", state);
    env->define("fsm", state);
    env->define("statemachine", state);
    
    // Reactive/Observable
    auto rx = makeModule();
    static std::unordered_map<int, std::vector<ValuePtr>> observables;
    static int rxId = 0;
    defFn(rx, "create", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto obj = Value::makeObject();
        int id = ++rxId;
        observables[id] = {};
        obj->objectValue["id"] = Value::makeInt(id);
        obj->objectValue["value"] = args.empty() ? Value::makeNull() : args[0];
        return obj;
    });
    defFn(rx, "subscribe", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        int id = (int)args[0]->objectValue["id"]->toInt();
        observables[id].push_back(args[1]);
        return Value::makeBool(true);
    });
    env->define("rx", rx);
    env->define("observable", rx);
    env->define("reactive", rx);
    
    // Geometry module
    auto geo = makeModule();
    defFn(geo, "point", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto p = Value::makeObject();
        p->objectValue["x"] = args.size() > 0 ? args[0] : Value::makeFloat(0);
        p->objectValue["y"] = args.size() > 1 ? args[1] : Value::makeFloat(0);
        return p;
    });
    defFn(geo, "rect", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto r = Value::makeObject();
        r->objectValue["x"] = args.size() > 0 ? args[0] : Value::makeFloat(0);
        r->objectValue["y"] = args.size() > 1 ? args[1] : Value::makeFloat(0);
        r->objectValue["width"] = args.size() > 2 ? args[2] : Value::makeFloat(0);
        r->objectValue["height"] = args.size() > 3 ? args[3] : Value::makeFloat(0);
        return r;
    });
    defFn(geo, "circle", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto c = Value::makeObject();
        c->objectValue["cx"] = args.size() > 0 ? args[0] : Value::makeFloat(0);
        c->objectValue["cy"] = args.size() > 1 ? args[1] : Value::makeFloat(0);
        c->objectValue["r"] = args.size() > 2 ? args[2] : Value::makeFloat(1);
        return c;
    });
    defFn(geo, "area", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::OBJECT) return Value::makeFloat(0);
        auto& obj = args[0]->objectValue;
        if (obj.count("r")) return Value::makeFloat(M_PI * std::pow(obj["r"]->toNumber(), 2));
        if (obj.count("width") && obj.count("height")) return Value::makeFloat(obj["width"]->toNumber() * obj["height"]->toNumber());
        return Value::makeFloat(0);
    });
    defFn(geo, "perimeter", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::OBJECT) return Value::makeFloat(0);
        auto& obj = args[0]->objectValue;
        if (obj.count("r")) return Value::makeFloat(2 * M_PI * obj["r"]->toNumber());
        if (obj.count("width") && obj.count("height")) return Value::makeFloat(2 * (obj["width"]->toNumber() + obj["height"]->toNumber()));
        return Value::makeFloat(0);
    });
    env->define("geo", geo);
    env->define("geometry", geo);
    
    // Physics module  
    auto physics = makeModule();
    defFn(physics, "velocity", [](std::vector<ValuePtr> args) -> ValuePtr {
        // v = d/t
        return Value::makeFloat(args[0]->toNumber() / args[1]->toNumber());
    });
    defFn(physics, "force", [](std::vector<ValuePtr> args) -> ValuePtr {
        // F = m*a
        return Value::makeFloat(args[0]->toNumber() * args[1]->toNumber());
    });
    defFn(physics, "kinetic", [](std::vector<ValuePtr> args) -> ValuePtr {
        // KE = 0.5*m*v^2
        return Value::makeFloat(0.5 * args[0]->toNumber() * std::pow(args[1]->toNumber(), 2));
    });
    defFn(physics, "potential", [](std::vector<ValuePtr> args) -> ValuePtr {
        // PE = m*g*h
        double g = args.size() > 2 ? args[2]->toNumber() : 9.81;
        return Value::makeFloat(args[0]->toNumber() * g * args[1]->toNumber());
    });
    env->define("physics", physics);
    
    // Chemistry module (basic periodic table)
    auto chem = makeModule();
    defFn(chem, "element", [](std::vector<ValuePtr> args) -> ValuePtr {
        static std::unordered_map<std::string, std::pair<std::string, double>> elements = {
            {"H", {"Hydrogen", 1.008}}, {"He", {"Helium", 4.003}}, {"Li", {"Lithium", 6.941}},
            {"C", {"Carbon", 12.011}}, {"N", {"Nitrogen", 14.007}}, {"O", {"Oxygen", 15.999}},
            {"Fe", {"Iron", 55.845}}, {"Au", {"Gold", 196.967}}, {"Ag", {"Silver", 107.868}},
            {"Na", {"Sodium", 22.990}}, {"Cl", {"Chlorine", 35.453}},
        };
        auto it = elements.find(args[0]->toString());
        if (it == elements.end()) return Value::makeNull();
        auto obj = Value::makeObject();
        obj->objectValue["symbol"] = Value::makeString(it->first);
        obj->objectValue["name"] = Value::makeString(it->second.first);
        obj->objectValue["mass"] = Value::makeFloat(it->second.second);
        return obj;
    });
    env->define("chem", chem);
    env->define("chemistry", chem);
    
    // Units conversion
    auto units = makeModule();
    defFn(units, "convert", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 3) return Value::makeNull();
        double val = args[0]->toNumber();
        std::string from = args[1]->toString(), to = args[2]->toString();
        // Temperature
        if (from == "C" && to == "F") return Value::makeFloat(val * 9.0 / 5.0 + 32);
        if (from == "F" && to == "C") return Value::makeFloat((val - 32) * 5.0 / 9.0);
        if (from == "C" && to == "K") return Value::makeFloat(val + 273.15);
        if (from == "K" && to == "C") return Value::makeFloat(val - 273.15);
        // Length
        if (from == "km" && to == "mi") return Value::makeFloat(val * 0.621371);
        if (from == "mi" && to == "km") return Value::makeFloat(val * 1.60934);
        if (from == "m" && to == "ft") return Value::makeFloat(val * 3.28084);
        if (from == "ft" && to == "m") return Value::makeFloat(val * 0.3048);
        if (from == "cm" && to == "in") return Value::makeFloat(val * 0.393701);
        if (from == "in" && to == "cm") return Value::makeFloat(val * 2.54);
        // Weight
        if (from == "kg" && to == "lb") return Value::makeFloat(val * 2.20462);
        if (from == "lb" && to == "kg") return Value::makeFloat(val * 0.453592);
        // Data
        if (from == "GB" && to == "MB") return Value::makeFloat(val * 1024);
        if (from == "MB" && to == "GB") return Value::makeFloat(val / 1024);
        if (from == "TB" && to == "GB") return Value::makeFloat(val * 1024);
        return Value::makeFloat(val); // Unknown conversion
    });
    env->define("units", units);
    env->define("measurement", units);
    
    // SQL query builder
    auto sql = makeModule();
    defFn(sql, "select", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string cols = args.size() > 0 ? args[0]->toString() : "*";
        auto q = Value::makeObject();
        q->objectValue["query"] = Value::makeString("SELECT " + cols);
        return q;
    });
    defFn(sql, "from", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        args[0]->objectValue["query"] = Value::makeString(args[0]->objectValue["query"]->toString() + " FROM " + args[1]->toString());
        return args[0];
    });
    defFn(sql, "where", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        args[0]->objectValue["query"] = Value::makeString(args[0]->objectValue["query"]->toString() + " WHERE " + args[1]->toString());
        return args[0];
    });
    defFn(sql, "build", [](std::vector<ValuePtr> args) -> ValuePtr {
        return args[0]->objectValue["query"];
    });
    env->define("sql", sql);
    
    // Matrix module
    auto matrix = makeModule();
    defFn(matrix, "create", [](std::vector<ValuePtr> args) -> ValuePtr {
        int rows = args.size() > 0 ? (int)args[0]->toInt() : 3;
        int cols = args.size() > 1 ? (int)args[1]->toInt() : 3;
        double fill = args.size() > 2 ? args[2]->toNumber() : 0;
        auto mat = Value::makeArray();
        for (int i = 0; i < rows; i++) {
            auto row = Value::makeArray();
            for (int j = 0; j < cols; j++) row->arrayValue.push_back(Value::makeFloat(fill));
            mat->arrayValue.push_back(row);
        }
        return mat;
    });
    defFn(matrix, "identity", [](std::vector<ValuePtr> args) -> ValuePtr {
        int n = args.size() > 0 ? (int)args[0]->toInt() : 3;
        auto mat = Value::makeArray();
        for (int i = 0; i < n; i++) {
            auto row = Value::makeArray();
            for (int j = 0; j < n; j++) row->arrayValue.push_back(Value::makeFloat(i == j ? 1 : 0));
            mat->arrayValue.push_back(row);
        }
        return mat;
    });
    defFn(matrix, "multiply", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        auto& a = args[0]->arrayValue;
        auto& b = args[1]->arrayValue;
        int m = (int)a.size(), n = (int)b[0]->arrayValue.size(), k = (int)b.size();
        auto result = Value::makeArray();
        for (int i = 0; i < m; i++) {
            auto row = Value::makeArray();
            for (int j = 0; j < n; j++) {
                double sum = 0;
                for (int p = 0; p < k; p++) sum += a[i]->arrayValue[p]->toNumber() * b[p]->arrayValue[j]->toNumber();
                row->arrayValue.push_back(Value::makeFloat(sum));
            }
            result->arrayValue.push_back(row);
        }
        return result;
    });
    defFn(matrix, "transpose", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeArray();
        auto& a = args[0]->arrayValue;
        int m = (int)a.size(), n = (int)a[0]->arrayValue.size();
        auto result = Value::makeArray();
        for (int j = 0; j < n; j++) {
            auto row = Value::makeArray();
            for (int i = 0; i < m; i++) row->arrayValue.push_back(a[i]->arrayValue[j]);
            result->arrayValue.push_back(row);
        }
        return result;
    });
    env->define("matrix", matrix);
    env->define("linalg", matrix);
    
    // Vector module
    auto vec = makeModule();
    defFn(vec, "create", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto v = Value::makeObject();
        v->objectValue["x"] = args.size() > 0 ? args[0] : Value::makeFloat(0);
        v->objectValue["y"] = args.size() > 1 ? args[1] : Value::makeFloat(0);
        v->objectValue["z"] = args.size() > 2 ? args[2] : Value::makeFloat(0);
        return v;
    });
    defFn(vec, "add", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto r = Value::makeObject();
        r->objectValue["x"] = Value::makeFloat(args[0]->objectValue["x"]->toNumber() + args[1]->objectValue["x"]->toNumber());
        r->objectValue["y"] = Value::makeFloat(args[0]->objectValue["y"]->toNumber() + args[1]->objectValue["y"]->toNumber());
        r->objectValue["z"] = Value::makeFloat(args[0]->objectValue["z"]->toNumber() + args[1]->objectValue["z"]->toNumber());
        return r;
    });
    defFn(vec, "dot", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeFloat(
            args[0]->objectValue["x"]->toNumber() * args[1]->objectValue["x"]->toNumber() +
            args[0]->objectValue["y"]->toNumber() * args[1]->objectValue["y"]->toNumber() +
            args[0]->objectValue["z"]->toNumber() * args[1]->objectValue["z"]->toNumber());
    });
    defFn(vec, "magnitude", [](std::vector<ValuePtr> args) -> ValuePtr {
        double x = args[0]->objectValue["x"]->toNumber();
        double y = args[0]->objectValue["y"]->toNumber();
        double z = args[0]->objectValue["z"]->toNumber();
        return Value::makeFloat(std::sqrt(x * x + y * y + z * z));
    });
    defFn(vec, "normalize", [](std::vector<ValuePtr> args) -> ValuePtr {
        double x = args[0]->objectValue["x"]->toNumber();
        double y = args[0]->objectValue["y"]->toNumber();
        double z = args[0]->objectValue["z"]->toNumber();
        double mag = std::sqrt(x * x + y * y + z * z);
        if (mag == 0) return args[0];
        auto r = Value::makeObject();
        r->objectValue["x"] = Value::makeFloat(x / mag);
        r->objectValue["y"] = Value::makeFloat(y / mag);
        r->objectValue["z"] = Value::makeFloat(z / mag);
        return r;
    });
    env->define("vec", vec);
    env->define("vector", vec);
    env->define("vec3", vec);
    
    // AI/ML stub
    auto ai = makeModule();
    defFn(ai, "classify", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeString("unclassified"); });
    defFn(ai, "predict", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeNull(); });
    defFn(ai, "train", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeBool(true); });
    defFn(ai, "tokenize", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::istringstream iss(args[0]->toString());
        auto arr = Value::makeArray();
        std::string word;
        while (iss >> word) arr->arrayValue.push_back(Value::makeString(word));
        return arr;
    });
    defFn(ai, "similarity", [](std::vector<ValuePtr> args) -> ValuePtr {
        // Simple Jaccard similarity
        std::set<char> s1(args[0]->toString().begin(), args[0]->toString().end());
        std::set<char> s2(args[1]->toString().begin(), args[1]->toString().end());
        std::set<char> intersection, unionSet;
        std::set_intersection(s1.begin(), s1.end(), s2.begin(), s2.end(), std::inserter(intersection, intersection.begin()));
        std::set_union(s1.begin(), s1.end(), s2.begin(), s2.end(), std::inserter(unionSet, unionSet.begin()));
        return Value::makeFloat(unionSet.empty() ? 0 : (double)intersection.size() / unionSet.size());
    });
    env->define("ai", ai);
    env->define("ml", ai);
    
    // Crypto2 / Security helpers
    auto security = makeModule();
    defFn(security, "generatePassword", [](std::vector<ValuePtr> args) -> ValuePtr {
        int len = args.size() > 0 ? (int)args[0]->toInt() : 16;
        std::string chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!@#$%^&*";
        std::random_device rd; std::mt19937 gen(rd());
        std::string result;
        for (int i = 0; i < len; i++) result += chars[std::uniform_int_distribution<>(0, (int)chars.size() - 1)(gen)];
        return Value::makeString(result);
    });
    defFn(security, "sanitize", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString(), result;
        for (char c : s) {
            if (c != '<' && c != '>' && c != '&' && c != '"' && c != '\'' && c != ';') result += c;
        }
        return Value::makeString(result);
    });
    defFn(security, "escape", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString(), result;
        for (char c : s) {
            if (c == '<') result += "&lt;";
            else if (c == '>') result += "&gt;";
            else if (c == '&') result += "&amp;";
            else if (c == '"') result += "&quot;";
            else if (c == '\'') result += "&#39;";
            else result += c;
        }
        return Value::makeString(result);
    });
    env->define("security", security);
    
    // ECS (Entity Component System) for game dev
    auto ecs = makeModule();
    static std::unordered_map<int, ValuePtr> entities;
    static int nextEntityId = 0;
    defFn(ecs, "createEntity", [](std::vector<ValuePtr>) -> ValuePtr {
        int id = ++nextEntityId;
        entities[id] = Value::makeObject();
        entities[id]->objectValue["id"] = Value::makeInt(id);
        entities[id]->objectValue["components"] = Value::makeObject();
        return entities[id];
    });
    defFn(ecs, "addComponent", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 3) return Value::makeNull();
        args[0]->objectValue["components"]->objectValue[args[1]->toString()] = args[2];
        return args[0];
    });
    defFn(ecs, "getComponent", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        auto it = args[0]->objectValue["components"]->objectValue.find(args[1]->toString());
        return it != args[0]->objectValue["components"]->objectValue.end() ? it->second : Value::makeNull();
    });
    env->define("ecs", ecs);
    env->define("entity", ecs);
    
    // Screen/Display
    auto screen = makeModule();
    defFn(screen, "width", [](std::vector<ValuePtr>) -> ValuePtr {
#ifdef _WIN32
        return Value::makeInt(GetSystemMetrics(SM_CXSCREEN));
#else
        return Value::makeInt(1920);
#endif
    });
    defFn(screen, "height", [](std::vector<ValuePtr>) -> ValuePtr {
#ifdef _WIN32
        return Value::makeInt(GetSystemMetrics(SM_CYSCREEN));
#else
        return Value::makeInt(1080);
#endif
    });
    defFn(screen, "screenshot", [](std::vector<ValuePtr> args) -> ValuePtr {
#ifdef _WIN32
        std::string path = args.size() > 0 ? args[0]->toString() : "screenshot.bmp";
        // Use PowerShell to take screenshot
        std::string cmd = "powershell -NoProfile -Command \""
            "Add-Type -AssemblyName System.Windows.Forms;"
            "$screen = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds;"
            "$bitmap = New-Object System.Drawing.Bitmap($screen.Width, $screen.Height);"
            "$graphics = [System.Drawing.Graphics]::FromImage($bitmap);"
            "$graphics.CopyFromScreen($screen.Location, [System.Drawing.Point]::Empty, $screen.Size);"
            "$bitmap.Save('" + path + "');"
            "$graphics.Dispose(); $bitmap.Dispose()\"";
        return Value::makeBool(std::system(cmd.c_str()) == 0);
#else
        return Value::makeBool(false);
#endif
    });
    env->define("screen", screen);
    env->define("display", screen);
    
    // Clipboard already defined above
    // Audio already defined above
    // Notification already defined above
}

// ==================== Definition / Type System module ====================
{
    auto mod = makeModule();
    
    // Global type registry: stores function signatures, type definitions, interfaces
    static std::unordered_map<std::string, ValuePtr> typeRegistry;
    static std::unordered_map<std::string, ValuePtr> funcDefs;
    static std::unordered_map<std::string, ValuePtr> interfaces;
    
    // define.function(name, {params: [{name, type, default?, description?}], returns: type, description: "..."})
    // Registers a function definition / signature for documentation & validation
    defFn(mod, "function", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        std::string name = args[0]->toString();
        funcDefs[name] = args[1]; // store the definition object
        return Value::makeBool(true);
    });
    
    // define.type(name, schema) - register a custom type / typedef
    // schema is an object: { fields: { name: "string", age: "int", ... }, description: "..." }
    defFn(mod, "type", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        typeRegistry[args[0]->toString()] = args[1];
        return Value::makeBool(true);
    });
    
    // define.interface(name, { methods: { methodName: { params: [...], returns: "type" }, ... } })
    defFn(mod, "interface", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        interfaces[args[0]->toString()] = args[1];
        return Value::makeBool(true);
    });
    
    // define.getFunction(name) - get a registered function definition
    defFn(mod, "getFunction", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        auto it = funcDefs.find(args[0]->toString());
        return it != funcDefs.end() ? it->second : Value::makeNull();
    });
    
    // define.getType(name) - get a registered type definition
    defFn(mod, "getType", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        auto it = typeRegistry.find(args[0]->toString());
        return it != typeRegistry.end() ? it->second : Value::makeNull();
    });
    
    // define.getInterface(name) - get a registered interface
    defFn(mod, "getInterface", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        auto it = interfaces.find(args[0]->toString());
        return it != interfaces.end() ? it->second : Value::makeNull();
    });
    
    // define.validate(value, typeName) - check if a value matches a type definition
    defFn(mod, "validate", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        ValuePtr val = args[0];
        std::string typeName = args[1]->toString();
        
        // Built-in type checks
        if (typeName == "string" || typeName == "str") return Value::makeBool(val->type == ValueType::STRING);
        if (typeName == "int" || typeName == "integer") return Value::makeBool(val->type == ValueType::INTEGER);
        if (typeName == "float" || typeName == "number" || typeName == "double") 
            return Value::makeBool(val->type == ValueType::FLOAT || val->type == ValueType::INTEGER);
        if (typeName == "bool" || typeName == "boolean") return Value::makeBool(val->type == ValueType::BOOLEAN);
        if (typeName == "array" || typeName == "list") return Value::makeBool(val->type == ValueType::ARRAY);
        if (typeName == "object" || typeName == "map") 
            return Value::makeBool(val->type == ValueType::OBJECT || val->type == ValueType::HASHMAP);
        if (typeName == "function" || typeName == "func" || typeName == "callable") 
            return Value::makeBool(val->type == ValueType::FUNCTION || val->type == ValueType::NATIVE_FUNCTION);
        if (typeName == "null" || typeName == "nil") return Value::makeBool(val->type == ValueType::NULL_VALUE);
        if (typeName == "any") return Value::makeBool(true);
        
        // Check against registered types
        auto it = typeRegistry.find(typeName);
        if (it != typeRegistry.end() && val->type == ValueType::OBJECT) {
            // Check that the object has all required fields from the type
            auto& schema = it->second;
            auto fieldsIt = schema->objectValue.find("fields");
            if (fieldsIt != schema->objectValue.end()) {
                // Schema format: { fields: { name: "type", ... } }
                for (auto& [fieldName, fieldType] : fieldsIt->second->objectValue) {
                    if (val->objectValue.find(fieldName) == val->objectValue.end()) {
                        return Value::makeBool(false);
                    }
                }
            } else {
                // Template format: { x: 0, y: 0, ... } — check all keys exist
                for (auto& [fieldName, _] : schema->objectValue) {
                    if (fieldName == "description") continue;
                    if (val->objectValue.find(fieldName) == val->objectValue.end()) {
                        return Value::makeBool(false);
                    }
                }
            }
            return Value::makeBool(true);
        }
        
        return Value::makeBool(false);
    });
    
    // define.implements(object, interfaceName) - check if object implements an interface
    defFn(mod, "implements", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        ValuePtr obj = args[0];
        auto it = interfaces.find(args[1]->toString());
        if (it == interfaces.end()) return Value::makeBool(false);
        
        auto methodsIt = it->second->objectValue.find("methods");
        if (methodsIt != it->second->objectValue.end()) {
            for (auto& [methodName, _] : methodsIt->second->objectValue) {
                auto objIt = obj->objectValue.find(methodName);
                if (objIt == obj->objectValue.end()) return Value::makeBool(false);
                if (objIt->second->type != ValueType::FUNCTION && 
                    objIt->second->type != ValueType::NATIVE_FUNCTION) return Value::makeBool(false);
            }
        }
        return Value::makeBool(true);
    });
    
    // define.describe(name) - get a human-readable description of a definition
    defFn(mod, "describe", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("No definition found");
        std::string name = args[0]->toString();
        
        // Check function defs
        auto fit = funcDefs.find(name);
        if (fit != funcDefs.end()) {
            std::string desc = "function " + name + "(";
            auto paramsIt = fit->second->objectValue.find("params");
            if (paramsIt != fit->second->objectValue.end() && paramsIt->second->type == ValueType::ARRAY) {
                for (size_t i = 0; i < paramsIt->second->arrayValue.size(); i++) {
                    if (i > 0) desc += ", ";
                    auto& p = paramsIt->second->arrayValue[i];
                    if (p->type == ValueType::OBJECT) {
                        auto nIt = p->objectValue.find("name");
                        auto tIt = p->objectValue.find("type");
                        if (nIt != p->objectValue.end()) desc += nIt->second->toString();
                        if (tIt != p->objectValue.end()) desc += ": " + tIt->second->toString();
                    } else {
                        desc += p->toString();
                    }
                }
            }
            desc += ")";
            auto retIt = fit->second->objectValue.find("returns");
            if (retIt != fit->second->objectValue.end()) desc += " -> " + retIt->second->toString();
            auto descIt = fit->second->objectValue.find("description");
            if (descIt != fit->second->objectValue.end()) desc += "\n  " + descIt->second->toString();
            return Value::makeString(desc);
        }
        
        // Check type defs
        auto tit = typeRegistry.find(name);
        if (tit != typeRegistry.end()) {
            std::string desc = "type " + name + " {\n";
            auto fieldsIt = tit->second->objectValue.find("fields");
            if (fieldsIt != tit->second->objectValue.end()) {
                for (auto& [fname, ftype] : fieldsIt->second->objectValue) {
                    desc += "  " + fname + ": " + ftype->toString() + "\n";
                }
            }
            desc += "}";
            return Value::makeString(desc);
        }
        
        // Check interfaces
        auto iit = interfaces.find(name);
        if (iit != interfaces.end()) {
            std::string desc = "interface " + name + " {\n";
            auto methodsIt = iit->second->objectValue.find("methods");
            if (methodsIt != iit->second->objectValue.end()) {
                for (auto& [mname, mdef] : methodsIt->second->objectValue) {
                    desc += "  " + mname + "()\n";
                }
            }
            desc += "}";
            return Value::makeString(desc);
        }
        
        return Value::makeString("No definition found for '" + name + "'");
    });
    
    // define.listAll() - list all registered definitions
    defFn(mod, "listAll", [](std::vector<ValuePtr>) -> ValuePtr {
        auto result = Value::makeObject();
        auto funcs = Value::makeArray();
        for (auto& [k, _] : funcDefs) funcs->arrayValue.push_back(Value::makeString(k));
        result->objectValue["functions"] = funcs;
        auto types = Value::makeArray();
        for (auto& [k, _] : typeRegistry) types->arrayValue.push_back(Value::makeString(k));
        result->objectValue["types"] = types;
        auto ifaces = Value::makeArray();
        for (auto& [k, _] : interfaces) ifaces->arrayValue.push_back(Value::makeString(k));
        result->objectValue["interfaces"] = ifaces;
        return result;
    });
    
    // define.typeof(value) - get the type name of a value
    defFn(mod, "typeof", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("none");
        switch (args[0]->type) {
            case ValueType::INTEGER: return Value::makeString("int");
            case ValueType::FLOAT: return Value::makeString("float");
            case ValueType::STRING: return Value::makeString("string");
            case ValueType::BOOLEAN: return Value::makeString("bool");
            case ValueType::ARRAY: return Value::makeString("array");
            case ValueType::OBJECT: return Value::makeString("object");
            case ValueType::HASHMAP: return Value::makeString("hashmap");
            case ValueType::FUNCTION: return Value::makeString("function");
            case ValueType::NATIVE_FUNCTION: return Value::makeString("native_function");
            case ValueType::CLASS: return Value::makeString("class");
            case ValueType::INSTANCE: return Value::makeString("instance");
            case ValueType::NULL_VALUE: return Value::makeString("null");
            default: return Value::makeString("none");
        }
    });
    
    // define.create(typeName, values?) — create an instance of a registered type
    defFn(mod, "create", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) throw std::runtime_error("define.create(typeName, values?) requires at least 1 arg");
        std::string typeName = args[0]->toString();
        auto it = typeRegistry.find(typeName);
        if (it == typeRegistry.end())
            throw std::runtime_error("define.create: unknown type '" + typeName + "'");
        
        auto instance = Value::makeObject();
        auto& schema = it->second;
        
        // Support both formats:
        //   Schema format: { fields: { name: "string", age: "int" } }
        //   Template format: { name: "default", age: 0 }
        auto fieldsIt = schema->objectValue.find("fields");
        if (fieldsIt != schema->objectValue.end() && fieldsIt->second->type == ValueType::OBJECT) {
            // Schema format — create default values based on type strings
            for (auto& [key, typeVal] : fieldsIt->second->objectValue) {
                std::string ft = typeVal->toString();
                if (ft == "int" || ft == "integer") instance->objectValue[key] = Value::makeInt(0);
                else if (ft == "float" || ft == "number" || ft == "double") instance->objectValue[key] = Value::makeFloat(0.0);
                else if (ft == "string" || ft == "str") instance->objectValue[key] = Value::makeString("");
                else if (ft == "bool" || ft == "boolean") instance->objectValue[key] = Value::makeBool(false);
                else if (ft == "array" || ft == "list") instance->objectValue[key] = Value::makeArray();
                else if (ft == "object" || ft == "map") instance->objectValue[key] = Value::makeObject();
                else instance->objectValue[key] = Value::makeNull();
            }
        } else {
            // Template format — clone all values from the schema directly
            for (auto& [key, val] : schema->objectValue) {
                if (key == "description") continue; // skip metadata
                if (val->type == ValueType::INTEGER) instance->objectValue[key] = Value::makeInt(val->toInt());
                else if (val->type == ValueType::FLOAT) instance->objectValue[key] = Value::makeFloat(val->floatValue);
                else if (val->type == ValueType::STRING) instance->objectValue[key] = Value::makeString(val->toString());
                else if (val->type == ValueType::BOOLEAN) instance->objectValue[key] = Value::makeBool(val->toBool());
                else instance->objectValue[key] = val;
            }
        }
        instance->objectValue["__type__"] = Value::makeString(typeName);
        
        // Override with provided values
        if (args.size() > 1 && args[1]->type == ValueType::OBJECT) {
            for (auto& [key, val] : args[1]->objectValue) {
                instance->objectValue[key] = val;
            }
        }
        return instance;
    });
    
    // define.is(value, typeName) — check if value is an instance of a type
    defFn(mod, "is", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("define.is(value, typeName) requires 2 args");
        std::string typeName = args[1]->toString();
        auto& val = args[0];
        
        // Check custom __type__ tag
        if (val->type == ValueType::OBJECT) {
            auto it = val->objectValue.find("__type__");
            if (it != val->objectValue.end() && it->second->toString() == typeName) 
                return Value::makeBool(true);
        }
        
        // Check primitive types
        if (typeName == "int" || typeName == "integer") return Value::makeBool(val->type == ValueType::INTEGER);
        if (typeName == "float" || typeName == "double") return Value::makeBool(val->type == ValueType::FLOAT);
        if (typeName == "string") return Value::makeBool(val->type == ValueType::STRING);
        if (typeName == "bool" || typeName == "boolean") return Value::makeBool(val->type == ValueType::BOOLEAN);
        if (typeName == "array") return Value::makeBool(val->type == ValueType::ARRAY);
        if (typeName == "object") return Value::makeBool(val->type == ValueType::OBJECT);
        if (typeName == "function") return Value::makeBool(val->type == ValueType::FUNCTION || val->type == ValueType::NATIVE_FUNCTION);
        if (typeName == "null") return Value::makeBool(val->type == ValueType::NULL_VALUE);
        return Value::makeBool(false);
    });
    
    // define.keys(typeName) — get field names of a type
    defFn(mod, "keys", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) throw std::runtime_error("define.keys(typeName) requires 1 arg");
        std::string typeName = args[0]->toString();
        auto it = typeRegistry.find(typeName);
        if (it == typeRegistry.end())
            throw std::runtime_error("define.keys: unknown type '" + typeName + "'");
        
        auto result = Value::makeArray();
        auto fieldsIt = it->second->objectValue.find("fields");
        if (fieldsIt != it->second->objectValue.end() && fieldsIt->second->type == ValueType::OBJECT) {
            for (auto& [key, val] : fieldsIt->second->objectValue)
                result->arrayValue.push_back(Value::makeString(key));
        } else {
            for (auto& [key, val] : it->second->objectValue) {
                if (key != "description") result->arrayValue.push_back(Value::makeString(key));
            }
        }
        return result;
    });
    
    env->define("define", mod);
    env->define("typedef", mod);
    env->define("types", mod);
}

// ==================== HTML module ====================
{
    auto mod = makeModule();
    
    // html.element(tag, attrs?, content?) - create HTML element string
    defFn(mod, "element", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string tag = args[0]->toString();
        std::string attrs = "";
        std::string content = "";
        if (args.size() >= 2 && args[1]->type == ValueType::OBJECT) {
            for (auto& [k, v] : args[1]->objectValue) {
                attrs += " " + k + "=\"" + v->toString() + "\"";
            }
        } else if (args.size() >= 2) {
            content = args[1]->toString();
        }
        if (args.size() >= 3) content = args[2]->toString();
        // Void elements
        static const std::set<std::string> voidTags = {"br","hr","img","input","meta","link","area","base","col","embed","source","track","wbr"};
        if (voidTags.count(tag)) {
            return Value::makeString("<" + tag + attrs + " />");
        }
        return Value::makeString("<" + tag + attrs + ">" + content + "</" + tag + ">");
    });
    
    // html.escape(str) - escape HTML special chars
    defFn(mod, "escape", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string s = args[0]->toString();
        std::string out;
        out.reserve(s.size() * 1.2);
        for (char c : s) {
            switch (c) {
                case '&': out += "&amp;"; break;
                case '<': out += "&lt;"; break;
                case '>': out += "&gt;"; break;
                case '"': out += "&quot;"; break;
                case '\'': out += "&#39;"; break;
                default: out += c;
            }
        }
        return Value::makeString(out);
    });
    
    // html.unescape(str)
    defFn(mod, "unescape", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string s = args[0]->toString();
        auto replaceAll = [](std::string& str, const std::string& from, const std::string& to) {
            size_t pos = 0;
            while (!from.empty() && (pos = str.find(from, pos)) != std::string::npos) {
                str.replace(pos, from.length(), to);
                pos += to.length();
            }
        };
        replaceAll(s, "&amp;", "&");
        replaceAll(s, "&lt;", "<");
        replaceAll(s, "&gt;", ">");
        replaceAll(s, "&quot;", "\"");
        replaceAll(s, "&#39;", "'");
        return Value::makeString(s);
    });
    
    // html.document(title, head?, body) - full HTML5 document
    defFn(mod, "document", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("<!DOCTYPE html><html><head></head><body></body></html>");
        std::string title = args[0]->toString();
        std::string head = "";
        std::string body = "";
        if (args.size() == 2) body = args[1]->toString();
        if (args.size() >= 3) { head = args[1]->toString(); body = args[2]->toString(); }
        return Value::makeString("<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n  <meta charset=\"UTF-8\">\n  <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n  <title>" + title + "</title>\n" + head + "\n</head>\n<body>\n" + body + "\n</body>\n</html>");
    });
    
    // html.tag(name) - shorthand: returns open+close tag pair
    defFn(mod, "tag", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string tag = args[0]->toString();
        auto result = Value::makeObject();
        result->objectValue["open"] = Value::makeString("<" + tag + ">");
        result->objectValue["close"] = Value::makeString("</" + tag + ">");
        return result;
    });
    
    // html.link(href, rel?) - create <link> element
    defFn(mod, "link", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string href = args[0]->toString();
        std::string rel = args.size() >= 2 ? args[1]->toString() : "stylesheet";
        return Value::makeString("<link rel=\"" + rel + "\" href=\"" + href + "\" />");
    });
    
    // html.script(src_or_code, isInline?) - create <script> element
    defFn(mod, "script", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string content = args[0]->toString();
        bool isInline = args.size() >= 2 && args[1]->toBool();
        if (isInline) {
            return Value::makeString("<script>\n" + content + "\n</script>");
        }
        return Value::makeString("<script src=\"" + content + "\"></script>");
    });
    
    // html.style(css) - create <style> element
    defFn(mod, "style", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("<style></style>");
        return Value::makeString("<style>\n" + args[0]->toString() + "\n</style>");
    });
    
    // html.img(src, alt?, attrs?) - create <img> element
    defFn(mod, "img", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string src = args[0]->toString();
        std::string alt = args.size() >= 2 ? args[1]->toString() : "";
        std::string extra = "";
        if (args.size() >= 3 && args[2]->type == ValueType::OBJECT) {
            for (auto& [k, v] : args[2]->objectValue) extra += " " + k + "=\"" + v->toString() + "\"";
        }
        return Value::makeString("<img src=\"" + src + "\" alt=\"" + alt + "\"" + extra + " />");
    });
    
    // html.a(href, text, attrs?) - create <a> element
    defFn(mod, "a", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string href = args[0]->toString();
        std::string text = args.size() >= 2 ? args[1]->toString() : href;
        std::string extra = "";
        if (args.size() >= 3 && args[2]->type == ValueType::OBJECT) {
            for (auto& [k, v] : args[2]->objectValue) extra += " " + k + "=\"" + v->toString() + "\"";
        }
        return Value::makeString("<a href=\"" + href + "\"" + extra + ">" + text + "</a>");
    });
    
    // html.list(items, ordered?) - create list from array
    defFn(mod, "list", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeString("");
        bool ordered = args.size() >= 2 && args[1]->toBool();
        std::string tag = ordered ? "ol" : "ul";
        std::string out = "<" + tag + ">\n";
        for (auto& item : args[0]->arrayValue) {
            out += "  <li>" + item->toString() + "</li>\n";
        }
        out += "</" + tag + ">";
        return Value::makeString(out);
    });
    
    // html.table(rows, headers?) - create table from 2D array
    defFn(mod, "table", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeString("");
        auto& rows = args[0]->arrayValue;
        bool hasHeaders = args.size() >= 2 && args[1]->toBool();
        std::string out = "<table>\n";
        for (size_t i = 0; i < rows.size(); i++) {
            if (rows[i]->type != ValueType::ARRAY) continue;
            std::string cellTag = (i == 0 && hasHeaders) ? "th" : "td";
            if (i == 0 && hasHeaders) out += "  <thead>\n";
            out += "  <tr>\n";
            for (auto& cell : rows[i]->arrayValue) {
                out += "    <" + cellTag + ">" + cell->toString() + "</" + cellTag + ">\n";
            }
            out += "  </tr>\n";
            if (i == 0 && hasHeaders) out += "  </thead>\n  <tbody>\n";
        }
        if (hasHeaders && rows.size() > 1) out += "  </tbody>\n";
        out += "</table>";
        return Value::makeString(out);
    });
    
    // html.form(action, method?, content) - create form
    defFn(mod, "form", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("<form></form>");
        std::string action = args[0]->toString();
        std::string method = args.size() >= 2 ? args[1]->toString() : "POST";
        std::string content = args.size() >= 3 ? args[2]->toString() : "";
        return Value::makeString("<form action=\"" + action + "\" method=\"" + method + "\">\n" + content + "\n</form>");
    });
    
    // html.input(type, name, attrs?) - create input element
    defFn(mod, "input", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("<input />");
        std::string type = args[0]->toString();
        std::string name = args.size() >= 2 ? args[1]->toString() : "";
        std::string extra = "";
        if (args.size() >= 3 && args[2]->type == ValueType::OBJECT) {
            for (auto& [k, v] : args[2]->objectValue) extra += " " + k + "=\"" + v->toString() + "\"";
        }
        return Value::makeString("<input type=\"" + type + "\" name=\"" + name + "\"" + extra + " />");
    });
    
    // html.meta(name, content) - create meta tag
    defFn(mod, "meta", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeString("");
        return Value::makeString("<meta name=\"" + args[0]->toString() + "\" content=\"" + args[1]->toString() + "\" />");
    });
    
    // html.template(tmpl, data) - simple template engine with {{key}} placeholders
    defFn(mod, "render", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return args.empty() ? Value::makeString("") : args[0];
        std::string tmpl = args[0]->toString();
        if (args[1]->type == ValueType::OBJECT) {
            for (auto& [k, v] : args[1]->objectValue) {
                std::string placeholder = "{{" + k + "}}";
                size_t pos = 0;
                const std::string val_ = v->toString();
                while ((pos = tmpl.find(placeholder, pos)) != std::string::npos) {
                    tmpl.replace(pos, placeholder.size(), val_);
                    pos += val_.size();   // never re-scan the inserted text
                }
            }
        }
        return Value::makeString(tmpl);
    });
    
    // html.doctype() - just the doctype
    defFn(mod, "doctype", [](std::vector<ValuePtr>) -> ValuePtr {
        return Value::makeString("<!DOCTYPE html>");
    });
    
    // html.comment(text) - HTML comment
    defFn(mod, "comment", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("<!-- -->");
        return Value::makeString("<!-- " + args[0]->toString() + " -->");
    });
    
    // html.attrs(obj) - convert object to attribute string
    defFn(mod, "attrs", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::OBJECT) return Value::makeString("");
        std::string out;
        for (auto& [k, v] : args[0]->objectValue) {
            out += " " + k + "=\"" + v->toString() + "\"";
        }
        return Value::makeString(out);
    });
    
    // html.codeblock(htmlCode) - Write HTML to temp file and open in default browser
    defFn(mod, "codeblock", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(false);
        std::string html = args[0]->toString();
        std::string title = args.size() > 1 ? args[1]->toString() : "Versscript HTML";
#ifdef _WIN32
        std::string tempPath = std::filesystem::temp_directory_path().string() + "\\versscript_codeblock.html";
#else
        std::string tempPath = "/tmp/versscript_codeblock.html";
#endif
        std::ofstream f(tempPath);
        if (!f.is_open()) return Value::makeBool(false);
        // Wrap in HTML document if not already
        if (html.find("<html") == std::string::npos && html.find("<!DOCTYPE") == std::string::npos) {
            f << "<!DOCTYPE html><html><head><meta charset='utf-8'><title>" << title
              << "</title></head><body>" << html << "</body></html>";
        } else {
            f << html;
        }
        f.close();
#ifdef _WIN32
        std::string cmd = "start \"\" \"" + tempPath + "\"";
        std::system(cmd.c_str());
#else
        std::system(("xdg-open " + tempPath + " 2>/dev/null || open " + tempPath).c_str());
#endif
        return Value::makeBool(true);
    });
    
    env->define("html", mod);
}

// ==================== CSS module ====================
{
    auto mod = makeModule();
    
    // css.rule(selector, properties) - create a CSS rule
    defFn(mod, "rule", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2 || args[1]->type != ValueType::OBJECT) return Value::makeString("");
        std::string selector = args[0]->toString();
        std::string out = selector + " {\n";
        for (auto& [k, v] : args[1]->objectValue) {
            // Convert camelCase to kebab-case
            std::string prop;
            for (char c : k) {
                if (std::isupper(c)) { prop += '-'; prop += (char)std::tolower(c); }
                else prop += c;
            }
            out += "  " + prop + ": " + v->toString() + ";\n";
        }
        out += "}";
        return Value::makeString(out);
    });
    
    // css.build(rules) - combine multiple rules into stylesheet
    defFn(mod, "build", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::ARRAY) return Value::makeString("");
        std::string out;
        for (auto& rule : args[0]->arrayValue) {
            out += rule->toString() + "\n\n";
        }
        return Value::makeString(out);
    });
    
    // css.media(query, rules) - create media query
    defFn(mod, "media", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeString("");
        std::string query = args[0]->toString();
        std::string content = args[1]->toString();
        return Value::makeString("@media " + query + " {\n" + content + "\n}");
    });
    
    // css.keyframes(name, frames) - create keyframes animation
    defFn(mod, "keyframes", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2 || args[1]->type != ValueType::OBJECT) return Value::makeString("");
        std::string name = args[0]->toString();
        std::string out = "@keyframes " + name + " {\n";
        for (auto& [step, props] : args[1]->objectValue) {
            out += "  " + step + " {\n";
            if (props->type == ValueType::OBJECT) {
                for (auto& [k, v] : props->objectValue) {
                    std::string prop;
                    for (char c : k) {
                        if (std::isupper(c)) { prop += '-'; prop += (char)std::tolower(c); }
                        else prop += c;
                    }
                    out += "    " + prop + ": " + v->toString() + ";\n";
                }
            }
            out += "  }\n";
        }
        out += "}";
        return Value::makeString(out);
    });
    
    // css.var(name, value?) - CSS custom property (set or get)
    defFn(mod, "var", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string name = args[0]->toString();
        if (!name.empty() && name.substr(0, 2) != "--") name = "--" + name;
        if (args.size() >= 2) {
            return Value::makeString(name + ": " + args[1]->toString() + ";");
        }
        return Value::makeString("var(" + name + ")");
    });
    
    // css.inline(properties) - inline style string
    defFn(mod, "inline", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->type != ValueType::OBJECT) return Value::makeString("");
        std::string out;
        for (auto& [k, v] : args[0]->objectValue) {
            std::string prop;
            for (char c : k) {
                if (std::isupper(c)) { prop += '-'; prop += (char)std::tolower(c); }
                else prop += c;
            }
            if (!out.empty()) out += " ";
            out += prop + ": " + v->toString() + ";";
        }
        return Value::makeString(out);
    });
    
    // css.import(url) - @import statement
    defFn(mod, "import", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        return Value::makeString("@import url('" + args[0]->toString() + "');");
    });
    
    // css.fontFace(family, src, props?) - @font-face rule
    defFn(mod, "fontFace", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeString("");
        std::string out = "@font-face {\n  font-family: '" + args[0]->toString() + "';\n  src: url('" + args[1]->toString() + "');\n";
        if (args.size() >= 3 && args[2]->type == ValueType::OBJECT) {
            for (auto& [k, v] : args[2]->objectValue) {
                std::string prop;
                for (char c : k) {
                    if (std::isupper(c)) { prop += '-'; prop += (char)std::tolower(c); }
                    else prop += c;
                }
                out += "  " + prop + ": " + v->toString() + ";\n";
            }
        }
        out += "}";
        return Value::makeString(out);
    });
    
    // css.gradient(type, ...colors) - gradient string
    defFn(mod, "gradient", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeString("");
        std::string type = args[0]->toString();  // "linear", "radial"
        std::string colors;
        for (size_t i = 1; i < args.size(); i++) {
            if (i > 1) colors += ", ";
            colors += args[i]->toString();
        }
        return Value::makeString(type + "-gradient(" + colors + ")");
    });
    
    // css.rgba(r, g, b, a?) - rgba color string
    defFn(mod, "rgba", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 3) return Value::makeString("");
        int r = (int)args[0]->toNumber();
        int g = (int)args[1]->toNumber();
        int b = (int)args[2]->toNumber();
        if (args.size() >= 4) {
            double a = args[3]->toNumber();
            return Value::makeString("rgba(" + std::to_string(r) + ", " + std::to_string(g) + ", " + std::to_string(b) + ", " + std::to_string(a) + ")");
        }
        return Value::makeString("rgb(" + std::to_string(r) + ", " + std::to_string(g) + ", " + std::to_string(b) + ")");
    });
    
    // css.hsl(h, s, l, a?) - hsl color string
    defFn(mod, "hsl", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 3) return Value::makeString("");
        int h = (int)args[0]->toNumber();
        int s = (int)args[1]->toNumber();
        int l = (int)args[2]->toNumber();
        if (args.size() >= 4) {
            double a = args[3]->toNumber();
            return Value::makeString("hsla(" + std::to_string(h) + ", " + std::to_string(s) + "%, " + std::to_string(l) + "%, " + std::to_string(a) + ")");
        }
        return Value::makeString("hsl(" + std::to_string(h) + ", " + std::to_string(s) + "%, " + std::to_string(l) + "%)");
    });
    
    // css.minify(css) - basic CSS minification
    defFn(mod, "minify", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string css = args[0]->toString();
        std::string out;
        out.reserve(css.size());
        bool inComment = false;
        for (size_t i = 0; i < css.size(); i++) {
            if (!inComment && i + 1 < css.size() && css[i] == '/' && css[i+1] == '*') { inComment = true; i++; continue; }
            if (inComment && i + 1 < css.size() && css[i] == '*' && css[i+1] == '/') { inComment = false; i++; continue; }
            if (inComment) continue;
            if (css[i] == '\n' || css[i] == '\r') continue;
            if (css[i] == ' ' && !out.empty() && (out.back() == '{' || out.back() == '}' || out.back() == ';' || out.back() == ':' || out.back() == ',')) continue;
            if (css[i] == ' ' && i + 1 < css.size() && (css[i+1] == '{' || css[i+1] == '}' || css[i+1] == ';')) continue;
            out += css[i];
        }
        return Value::makeString(out);
    });
    
    // css.codeblock(cssCode) - Wrap CSS in HTML and open in browser to preview
    defFn(mod, "codeblock", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(false);
        std::string css = args[0]->toString();
        std::string title = args.size() > 1 ? args[1]->toString() : "Versscript CSS Preview";
        std::string bodyHtml = args.size() > 2 ? args[2]->toString() : "<div class='preview'>CSS Preview</div>";
#ifdef _WIN32
        std::string tempPath = std::filesystem::temp_directory_path().string() + "\\versscript_css_preview.html";
#else
        std::string tempPath = "/tmp/versscript_css_preview.html";
#endif
        std::ofstream f(tempPath);
        if (!f.is_open()) return Value::makeBool(false);
        f << "<!DOCTYPE html><html><head><meta charset='utf-8'><title>" << title
          << "</title><style>" << css << "</style></head><body>" << bodyHtml << "</body></html>";
        f.close();
#ifdef _WIN32
        std::string cmd = "start \"\" \"" + tempPath + "\"";
        std::system(cmd.c_str());
#else
        std::system(("xdg-open " + tempPath + " 2>/dev/null || open " + tempPath).c_str());
#endif
        return Value::makeBool(true);
    });
    
    env->define("css", mod);
}

// ==================== JavaScript module ====================
{
    auto mod = makeModule();
    
    // js.function(name, params, body) - create JS function string
    defFn(mod, "function", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string name = args[0]->toString();
        std::string params = args.size() >= 2 ? args[1]->toString() : "";
        std::string body = args.size() >= 3 ? args[2]->toString() : "";
        return Value::makeString("function " + name + "(" + params + ") {\n" + body + "\n}");
    });
    
    // js.arrow(params, body) - arrow function
    defFn(mod, "arrow", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string params = args.size() >= 1 ? args[0]->toString() : "";
        std::string body = args.size() >= 2 ? args[1]->toString() : "";
        return Value::makeString("(" + params + ") => {\n" + body + "\n}");
    });
    
    // js.var(name, value) - variable declaration
    defFn(mod, "var", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string name = args[0]->toString();
        std::string value = args.size() >= 2 ? args[1]->toString() : "undefined";
        return Value::makeString("let " + name + " = " + value + ";");
    });
    
    // js.const(name, value) - const declaration
    defFn(mod, "constant", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string name = args[0]->toString();
        std::string value = args.size() >= 2 ? args[1]->toString() : "undefined";
        return Value::makeString("const " + name + " = " + value + ";");
    });
    
    // js.addEventListener(element, event, handler) - event listener code
    defFn(mod, "addEventListener", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 3) return Value::makeString("");
        std::string elem = args[0]->toString();
        std::string event = args[1]->toString();
        std::string handler = args[2]->toString();
        return Value::makeString(elem + ".addEventListener('" + event + "', " + handler + ");");
    });
    
    // js.querySelector(selector) - querySelector code
    defFn(mod, "querySelector", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        return Value::makeString("document.querySelector('" + args[0]->toString() + "')");
    });
    
    // js.querySelectorAll(selector) - querySelectorAll code
    defFn(mod, "querySelectorAll", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        return Value::makeString("document.querySelectorAll('" + args[0]->toString() + "')");
    });
    
    // js.getElementById(id) - getElementById code
    defFn(mod, "getElementById", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        return Value::makeString("document.getElementById('" + args[0]->toString() + "')");
    });
    
    // js.fetch(url, options?) - fetch API call
    defFn(mod, "fetch", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string url = args[0]->toString();
        if (args.size() >= 2 && args[1]->type == ValueType::OBJECT) {
            std::string opts = "{";
            bool first = true;
            for (auto& [k, v] : args[1]->objectValue) {
                if (!first) opts += ", ";
                opts += k + ": '" + v->toString() + "'";
                first = false;
            }
            opts += "}";
            return Value::makeString("fetch('" + url + "', " + opts + ")");
        }
        return Value::makeString("fetch('" + url + "')");
    });
    
    // js.console(method, msg) - console.log/warn/error
    defFn(mod, "console", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string method = args.size() >= 1 ? args[0]->toString() : "log";
        std::string msg = args.size() >= 2 ? args[1]->toString() : "";
        return Value::makeString("console." + method + "('" + msg + "');");
    });
    
    // js.class(name, body) - ES6 class
    defFn(mod, "class", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string name = args[0]->toString();
        std::string body = args.size() >= 2 ? args[1]->toString() : "";
        return Value::makeString("class " + name + " {\n" + body + "\n}");
    });
    
    // js.iife(body) - immediately invoked function expression
    defFn(mod, "iife", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string body = args.size() >= 1 ? args[0]->toString() : "";
        return Value::makeString("(function() {\n" + body + "\n})();");
    });
    
    // js.domReady(code) - DOMContentLoaded wrapper
    defFn(mod, "domReady", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string code = args.size() >= 1 ? args[0]->toString() : "";
        return Value::makeString("document.addEventListener('DOMContentLoaded', function() {\n" + code + "\n});");
    });
    
    // js.stringify(value) - JSON.stringify
    defFn(mod, "stringify", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("JSON.stringify(null)");
        return Value::makeString("JSON.stringify(" + args[0]->toString() + ")");
    });
    
    // js.import(module) - ES module import statement
    defFn(mod, "import", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        return Value::makeString("import '" + args[0]->toString() + "';");
    });
    
    // js.export(name) - ES module export
    defFn(mod, "export", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        return Value::makeString("export { " + args[0]->toString() + " };");
    });
    
    // js.async(name, params, body) - async function
    defFn(mod, "async", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string name = args.size() >= 1 ? args[0]->toString() : "";
        std::string params = args.size() >= 2 ? args[1]->toString() : "";
        std::string body = args.size() >= 3 ? args[2]->toString() : "";
        return Value::makeString("async function " + name + "(" + params + ") {\n" + body + "\n}");
    });
    
    // js.minify(code) - basic JS minifier
    defFn(mod, "minify", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string code = args[0]->toString();
        std::string out;
        out.reserve(code.size());
        bool inString = false;
        char stringChar = 0;
        bool lineComment = false;
        bool blockComment = false;
        for (size_t i = 0; i < code.size(); i++) {
            if (lineComment) { if (code[i] == '\n') lineComment = false; continue; }
            if (blockComment) { if (code[i] == '*' && i + 1 < code.size() && code[i+1] == '/') { blockComment = false; i++; } continue; }
            if (inString) { out += code[i]; if (code[i] == stringChar && (i == 0 || code[i-1] != '\\')) inString = false; continue; }
            if (code[i] == '\'' || code[i] == '"' || code[i] == '`') { inString = true; stringChar = code[i]; out += code[i]; continue; }
            if (code[i] == '/' && i + 1 < code.size() && code[i+1] == '/') { lineComment = true; i++; continue; }
            if (code[i] == '/' && i + 1 < code.size() && code[i+1] == '*') { blockComment = true; i++; continue; }
            if (code[i] == '\n' || code[i] == '\r') { if (!out.empty() && out.back() != ' ' && out.back() != '\n') out += ' '; continue; }
            if (code[i] == ' ' || code[i] == '\t') {
                if (!out.empty() && out.back() != ' ' && out.back() != '{' && out.back() != '}' && out.back() != ';' && out.back() != '(' && out.back() != ')') out += ' ';
                continue;
            }
            out += code[i];
        }
        return Value::makeString(out);
    });
    
    // js.codeblock(jsCode) - Execute JavaScript using Node.js or open in browser
    defFn(mod, "codeblock", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        std::string code = args[0]->toString();
        std::string mode = args.size() > 1 ? args[1]->toString() : "node";
        
        if (mode == "browser") {
            // Wrap in HTML and open in browser
#ifdef _WIN32
            std::string tempPath = std::filesystem::temp_directory_path().string() + "\\versscript_js_run.html";
#else
            std::string tempPath = "/tmp/versscript_js_run.html";
#endif
            std::ofstream f(tempPath);
            if (!f.is_open()) return Value::makeNull();
            f << "<!DOCTYPE html><html><head><meta charset='utf-8'><title>Versscript JS</title></head>"
              << "<body><pre id='output'></pre><script>"
              << "const _origLog=console.log;console.log=function(){const o=document.getElementById('output');"
              << "o.textContent+=[...arguments].join(' ')+'\\n';_origLog.apply(console,arguments);};\n"
              << code << "</script></body></html>";
            f.close();
#ifdef _WIN32
            std::string cmd = "start \"\" \"" + tempPath + "\"";
            std::system(cmd.c_str());
#else
            std::system(("xdg-open " + tempPath + " 2>/dev/null || open " + tempPath).c_str());
#endif
            return Value::makeString("opened in browser");
        }
        
        // Default: run with Node.js
#ifdef _WIN32
        std::string tempPath = std::filesystem::temp_directory_path().string() + "\\versscript_js_run.js";
#else
        std::string tempPath = "/tmp/versscript_js_run.js";
#endif
        std::ofstream f(tempPath);
        if (!f.is_open()) return Value::makeNull();
        f << code;
        f.close();
        
        std::string runCmd = "node \"" + tempPath + "\" 2>&1";
        std::array<char, 256> buffer;
        std::string result;
#ifdef _WIN32
        FILE* pipe = _popen(runCmd.c_str(), "r");
#else
        FILE* pipe = popen(runCmd.c_str(), "r");
#endif
        if (!pipe) return Value::makeString("Error: Node.js not found. Install Node.js or use js.codeblock(code, \"browser\")");
        while (fgets(buffer.data(), (int)buffer.size(), pipe) != nullptr) {
            result += buffer.data();
        }
#ifdef _WIN32
        int exitCode = _pclose(pipe);
#else
        int exitCode = pclose(pipe);
#endif
        // Clean up trailing newline
        while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
        
        if (exitCode != 0 && result.find("is not recognized") != std::string::npos) {
            return Value::makeString("Error: Node.js not found. Install Node.js or use js.codeblock(code, \"browser\")");
        }
        return Value::makeString(result);
    });
    
    env->define("js", mod);
    env->define("javascript", mod);
}

// ==================== CPP module (C++ native module loader) ====================
{
    auto mod = makeModule();
    
    // cpp.compile(source, output) - compile C++ source file
    defFn(mod, "compile", [permRt](std::vector<ValuePtr> args) -> ValuePtr {
        if (permRt) permRt->permissions().check("process.exec");
        if (args.size() < 2) return Value::makeBool(false);
        std::string source = args[0]->toString();
        std::string output = args[1]->toString();
        std::string flags = args.size() >= 3 ? args[1]->toString() : "";
#ifdef _WIN32
        std::string cmd = "cl /std:c++20 /EHsc /LD \"" + source + "\" /Fe:\"" + output + "\" " + flags + " 2>&1";
#else
        std::string cmd = "g++ -std=c++20 -shared -fPIC -o \"" + output + "\" \"" + source + "\" " + flags + " 2>&1";
#endif
        std::array<char, 256> buffer;
        std::string result;
        FILE* pipe = _popen(cmd.c_str(), "r");
        if (!pipe) return Value::makeBool(false);
        while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) result += buffer.data();
        int code = _pclose(pipe);
        auto res = Value::makeObject();
        res->objectValue["success"] = Value::makeBool(code == 0);
        res->objectValue["output"] = Value::makeString(result);
        return res;
    });
    
    // cpp.load(dllPath) - load a shared library
    defFn(mod, "load", [permRt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        std::string path = args[0]->toString();
        {   // a .vtile file may load its own compiled verslang part; anything else needs `cpp`
            std::error_code tec;
            const std::string& own = vtileTrustedDll();
            bool isOwn = !own.empty() && std::filesystem::exists(path, tec) &&
                         std::filesystem::equivalent(path, own, tec);
            if (!isOwn && permRt) permRt->permissions().check("cpp");
        }
#ifdef _WIN32
        HMODULE lib = LoadLibraryA(path.c_str());
        if (!lib) {
            auto err = Value::makeObject();
            err->objectValue["error"] = Value::makeString("Failed to load: " + path);
            err->objectValue["code"] = Value::makeInt(GetLastError());
            return err;
        }
        auto handle = Value::makeObject();
        handle->objectValue["_handle"] = Value::makeInt(reinterpret_cast<int64_t>(lib));
        handle->objectValue["path"] = Value::makeString(path);
        handle->objectValue["loaded"] = Value::makeBool(true);
        return handle;
#else
        return Value::makeString("cpp.load: not supported on this platform yet");
#endif
    });
    
    // cpp.call(handle, funcName, ...args) - call exported function from DLL
    defFn(mod, "call", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
#ifdef _WIN32
        auto handle = args[0];
        if (handle->type != ValueType::OBJECT || handle->objectValue.find("_handle") == handle->objectValue.end()) {
            return Value::makeString("Error: invalid library handle");
        }
        HMODULE lib = reinterpret_cast<HMODULE>(handle->objectValue["_handle"]->toInt());
        std::string funcName = args[1]->toString();
        
        // Get function pointer - expects signature: const char* funcName(const char* jsonArgs)
        typedef const char* (*VersFunc)(const char*);
        VersFunc fn = (VersFunc)GetProcAddress(lib, funcName.c_str());
        if (!fn) {
            return Value::makeString("Error: function '" + funcName + "' not found in library");
        }
        
        // Serialize arguments as simple JSON-like string
        std::string jsonArgs = "[";
        for (size_t i = 2; i < args.size(); i++) {
            if (i > 2) jsonArgs += ",";
            jsonArgs += "\"";
            for (char c : args[i]->toString()) {          // JSON string escapes
                switch (c) {
                    case '"':  jsonArgs += "\\\""; break;
                    case '\\': jsonArgs += "\\\\"; break;
                    case '\n': jsonArgs += "\\n"; break;
                    case '\r': jsonArgs += "\\r"; break;
                    case '\t': jsonArgs += "\\t"; break;
                    default:   jsonArgs += c;
                }
            }
            jsonArgs += "\"";
        }
        jsonArgs += "]";
        
        const char* result = fn(jsonArgs.c_str());
        return Value::makeString(result ? result : "");
#else
        return Value::makeString("cpp.call: not supported on this platform yet");
#endif
    });
    
    // cpp.unload(handle) - unload a shared library
    defFn(mod, "unload", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(false);
#ifdef _WIN32
        auto handle = args[0];
        if (handle->type != ValueType::OBJECT || handle->objectValue.find("_handle") == handle->objectValue.end()) {
            return Value::makeBool(false);
        }
        HMODULE lib = reinterpret_cast<HMODULE>(handle->objectValue["_handle"]->toInt());
        return Value::makeBool(FreeLibrary(lib) != 0);
#else
        return Value::makeBool(false);
#endif
    });
    
    // cpp.hasFunction(handle, name) - check if DLL exports a function
    defFn(mod, "hasFunction", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
#ifdef _WIN32
        auto handle = args[0];
        if (handle->type != ValueType::OBJECT || handle->objectValue.find("_handle") == handle->objectValue.end()) {
            return Value::makeBool(false);
        }
        HMODULE lib = reinterpret_cast<HMODULE>(handle->objectValue["_handle"]->toInt());
        return Value::makeBool(GetProcAddress(lib, args[1]->toString().c_str()) != nullptr);
#else
        return Value::makeBool(false);
#endif
    });
    
    // cpp.generate(funcName, returnType, params, body) - generate C++ source code
    defFn(mod, "generate", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 4) return Value::makeString("");
        std::string funcName = args[0]->toString();
        std::string returnType = args[1]->toString();
        std::string params = args[2]->toString();
        std::string body = args[3]->toString();
        std::string code = "#include <cstring>\n\nextern \"C\" {\n\n__declspec(dllexport) " + returnType + " " + funcName + "(" + params + ") {\n" + body + "\n}\n\n}\n";
        return Value::makeString(code);
    });
    
    // cpp.template() - returns boilerplate for a Versscript-compatible C++ module
    defFn(mod, "boilerplate", [](std::vector<ValuePtr>) -> ValuePtr {
        return Value::makeString(
            "#include <cstring>\n"
            "#include <string>\n"
            "#include <sstream>\n\n"
            "extern \"C\" {\n\n"
            "// Export functions for use with cpp.call(handle, \"funcName\", ...args)\n"
            "// Signature: const char* funcName(const char* jsonArgs)\n"
            "// Return value is a string that Versscript will receive.\n\n"
            "__declspec(dllexport) const char* hello(const char* args) {\n"
            "    static std::string result = \"Hello from C++!\";\n"
            "    return result.c_str();\n"
            "}\n\n"
            "__declspec(dllexport) const char* add(const char* args) {\n"
            "    // Parse simple JSON array args like [\"1\",\"2\"]\n"
            "    // For real code, use a JSON library\n"
            "    std::string s(args);\n"
            "    // Simple extraction of two numbers\n"
            "    int a = 0, b = 0;\n"
            "    sscanf(args, \"[\\\"%d\\\",\\\"%d\\\"]\", &a, &b);\n"
            "    static std::string result;\n"
            "    result = std::to_string(a + b);\n"
            "    return result.c_str();\n"
            "}\n\n"
            "}\n"
        );
    });
    
    // cpp.codeblock(cppCode) - Compile and run C++ code using available compiler
    defFn(mod, "codeblock", [permRt](std::vector<ValuePtr> args) -> ValuePtr {
        if (permRt) permRt->permissions().check("process.exec");
        if (args.empty()) return Value::makeNull();
        std::string code = args[0]->toString();
        std::string compilerFlags = args.size() > 1 ? args[1]->toString() : "";
        
#ifdef _WIN32
        std::string tempDir = std::filesystem::temp_directory_path().string();
        std::string srcPath = tempDir + "\\versscript_cpp_run.cpp";
        std::string exePath = tempDir + "\\versscript_cpp_run.exe";
#else
        std::string srcPath = "/tmp/versscript_cpp_run.cpp";
        std::string exePath = "/tmp/versscript_cpp_run";
#endif
        // Write source
        std::ofstream f(srcPath);
        if (!f.is_open()) return Value::makeString("Error: Cannot create temp file");
        f << code;
        f.close();
        
        // Try compilers in order: cl (MSVC), g++, clang++
        std::string compileCmd;
        std::string compileResult;
        bool compiled = false;
        
#ifdef _WIN32
        // Try g++ first (simpler invocation), then cl
        std::vector<std::string> compilers = {
            "g++ -std=c++20 -o \"" + exePath + "\" \"" + srcPath + "\" " + compilerFlags + " 2>&1",
            "clang++ -std=c++20 -o \"" + exePath + "\" \"" + srcPath + "\" " + compilerFlags + " 2>&1",
        };
#else
        std::vector<std::string> compilers = {
            "g++ -std=c++20 -o \"" + exePath + "\" \"" + srcPath + "\" " + compilerFlags + " 2>&1",
            "clang++ -std=c++20 -o \"" + exePath + "\" \"" + srcPath + "\" " + compilerFlags + " 2>&1",
        };
#endif
        
        for (auto& cmd : compilers) {
            std::array<char, 256> buffer;
            compileResult = "";
#ifdef _WIN32
            FILE* pipe = _popen(cmd.c_str(), "r");
#else
            FILE* pipe = popen(cmd.c_str(), "r");
#endif
            if (!pipe) continue;
            while (fgets(buffer.data(), (int)buffer.size(), pipe) != nullptr) {
                compileResult += buffer.data();
            }
#ifdef _WIN32
            int exitCode = _pclose(pipe);
#else
            int exitCode = pclose(pipe);
#endif
            if (exitCode == 0) { compiled = true; break; }
        }
        
        if (!compiled) {
            return Value::makeString("Compile error: " + compileResult + "\nMake sure g++, clang++, or cl.exe is in your PATH.");
        }
        
        // Run the compiled executable
        std::string runCmd = "\"" + exePath + "\" 2>&1";
        std::array<char, 256> buffer;
        std::string result;
#ifdef _WIN32
        FILE* pipe = _popen(runCmd.c_str(), "r");
#else
        FILE* pipe = popen(runCmd.c_str(), "r");
#endif
        if (!pipe) return Value::makeString("Error: Cannot run compiled program");
        while (fgets(buffer.data(), (int)buffer.size(), pipe) != nullptr) {
            result += buffer.data();
        }
#ifdef _WIN32
        _pclose(pipe);
#else
        pclose(pipe);
#endif
        while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
        
        // Cleanup
        std::filesystem::remove(srcPath);
        std::filesystem::remove(exePath);
        
        return Value::makeString(result);
    });
    
    env->define("cpp", mod);
    env->define("native", mod);
}

} // end registerExtendedModules

} // namespace versscript
