// install_core.h - the install engine shared by both installer front ends:
//   installer.cpp   classic look (hand-drawn Win32 window)
//   qt/main.cpp     Qt 6 Widgets look
// The engine decides what is copied and which registry keys are written; a
// front end only collects Options and shows the progress messages it reports.
// Product strings (name, exe, extensions) come from product.h.
#pragma once

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cwctype>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "payload.h"
#include "product.h"

#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "user32.lib")

namespace inst {
namespace fs = std::filesystem;

// What to install. The front ends fill this in from their pages.
struct Options {
    std::wstring installDir = L"C:\\Program Files\\" P_NAME;
    std::wstring sourceDir;          // folder with build\<exe>, docs\, modules\ ...
    bool fromZip = false;            // install from a release ZIP instead of sourceDir
    std::wstring zipPath;

    bool language = true;            // the compiler / runtime itself (required)
    bool examples = true;
    bool docs = true;                // docs\ and the offline docs site (modules\@docs\...)
    bool vscode = true;              // only used when VS Code was detected
    bool addToPath = true;
    bool fileAssoc = true;
    bool startMenu = true;
    bool desktop = false;
};

// Progress callback: percent 0..100 and a one-line message. Messages start with
// one of the marks below so a front end can colour them.
using Report = std::function<void(int percent, const std::wstring& message)>;
inline const std::wstring kOk = L"\x2714  ", kWarn = L"\x26A0  ", kFail = L"\x2716  ";

// ───────────────────────── environment ─────────────────────────

inline bool IsAdmin() {
    BOOL isAdmin = FALSE;
    PSID adminGroup = nullptr;
    SID_IDENTIFIER_AUTHORITY ntAuth = SECURITY_NT_AUTHORITY;
    if (AllocateAndInitializeSid(&ntAuth, 2, SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS,
                                 0, 0, 0, 0, 0, 0, &adminGroup)) {
        CheckTokenMembership(nullptr, adminGroup, &isAdmin);
        FreeSid(adminGroup);
    }
    return isAdmin != FALSE;
}

inline std::wstring SelfPath() {
    wchar_t buf[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    return buf;
}

// Start this program again with administrator rights (UAC prompt). Returns false if refused.
inline bool RelaunchAsAdmin(const std::wstring& args = L"") {
    std::wstring self = SelfPath();
    auto r = (INT_PTR)ShellExecuteW(nullptr, L"runas", self.c_str(), args.empty() ? nullptr : args.c_str(),
                                    nullptr, SW_SHOWNORMAL);
    return r > 32;
}

// The folder that holds build\<exe>: the setup's own folder, or its parent when
// the setup sits in the repository's installer\ folder.
// Folder an embedded payload was unpacked to; removed again when setup exits.
inline fs::path& UnpackedDir() {
    static fs::path dir;
    return dir;
}

// Where the files to install come from, in this order:
//   1. --source <dir> on the command line (the Qt wrapper passes it),
//   2. a payload packed onto this exe (single-file setup): unpacked to %TEMP%,
//   3. a repository checkout around the setup (build\<exe> nearby).
inline std::wstring DetectSourceDir() {
    int argc = 0;
    if (LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc)) {
        std::wstring src;
        for (int i = 1; i + 1 < argc; ++i) if (std::wstring(argv[i]) == L"--source") src = argv[i + 1];
        LocalFree(argv);
        if (!src.empty()) return src;
    }
    std::error_code ec;
    if (UnpackedDir().empty() && pak::HasPrefix(SelfPath(), "payload/")) {
        wchar_t tmp[MAX_PATH] = {};
        GetTempPathW(MAX_PATH, tmp);
        fs::path work = fs::path(tmp) / (std::wstring(P_NAME) + L"Setup-" + std::to_wstring(GetCurrentProcessId()));
        fs::remove_all(work, ec);
        if (pak::Extract(SelfPath(), "payload/", work)) {
            UnpackedDir() = work;
            std::atexit([] { std::error_code e; fs::remove_all(UnpackedDir(), e); });
        }
    }
    if (!UnpackedDir().empty()) return UnpackedDir().wstring();
    fs::path start = fs::path(SelfPath()).parent_path(), dir = start;
    for (int up = 0; up < 4; ++up, dir = dir.parent_path())   // installer\dist-qt\ is two levels down
        if (fs::exists(dir / L"build" / P_EXE, ec)) return dir.wstring();
    return start.wstring();
}

// A Qt build of the setup needs the Qt DLLs next to it.
inline bool SetupIsQt() {
    std::error_code ec;
    return fs::exists(fs::path(SelfPath()).parent_path() / L"Qt6Core.dll", ec);
}

// Where the kept copy of the setup program lives inside the install folder.
inline fs::path KeptSetup(const fs::path& installDir) {
    return SetupIsQt() ? installDir / L"setup" / fs::path(SelfPath()).filename() : installDir / P_SETUP_EXE;
}

// Delete a file or folder tree at the next restart (for files that are in use).
inline void DeleteAtReboot(const fs::path& p) {
    std::error_code ec;
    if (fs::is_directory(p, ec)) {
        for (auto& e : fs::directory_iterator(p, ec)) DeleteAtReboot(e.path());   // children first
        fs::remove(p, ec);
        if (ec) MoveFileExW(p.wstring().c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
    } else {
        fs::remove(p, ec);
        if (ec) MoveFileExW(p.wstring().c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
    }
}

inline bool DetectExistingInstall(std::wstring& dir, std::wstring& version) {
    HKEY hKey;
    std::wstring key = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\" P_NAME;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, key.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS) return false;
    wchar_t buf[1024] = {};
    DWORD size = sizeof(buf);
    if (RegQueryValueExW(hKey, L"InstallLocation", nullptr, nullptr, (LPBYTE)buf, &size) == ERROR_SUCCESS) dir = buf;
    size = sizeof(buf);
    buf[0] = 0;
    if (RegQueryValueExW(hKey, L"DisplayVersion", nullptr, nullptr, (LPBYTE)buf, &size) == ERROR_SUCCESS) version = buf;
    RegCloseKey(hKey);
    std::error_code ec;
    return !dir.empty() && fs::exists(dir, ec);
}

inline bool DetectVSCode(std::wstring& path) {
    std::error_code ec;
    if (fs::exists(L"C:\\Program Files\\Microsoft VS Code\\Code.exe", ec)) {
        path = L"C:\\Program Files\\Microsoft VS Code\\Code.exe";
        return true;
    }
    wchar_t buf[MAX_PATH] = {};
    if (SearchPathW(nullptr, L"code.cmd", nullptr, MAX_PATH, buf, nullptr) ||
        SearchPathW(nullptr, L"code.exe", nullptr, MAX_PATH, buf, nullptr)) {
        path = buf;
        return true;
    }
    wchar_t* local = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local))) {
        fs::path p = fs::path(local) / L"Programs" / L"Microsoft VS Code" / L"Code.exe";
        CoTaskMemFree(local);
        if (fs::exists(p, ec)) { path = p.wstring(); return true; }
    }
    return false;
}

// ───────────────────────── helpers ─────────────────────────

inline std::wstring Lower(std::wstring s) {
    for (auto& c : s) c = (wchar_t)std::towlower(c);
    return s;
}

inline bool CopyDir(const fs::path& src, const fs::path& dst) {
    std::error_code ec;
    fs::create_directories(dst, ec);
    bool ok = true;
    for (auto& e : fs::directory_iterator(src, ec)) {
        auto to = dst / e.path().filename();
        if (e.is_directory()) ok = CopyDir(e.path(), to) && ok;
        else if (!fs::copy_file(e.path(), to, fs::copy_options::overwrite_existing, ec)) ok = false;
    }
    return ok && !ec;
}

inline uint64_t DirSize(const fs::path& dir) {
    uint64_t total = 0;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(dir, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
        if (it->is_regular_file(ec)) total += it->file_size(ec);
    return total;
}

inline std::string Narrow(const std::wstring& w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(n > 0 ? n - 1 : 0, '\0');
    if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, s.data(), n, nullptr, nullptr);
    return s;
}

// Run a command line hidden and wait; returns its exit code (-1 if it could not start).
inline int RunHidden(const std::wstring& cmdLine) {
    STARTUPINFOW si{sizeof(si)};
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi{};
    std::wstring cmd = cmdLine;
    if (!CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi))
        return -1;
    WaitForSingleObject(pi.hProcess, 10 * 60 * 1000);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return (int)code;
}

inline bool ExtractZip(const std::wstring& zip, const std::wstring& dest) {
    std::error_code ec;
    fs::create_directories(dest, ec);
    auto quote = [](std::wstring s) {       // PowerShell single-quoted string
        std::wstring r;
        for (wchar_t c : s) { r += c; if (c == L'\'') r += L'\''; }
        return L"'" + r + L"'";
    };
    return RunHidden(L"powershell -NoProfile -NonInteractive -Command \"Expand-Archive -LiteralPath " + quote(zip) +
                     L" -DestinationPath " + quote(dest) + L" -Force\"") == 0;
}

// ── system PATH: entries are compared whole (case-insensitive, trailing \ ignored) ──

inline std::wstring NormEntry(std::wstring s) {
    while (!s.empty() && (s.back() == L'\\' || s.back() == L' ')) s.pop_back();
    size_t a = s.find_first_not_of(L' ');
    return Lower(a == std::wstring::npos ? L"" : s.substr(a));
}

inline const wchar_t* kEnvKey = L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment";

inline bool ReadSystemPath(std::wstring& path) {
    HKEY h;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, kEnvKey, 0, KEY_READ, &h) != ERROR_SUCCESS) return false;
    DWORD size = 0, type = 0;
    RegQueryValueExW(h, L"Path", nullptr, &type, nullptr, &size);
    std::wstring buf(size / sizeof(wchar_t) + 1, L'\0');
    LSTATUS st = RegQueryValueExW(h, L"Path", nullptr, &type, (LPBYTE)buf.data(), &size);
    RegCloseKey(h);
    if (st != ERROR_SUCCESS) return false;
    path = buf.c_str();
    return true;
}

inline bool WriteSystemPath(const std::wstring& path) {
    HKEY h;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, kEnvKey, 0, KEY_WRITE, &h) != ERROR_SUCCESS) return false;
    LSTATUS st = RegSetValueExW(h, L"Path", 0, REG_EXPAND_SZ, (const BYTE*)path.c_str(),
                                (DWORD)((path.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(h);
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"Environment", SMTO_ABORTIFHUNG, 5000, nullptr);
    return st == ERROR_SUCCESS;
}

// 1 = added, 0 = already there, -1 = failed
inline int PathAdd(const std::wstring& dir) {
    std::wstring path;
    if (!ReadSystemPath(path)) return -1;
    std::wstring want = NormEntry(dir), item;
    for (size_t i = 0; i <= path.size(); ++i) {
        if (i == path.size() || path[i] == L';') { if (NormEntry(item) == want) return 0; item.clear(); }
        else item += path[i];
    }
    if (!path.empty() && path.back() != L';') path += L';';
    path += dir;
    return WriteSystemPath(path) ? 1 : -1;
}

// 1 = removed, 0 = was not there, -1 = failed
inline int PathRemove(const std::wstring& dir) {
    std::wstring path, out, item;
    if (!ReadSystemPath(path)) return -1;
    std::wstring want = NormEntry(dir);
    bool found = false;
    for (size_t i = 0; i <= path.size(); ++i) {
        if (i == path.size() || path[i] == L';') {
            if (NormEntry(item) == want) found = true;
            else if (!item.empty()) { if (!out.empty()) out += L';'; out += item; }
            item.clear();
        } else item += path[i];
    }
    if (!found) return 0;
    return WriteSystemPath(out) ? 1 : -1;
}

// ── shortcuts ──

inline bool MakeShortcut(const fs::path& lnk, const std::wstring& target, const std::wstring& args,
                         const std::wstring& workDir, const std::wstring& desc, const std::wstring& icon = L"") {
    HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool ok = false;
    IShellLinkW* psl = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&psl))) {
        psl->SetPath(target.c_str());
        psl->SetArguments(args.c_str());
        psl->SetWorkingDirectory(workDir.c_str());
        psl->SetDescription(desc.c_str());
        if (!icon.empty()) psl->SetIconLocation(icon.c_str(), 0);
        IPersistFile* ppf = nullptr;
        if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, (void**)&ppf))) {
            ok = SUCCEEDED(ppf->Save(lnk.wstring().c_str(), TRUE));
            ppf->Release();
        }
        psl->Release();
    }
    if (SUCCEEDED(init)) CoUninitialize();
    return ok;
}

inline std::wstring CmdExe() {
    wchar_t sys[MAX_PATH] = {};
    GetSystemDirectoryW(sys, MAX_PATH);
    return std::wstring(sys) + L"\\cmd.exe";
}

// The main shortcut: Verslang opens a prompt showing its help, Versscript opens the REPL.
inline bool MakeMainShortcut(const fs::path& lnk, const fs::path& binDir) {
    std::wstring exe = (binDir / P_EXE).wstring();
#ifdef PRODUCT_VERSLANG
    return MakeShortcut(lnk, CmdExe(), L"/k \"\"" + exe + L"\" --help\"", binDir.wstring(), P_SHORTCUT_DESC, exe);
#else
    return MakeShortcut(lnk, exe, L"repl", binDir.wstring(), P_SHORTCUT_DESC, exe);
#endif
}

// "Documentation" shortcut: runs the offline docs site in a console window.
inline bool MakeDocsShortcut(const fs::path& lnk, const fs::path& binDir) {
    std::wstring exe = (binDir / P_EXE).wstring();
    std::wstring args = L"/k \"title " P_NAME L" docs - open http://localhost:" P_DOCS_PORT L" && \"" + exe +
                        L"\" module " P_DOCS_MODULE L"\"";
    return MakeShortcut(lnk, CmdExe(), args, binDir.wstring(), P_NAME L" documentation (local web site)", exe);
}

// ───────────────────────── payload ─────────────────────────

struct DocsSite {
    std::wstring name;   // folder under modules\@docs
    fs::path module;     // main.* , style.css ...
    fs::path pages;      // nav.txt + *.md
};

// Docs-site modules found in the source tree. The vtile site lives in the
// versatile repository; a checkout next to Versscript is picked up too.
inline std::vector<DocsSite> FindDocsSites(const fs::path& src) {
    std::vector<DocsSite> out;
    std::error_code ec;
    auto add = [&](const wchar_t* name, const fs::path& module, const fs::path& pages) {
        if (fs::exists(module, ec) && fs::exists(pages / L"nav.txt", ec)) out.push_back({name, module, pages});
    };
#ifdef PRODUCT_VERSLANG
    add(L"vlang", src / L"modules" / L"@docs" / L"vlang", src / L"docs");
#else
    add(L"verss", src / L"modules" / L"@docs" / L"verss", src / L"docs");
    fs::path inTree = src / L"modules" / L"@docs" / L"vtile";
    if (fs::exists(inTree / L"pages" / L"nav.txt", ec)) add(L"vtile", inTree, inTree / L"pages");
    else {
        fs::path versatile = src.parent_path() / L"versatile-project";
        add(L"vtile", versatile / L"modules" / L"@docs" / L"vtile", versatile / L"docs");
    }
#endif
    return out;
}

// Everything Install() may create inside the install folder. Uninstall removes
// exactly these, so a folder chosen by the user keeps its other files.
inline const std::vector<std::wstring>& OwnedEntries() {
    static const std::vector<std::wstring> v = {L"bin", L"docs", L"examples", L"modules", L"stdlib",
                                                L"selfhost", L"tests", L"setup", P_SETUP_EXE};
    return v;
}

inline bool Install(const Options& o, const Report& report) {
    bool ok = true;
    std::error_code ec;
    fs::path dir = o.installDir, bin = dir / L"bin", src = o.sourceDir;
    fs::path zipTemp;

    if (o.fromZip && !o.zipPath.empty()) {
        report(2, L"Extracting the ZIP package...");
        wchar_t tmp[MAX_PATH] = {};
        GetTempPathW(MAX_PATH, tmp);
        zipTemp = fs::path(tmp) / (std::wstring(P_NAME) + L"ZipExtract");
        fs::remove_all(zipTemp, ec);
        if (!ExtractZip(o.zipPath, zipTemp.wstring())) { report(100, kFail + L"Could not extract " + o.zipPath); return false; }
        int dirs = 0;
        fs::path only;
        for (auto& e : fs::directory_iterator(zipTemp, ec)) if (e.is_directory()) { ++dirs; only = e.path(); }
        src = (dirs == 1 && !fs::exists(zipTemp / L"build", ec)) ? only : zipTemp;
        report(5, kOk + L"Extracted the ZIP package");
    }

    report(6, L"Creating " + dir.wstring());
    fs::create_directories(bin, ec);
    if (ec) {
        std::string why = ec.message();
        report(100, kFail + L"Cannot create " + dir.wstring() + L" (" + std::wstring(why.begin(), why.end()) + L")");
        return false;
    }

    // ---- the language itself ----
    if (o.language) {
        report(10, L"Installing " P_EXE L"...");
        fs::path exe = src / L"build" / P_EXE;
        if (fs::exists(exe, ec) && fs::copy_file(exe, bin / P_EXE, fs::copy_options::overwrite_existing, ec)) {
            fs::copy_file(exe, bin / P_ALIAS, fs::copy_options::overwrite_existing, ec);
            report(20, kOk + L"Installed " P_EXE L" and " P_ALIAS);
        } else {
            report(20, kFail + (std::wstring)P_EXE + L" not found in " + (src / L"build").wstring());
            ok = false;
        }
#ifdef PRODUCT_VERSLANG
        if (fs::exists(src / L"stdlib", ec) && CopyDir(src / L"stdlib", dir / L"stdlib"))
            report(25, kOk + L"Installed the standard library");
        else { report(25, kFail + L"stdlib folder not found - imports of std/... would fail"); ok = false; }
        fs::path selfc = src / L"build" / L"bootstrap" / L"verslangc.exe";
        if (fs::exists(selfc, ec)) {
            fs::copy_file(selfc, bin / L"verslangc.exe", fs::copy_options::overwrite_existing, ec);
            report(27, kOk + L"Installed the self-hosted compiler (verslangc.exe)");
        }
        if (fs::exists(src / L"verslang.vlang", ec)) {
            fs::create_directories(dir / L"selfhost", ec);
            fs::copy_file(src / L"verslang.vlang", dir / L"selfhost" / L"verslang.vlang", fs::copy_options::overwrite_existing, ec);
        }
        if (fs::exists(src / L"tests" / L"fixtures", ec)) CopyDir(src / L"tests" / L"fixtures", dir / L"tests" / L"fixtures");
#endif
        if (fs::exists(src / L"tests" / L"smoke", ec)) {
            CopyDir(src / L"tests" / L"smoke", dir / L"tests" / L"smoke");
            report(30, kOk + L"Installed the smoke tests (" P_CMD L" test)");
        }
    }

    // ---- examples (scratch files named test_* are left out) ----
    if (o.examples) {
        report(32, L"Installing examples...");
        int n = 0;
        for (auto& e : fs::directory_iterator(src / L"examples", ec)) {
            auto ext = Lower(e.path().extension().wstring());
            auto name = e.path().filename().wstring();
            if (!e.is_regular_file() || name.rfind(L"test_", 0) == 0) continue;
            if (ext != P_EXT1 && ext != P_EXT2 && ext != L".vtile") continue;
            fs::create_directories(dir / L"examples", ec);
            if (fs::copy_file(e.path(), dir / L"examples" / name, fs::copy_options::overwrite_existing, ec)) ++n;
        }
        report(38, n ? kOk + L"Installed " + std::to_wstring(n) + L" examples" : kWarn + L"No examples found");
    }

    // ---- documentation and the offline docs site(s) ----
    if (o.docs) {
        report(40, L"Installing documentation...");
        if (fs::exists(src / L"docs", ec) && CopyDir(src / L"docs", dir / L"docs")) report(43, kOk + L"Installed docs\\");
        for (auto& site : FindDocsSites(src)) {
            fs::path to = dir / L"modules" / L"@docs" / site.name;
            bool good = CopyDir(site.module, to);
            fs::remove_all(to / L"pages", ec);
            good = CopyDir(site.pages, to / L"pages") && good;
            report(47, good ? kOk + L"Installed the docs site @docs/" + site.name : kWarn + L"Could not fully copy @docs/" + site.name);
        }
    }

    // ---- keep this setup program for Update / Uninstall ----
    {
        fs::path self = SelfPath(), kept = KeptSetup(dir);
        if (!fs::equivalent(self, kept, ec)) {
            if (SetupIsQt()) CopyDir(self.parent_path(), kept.parent_path());   // exe + Qt DLLs
            else fs::copy_file(self, kept, fs::copy_options::overwrite_existing, ec);
        }
    }

    // ---- VS Code extension ----
    std::wstring codePath;
    if (o.vscode && DetectVSCode(codePath)) {
        report(52, L"Installing the VS Code extension...");
        std::wstring vsix;
        for (auto& e : fs::directory_iterator(src / L"vscode-extension", ec))
            if (Lower(e.path().extension().wstring()) == L".vsix") vsix = e.path().wstring();
        if (vsix.empty()) report(58, kWarn + L"No .vsix file in vscode-extension\\");
        else {
            int rc = RunHidden(CmdExe() + L" /c code --install-extension \"" + vsix + L"\" --force");
            report(58, rc == 0 ? kOk + L"Installed the VS Code extension"
                               : kWarn + L"VS Code extension install returned " + std::to_wstring(rc));
        }
    }

    // ---- PATH ----
    if (o.addToPath) {
        int r = PathAdd(bin.wstring());
        report(65, r == 1 ? kOk + L"Added bin\\ to the system PATH"
                 : r == 0 ? kOk + L"bin\\ is already on the system PATH"
                          : kWarn + L"Could not change the system PATH (administrator rights?)");
    }

    // ---- file associations ----
    if (o.fileAssoc) {
        auto setDefault = [](const std::wstring& key, const std::wstring& val) {
            HKEY h;
            if (RegCreateKeyExW(HKEY_CLASSES_ROOT, key.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &h, nullptr) != ERROR_SUCCESS)
                return false;
            RegSetValueExW(h, nullptr, 0, REG_SZ, (const BYTE*)val.c_str(), (DWORD)((val.size() + 1) * sizeof(wchar_t)));
            RegCloseKey(h);
            return true;
        };
        std::wstring exe = (bin / P_EXE).wstring();
        bool good = setDefault(P_EXT1, P_FILETYPE) && setDefault(P_EXT2, P_FILETYPE) &&
                    setDefault(P_FILETYPE, P_FILEDESC) &&
                    setDefault(std::wstring(P_FILETYPE) + L"\\DefaultIcon", L"\"" + exe + L"\",0") &&
                    setDefault(std::wstring(P_FILETYPE) + L"\\shell\\open\\command", L"\"" + exe + L"\"" P_OPEN_ARGS);
        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
        report(75, good ? kOk + L"Registered " P_EXT1 L" and " P_EXT2 L" files"
                        : kWarn + L"Could not register file types (administrator rights?)");
    }

    // ---- shortcuts ----
    if (o.startMenu) {
        wchar_t* p = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_CommonPrograms, 0, nullptr, &p))) {
            fs::path menu = fs::path(p) / P_NAME;
            CoTaskMemFree(p);
            fs::create_directories(menu, ec);
            bool a = MakeMainShortcut(menu / (std::wstring(P_SHORTCUT) + L".lnk"), bin);
            if (o.docs) MakeDocsShortcut(menu / (std::wstring(P_NAME) + L" Documentation.lnk"), bin);
            report(82, a ? kOk + L"Created Start menu entries" : kWarn + L"Could not create Start menu entries");
        }
    }
    if (o.desktop) {
        wchar_t* p = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_PublicDesktop, 0, nullptr, &p))) {
            fs::path lnk = fs::path(p) / (std::wstring(P_SHORTCUT) + L".lnk");
            CoTaskMemFree(p);
            report(86, MakeMainShortcut(lnk, bin) ? kOk + L"Created a desktop shortcut" : kWarn + L"Could not create the desktop shortcut");
        }
    }

    // ---- Programs and Features entry ----
    {
        HKEY h;
        std::wstring key = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\" P_NAME;
        if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, key.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &h, nullptr) == ERROR_SUCCESS) {
            auto str = [&](const wchar_t* n, const std::wstring& v) {
                RegSetValueExW(h, n, 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)((v.size() + 1) * sizeof(wchar_t)));
            };
            auto dword = [&](const wchar_t* n, DWORD v) { RegSetValueExW(h, n, 0, REG_DWORD, (const BYTE*)&v, sizeof v); };
            str(L"DisplayName", P_NAME);
            str(L"DisplayVersion", P_VERSION);
            str(L"Publisher", L"Lonidev");
            str(L"InstallLocation", dir.wstring());
            str(L"DisplayIcon", (bin / P_EXE).wstring());
            str(L"UninstallString", L"\"" + KeptSetup(dir).wstring() + L"\" --uninstall");
            dword(L"NoModify", 1);
            dword(L"NoRepair", 1);
            dword(L"EstimatedSize", (DWORD)(DirSize(dir) / 1024));
            RegCloseKey(h);
            report(95, kOk + L"Registered in Programs and Features");
        } else {
            report(95, kWarn + L"Could not write the uninstall entry (administrator rights?)");
        }
    }

    if (!zipTemp.empty()) fs::remove_all(zipTemp, ec);
    report(100, ok ? kOk + L"Installation complete" : kFail + L"Installation finished with errors");
    return ok;
}

inline bool Uninstall(const fs::path& dir, const Report& report) {
    std::error_code ec;
    fs::path bin = dir / L"bin";
    report(5, L"Removing " P_NAME L"...");

    RegDeleteTreeW(HKEY_CLASSES_ROOT, P_EXT1);
    RegDeleteTreeW(HKEY_CLASSES_ROOT, P_EXT2);
    RegDeleteTreeW(HKEY_CLASSES_ROOT, P_FILETYPE);
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    report(15, kOk + L"Removed file associations");

    int r = PathRemove(bin.wstring());
    report(30, r == 1 ? kOk + L"Removed bin\\ from the system PATH"
             : r == 0 ? kOk + L"bin\\ was not on the system PATH" : kWarn + L"Could not change the system PATH");

    wchar_t* p = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_CommonPrograms, 0, nullptr, &p))) {
        fs::remove_all(fs::path(p) / P_NAME, ec);
        CoTaskMemFree(p);
    }
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_PublicDesktop, 0, nullptr, &p))) {
        fs::remove(fs::path(p) / (std::wstring(P_SHORTCUT) + L".lnk"), ec);
        CoTaskMemFree(p);
    }
    report(45, kOk + L"Removed shortcuts");

    // Only what Install() created; a setup program that is running right now
    // (started from Programs and Features) is deleted at the next restart.
    bool later = false;
    for (auto& name : OwnedEntries()) {
        fs::path item = dir / name;
        if (!fs::exists(item, ec)) continue;
        fs::remove_all(item, ec);
        if (ec || fs::exists(item, ec)) { DeleteAtReboot(item); later = true; }
    }
    if (fs::exists(dir, ec) && fs::is_empty(dir, ec)) fs::remove(dir, ec);
    else if (later) MoveFileExW(dir.wstring().c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);   // removed once empty
    report(85, later ? kOk + L"Removed files (the rest goes at the next restart)" : kOk + L"Removed the installed files");

    RegDeleteTreeW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\" P_NAME);
    report(100, kOk + (std::wstring)P_NAME + L" has been removed");
    return true;
}

}  // namespace inst
