#pragma once
// ═══════════════════════════════════════════════════════════════
// vmodules.h — `module` command shared by verss, vtile, verslang and vlang
//
//   verss module docs:vlang [args...]     run the installed module's main
//   vlang module docs:verss run           (any of the four commands works)
//   verss module list                     show every installed module
//
// A module is a folder  @author/name/  with one entry file:
//   main.vs | main.verss | main.vtile | main.vlang | index.vs
// "docs:vlang", "@docs:vlang", "@docs/vlang" all name  @docs/vlang.
//
// Search order (first match wins):
//   %VERS_MODULE_PATH% (;-separated)       custom roots
//   ./vs_modules  ./modules                project-local
//   ~/.versscript/modules  ~/.verslang/modules   per-user ("global")
//   <exe>/../modules                        installed with this program
//   <exe>/../../{Verslang,Versscript}/modules   installed with the sibling program
//
// The module runs with these environment variables set:
//   VERS_MODULE_DIR   absolute path of the module folder
//   VERS_MODULE_NAME  author:name
//   VERS_ARGS         arguments, separated by \x1F (Versscript exposes them as ARGV)
//
// This file is identical in the Verslang and Versscript repositories.
// ═══════════════════════════════════════════════════════════════
#include <filesystem>
#include <string>
#include <vector>
#include <iostream>
#include <cstdlib>
#include <algorithm>
#include <functional>
#ifdef _WIN32
#include <stdlib.h>   // _get_pgmptr, _putenv_s (also updates the OS environment)
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace vmod {

namespace fs = std::filesystem;

enum class Kind { None, Script, Tile, Native };   // .vs / .vtile / .vlang

struct Module {
    std::string author, name;   // "docs", "vlang"
    fs::path dir;               // folder that holds the entry
    fs::path entry;             // main.* file
    Kind kind = Kind::None;
    std::string id() const { return author.empty() ? name : author + ":" + name; }
};

inline std::string kindName(Kind k) {
    switch (k) {
        case Kind::Script: return "versscript";
        case Kind::Tile:   return "vtile";
        case Kind::Native: return "verslang";
        default:           return "?";
    }
}

inline fs::path selfExe() {
#ifdef _WIN32
    char* p = nullptr;
    if (_get_pgmptr(&p) == 0 && p) return fs::path(p);
    return fs::path();
#else
    std::error_code ec;
    auto p = fs::read_symlink("/proc/self/exe", ec);
    return ec ? fs::path() : p;
#endif
}

inline void setEnv(const std::string& k, const std::string& v) {
#ifdef _WIN32
    _putenv_s(k.c_str(), v.c_str());
#else
    setenv(k.c_str(), v.c_str(), 1);
#endif
}

inline std::string getEnv(const char* k) {
    const char* v = std::getenv(k);
    return v ? std::string(v) : std::string();
}

// "docs:vlang" | "@docs:vlang" | "@docs/vlang" | "vlang"  ->  author, name
inline bool parseSpec(std::string spec, std::string& author, std::string& name) {
    if (!spec.empty() && spec[0] == '@') spec.erase(0, 1);
    auto sep = spec.find_first_of(":/\\");
    if (sep == std::string::npos) { author.clear(); name = spec; }
    else { author = spec.substr(0, sep); name = spec.substr(sep + 1); }
    auto bad = [](const std::string& s) {
        return s.find("..") != std::string::npos || s.find_first_of(":/\\") != std::string::npos;
    };
    return !name.empty() && !bad(author) && !bad(name);
}

inline std::vector<fs::path> searchRoots() {
    std::vector<fs::path> roots;
    auto add = [&](const fs::path& p) {
        std::error_code ec;
        if (p.empty() || !fs::is_directory(p, ec)) return;
        auto c = fs::weakly_canonical(p, ec);
        if (ec) c = p;
        if (std::find(roots.begin(), roots.end(), c) == roots.end()) roots.push_back(c);
    };
    std::string custom = getEnv("VERS_MODULE_PATH");
#ifdef _WIN32
    const char listSep = ';';
    std::string home = getEnv("USERPROFILE");
#else
    const char listSep = ':';
    std::string home = getEnv("HOME");
#endif
    size_t start = 0;
    while (start <= custom.size() && !custom.empty()) {
        auto end = custom.find(listSep, start);
        add(custom.substr(start, end == std::string::npos ? std::string::npos : end - start));
        if (end == std::string::npos) break;
        start = end + 1;
    }
    add(fs::current_path() / "vs_modules");
    add(fs::current_path() / "modules");
    if (!home.empty()) {
        add(fs::path(home) / ".versscript" / "modules");
        add(fs::path(home) / ".verslang" / "modules");
    }
    fs::path bin = selfExe().parent_path();          // ...\Verslang\bin
    fs::path product = bin.parent_path();            // ...\Verslang
    add(product / "modules");
    add(product.parent_path() / "Verslang" / "modules");
    add(product.parent_path() / "Versscript" / "modules");
    return roots;
}

inline Kind entryIn(const fs::path& dir, fs::path& entry) {
    static const std::pair<const char*, Kind> names[] = {
        {"main.vs", Kind::Script}, {"main.verss", Kind::Script}, {"main.vtile", Kind::Tile},
        {"main.vlang", Kind::Native}, {"main.verslang", Kind::Native}, {"index.vs", Kind::Script},
    };
    std::error_code ec;
    for (auto& [n, k] : names) {
        if (fs::is_regular_file(dir / n, ec)) { entry = dir / n; return k; }
    }
    return Kind::None;
}

inline bool find(const std::string& spec, Module& out) {
    std::string author, name;
    if (!parseSpec(spec, author, name)) return false;
    for (auto& root : searchRoots()) {
        std::vector<fs::path> candidates;
        if (!author.empty()) candidates.push_back(root / ("@" + author) / name);
        else {
            candidates.push_back(root / name);
            std::error_code ec;
            for (auto& d : fs::directory_iterator(root, ec))
                if (d.is_directory() && d.path().filename().string().rfind("@", 0) == 0)
                    candidates.push_back(d.path() / name);
        }
        for (auto& dir : candidates) {
            fs::path entry;
            Kind k = entryIn(dir, entry);
            if (k == Kind::None) continue;
            out.author = author.empty() && dir.parent_path().filename().string().rfind("@", 0) == 0
                             ? dir.parent_path().filename().string().substr(1) : author;
            out.name = name;
            out.dir = fs::absolute(dir);
            out.entry = fs::absolute(entry);
            out.kind = k;
            return true;
        }
    }
    return false;
}

inline std::vector<Module> list() {
    std::vector<Module> mods;
    for (auto& root : searchRoots()) {
        std::error_code ec;
        for (auto& a : fs::directory_iterator(root, ec)) {
            if (!a.is_directory()) continue;
            std::string an = a.path().filename().string();
            auto consider = [&](const fs::path& dir, const std::string& author) {
                Module m; fs::path entry;
                m.kind = entryIn(dir, entry);
                if (m.kind == Kind::None) return;
                m.author = author; m.name = dir.filename().string();
                m.dir = dir; m.entry = entry;
                for (auto& x : mods) if (x.id() == m.id()) return;   // first root wins
                mods.push_back(m);
            };
            if (an.rfind("@", 0) == 0) {
                for (auto& n : fs::directory_iterator(a.path(), ec))
                    if (n.is_directory()) consider(n.path(), an.substr(1));
            } else {
                consider(a.path(), "");
            }
        }
    }
    return mods;
}

inline std::string quoteArg(const std::string& s) {
    std::string r = "\"";
    for (char c : s) { if (c == '"') r += '\\'; r += c; }
    return r + "\"";
}

// Run a command line and return its exit code (child shares this console).
inline int system(const std::string& cmd) {
#ifdef _WIN32
    int rc = std::system(("\"" + cmd + "\"").c_str());   // cmd.exe strips one outer pair
#else
    int rc = std::system(cmd.c_str());
    if (rc != -1) rc = WEXITSTATUS(rc);
#endif
    return rc;
}

// Find a sibling tool: same bin folder, sibling product, then PATH.
inline fs::path findTool(const std::string& exe) {
#ifdef _WIN32
    std::string file = exe + ".exe";
    const char pathSep = ';';
#else
    std::string file = exe;
    const char pathSep = ':';
#endif
    fs::path bin = selfExe().parent_path();
    std::error_code ec;
    std::vector<fs::path> tries = {
        bin / file,
        bin.parent_path().parent_path() / "Verslang" / "build" / file,     // dev checkouts first
        bin.parent_path().parent_path() / "Versscript" / "build" / file,
        bin.parent_path().parent_path() / "Verslang" / "bin" / file,       // installed
        bin.parent_path().parent_path() / "Versscript" / "bin" / file,
    };
    for (auto& t : tries) if (fs::is_regular_file(t, ec)) return t;
    std::string path = getEnv("PATH");
    size_t start = 0;
    while (start < path.size()) {
        auto end = path.find(pathSep, start);
        fs::path dir = path.substr(start, end == std::string::npos ? std::string::npos : end - start);
        if (!dir.empty() && fs::is_regular_file(dir / file, ec)) return dir / file;
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return {};
}

// Build (if stale) and return the executable of a Verslang module.
inline fs::path buildNative(const Module& m, const fs::path& compiler, bool& ok) {
    ok = false;
#ifdef _WIN32
    fs::path cacheRoot = getEnv("LOCALAPPDATA");
    if (cacheRoot.empty()) cacheRoot = fs::temp_directory_path();
    fs::path exe = cacheRoot / "Verslang" / "module-cache" / (m.author + "_" + m.name + ".exe");
#else
    fs::path exe = fs::temp_directory_path() / "verslang-module-cache" / (m.author + "_" + m.name);
#endif
    std::error_code ec;
    fs::create_directories(exe.parent_path(), ec);
    bool stale = !fs::exists(exe, ec);
    auto exeTime = stale ? fs::file_time_type::min() : fs::last_write_time(exe, ec);
    auto compTime = fs::last_write_time(compiler, ec);
    if (!ec && compTime > exeTime) stale = true;             // compiler upgraded
    for (auto& f : fs::recursive_directory_iterator(m.dir, ec)) {
        auto ext = f.path().extension().string();
        if (ext == ".vlang" || ext == ".verslang")
            if (fs::last_write_time(f.path(), ec) > exeTime) stale = true;
    }
    if (stale) {
        std::cerr << "\033[36m[module]\033[0m building " << m.id() << " ..." << std::endl;
        std::string cmd = quoteArg(compiler.string()) + " " + quoteArg(m.entry.string()) +
                          " -q -o " + quoteArg(exe.string());
        if (system(cmd) != 0) {
            std::cerr << "\033[1;31m[module]\033[0m " << m.id() << " failed to compile" << std::endl;
            return {};
        }
    }
    ok = true;
    return exe;
}

// The `module` command.  `self` is the kind this program runs in-process;
// `runInProcess(entry, args)` handles that kind, everything else is delegated.
inline int command(const std::vector<std::string>& args, Kind self,
                   const std::function<int(const Module&, const std::vector<std::string>&)>& runInProcess) {
    if (args.empty() || args[0] == "--help" || args[0] == "-h" || args[0] == "help") {
        std::cout << "usage: <verss|vtile|verslang|vlang> module <author:name> [args...]\n"
                     "       <verss|vtile|verslang|vlang> module list\n\n"
                     "Runs the main file (main.vs, main.vtile or main.vlang) of an installed module.\n"
                     "Examples:\n"
                     "  verss module docs:vlang          serve the Verslang docs on http://localhost:4410\n"
                     "  vlang module docs:verss build out  write the Versscript docs as static HTML\n";
        return args.empty() ? 1 : 0;
    }
    if (args[0] == "list") {
        auto mods = list();
        if (mods.empty()) { std::cout << "no modules installed\n"; return 0; }
        for (auto& m : mods)
            std::cout << "  " << m.id() << std::string(m.id().size() < 22 ? 22 - m.id().size() : 1, ' ')
                      << kindName(m.kind) << "   " << m.dir.string() << "\n";
        return 0;
    }
    Module m;
    if (!find(args[0], m)) {
        std::cerr << "\033[1;31merror\033[0m: module '" << args[0] << "' is not installed\n"
                  << "  searched:\n";
        for (auto& r : searchRoots()) std::cerr << "    " << r.string() << "\n";
        std::cerr << "  run 'module list' to see installed modules\n";
        return 1;
    }
    std::vector<std::string> rest(args.begin() + 1, args.end());
    std::string joined;
    for (size_t i = 0; i < rest.size(); i++) { if (i) joined += '\x1F'; joined += rest[i]; }
    setEnv("VERS_MODULE_DIR", m.dir.string());
    setEnv("VERS_MODULE_NAME", m.id());
    setEnv("VERS_ARGS", joined);

    // verss/vtile run scripts and tiles themselves; Verslang modules are always
    // compiled to a cached exe; anything else is handed to the right tool.
    if (self == Kind::Script && (m.kind == Kind::Script || m.kind == Kind::Tile))
        return runInProcess(m, rest);

    std::string argLine;
    for (auto& a : rest) argLine += " " + quoteArg(a);
    if (m.kind == Kind::Native) {
        fs::path compiler = self == Kind::Native ? selfExe() : findTool("verslang");
        if (compiler.empty()) { std::cerr << "error: " << m.id() << " needs verslang, which was not found\n"; return 1; }
        bool ok = false;
        fs::path exe = buildNative(m, compiler, ok);
        if (!ok) return 1;
        return system(quoteArg(exe.string()) + argLine);
    }
    fs::path verss = findTool("verss");
    if (verss.empty()) { std::cerr << "error: " << m.id() << " needs verss (Versscript), which was not found\n"; return 1; }
    return system(quoteArg(verss.string()) + " module " + quoteArg(m.id()) + argLine);
}

} // namespace vmod
