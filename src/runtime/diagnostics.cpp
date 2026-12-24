// ═══════════════════════════════════════════════════════════════
// diagnostics.cpp — settings enforcement, warnings, tracing,
// stack traces, profiling and the interactive debugger prompt.
// ═══════════════════════════════════════════════════════════════
#include "runtime.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace versscript {

namespace {

const char* kYellow = "\033[1;33m";
const char* kCyan = "\033[36m";
const char* kGray = "\033[90m";
const char* kReset = "\033[0m";

struct SettingSpec {
    const char* key;
    const char* kind;                 // enum | bool | int | size | any
    std::vector<std::string> values;  // for enum
    const char* def;                  // enforced default ("" = none)
    const char* desc;
};

const std::vector<SettingSpec>& specs() {
    static const std::vector<SettingSpec> s = {
        {"commentMode", "enum", {"auto", "versscript", "javascript", "typescript", "java", "c", "cpp", "csharp", "go",
                                 "rust", "swift", "kotlin", "php", "scala", "dart", "python", "ruby", "shell", "bash",
                                 "perl", "r", "powershell", "yaml", "coffeescript", "nim", "julia", "elixir", "hash",
                                 "haskell", "lua", "sql", "ada", "vhdl", "erlang", "latex", "matlab", "fortran",
                                 "lisp", "scheme", "clojure", "assembly"},
         "auto", "comment syntax (auto accepts //, /* */, # and \xC2\xA7)"},
        {"strictMode", "bool", {}, "false", "assigning to an undeclared variable is an error"},
        {"devMode", "bool", {}, "false", "development mode (extra diagnostics)"},
        {"debug", "bool", {}, "false", "debug mode: settings summary, stack traces, timing"},
        {"trace", "bool", {}, "false", "print every statement as it runs"},
        {"timing", "bool", {}, "false", "print a per-function time profile on exit"},
        {"warnings", "enum", {"on", "off", "error"}, "on", "show warnings, hide them, or fail on them"},
        {"runtime", "enum", {"mutable", "locked"}, "mutable", "whether the runtime can be modified"},
        {"functions", "enum", {"mutable", "immutable"}, "mutable", "whether functions can be redefined/modified"},
        {"maxIterations", "int", {}, "10000000", "loop iteration safety limit"},
        {"maxCallDepth", "int", {}, "10000", "maximum nested function calls"},
        {"ram", "size", {}, "256mb", "memory budget"},
        {"instances", "any", {}, "single", "instance mode: single, parallel or a count"},
        {"SecurityMode", "enum", {"Normal", "Strict"}, "Normal", "security enforcement level"},
        {"profile", "enum", {"dev", "development", "server", "secure", "production"}, "", "preset profile"},
        {"Permissions", "any", {}, "", "permission list"},
        {"allowedPorts", "any", {}, "", "allowed network ports"},
        // metadata used by community modules
        {"Name", "any", {}, "", ""}, {"Description", "any", {}, "", ""}, {"Version", "any", {}, "", ""},
        {"Author", "any", {}, "", ""}, {"License", "any", {}, "", ""},
    };
    return s;
}

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    return s;
}

size_t editDistance(const std::string& a, const std::string& b) {
    std::vector<size_t> prev(b.size() + 1), cur(b.size() + 1);
    for (size_t j = 0; j <= b.size(); ++j) prev[j] = j;
    for (size_t i = 1; i <= a.size(); ++i) {
        cur[0] = i;
        for (size_t j = 1; j <= b.size(); ++j) {
            size_t sub = prev[j - 1] + (std::tolower((unsigned char)a[i - 1]) == std::tolower((unsigned char)b[j - 1]) ? 0 : 1);
            cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, sub});
        }
        std::swap(prev, cur);
    }
    return prev[b.size()];
}

const SettingSpec* findSpec(const std::string& key) {
    std::string k = lower(key);
    if (k == "permissions") k = "permissions";
    for (auto& s : specs()) if (lower(s.key) == k) return &s;
    return nullptr;
}

std::string suggest(const std::string& key) {
    std::string best;
    size_t bestD = 3;
    for (auto& s : specs()) {
        size_t d = editDistance(key, s.key);
        if (d < bestD) { bestD = d; best = s.key; }
    }
    return best;
}

bool parseSize(const std::string& v, uint64_t& bytes) {
    std::string s = lower(v);
    size_t i = 0;
    while (i < s.size() && std::isdigit((unsigned char)s[i])) ++i;
    if (i == 0) return false;
    uint64_t n = std::stoull(s.substr(0, i));
    std::string unit = s.substr(i);
    while (!unit.empty() && unit[0] == ' ') unit.erase(0, 1);
    uint64_t mul = 1024ull * 1024ull;   // bare numbers are MB (as documented)
    if (unit == "b") mul = 1;
    else if (unit == "kb" || unit == "k") mul = 1024ull;
    else if (unit.empty() || unit == "mb" || unit == "m") mul = 1024ull * 1024ull;
    else if (unit == "gb" || unit == "g") mul = 1024ull * 1024ull * 1024ull;
    else return false;
    bytes = n * mul;
    return true;
}

} // namespace

// ─────────────────────────────────────────────────────────────
// Settings
// ─────────────────────────────────────────────────────────────

std::string Runtime::canonicalSettingKey(const std::string& key) {
    if (auto* s = findSpec(key)) return s->key;
    return key;
}

bool Runtime::validateSetting(const std::string& key, std::string& value, std::string& problem) const {
    const SettingSpec* s = findSpec(key);
    if (!s) {
        if (key.find('.') != std::string::npos || key.rfind("__", 0) == 0) return true;   // module / internal keys
        std::string hint = suggest(key);
        problem = "unknown setting '" + key + "'" + (hint.empty() ? "" : " - did you mean '" + hint + "'?") + " (ignored)";
        return false;
    }
    std::string kind = s->kind;
    std::string v = value;
    while (!v.empty() && (v.back() == ' ' || v.back() == '\t')) v.pop_back();
    while (!v.empty() && (v.front() == ' ' || v.front() == '\t')) v.erase(0, 1);
    if (v.size() >= 2 && (v.front() == '"' || v.front() == '\'') && v.back() == v.front()) v = v.substr(1, v.size() - 2);
    if (kind == "bool") {
        std::string l = lower(v);
        if (l == "true" || l == "on" || l == "yes" || l == "1") { value = "true"; return true; }
        if (l == "false" || l == "off" || l == "no" || l == "0") { value = "false"; return true; }
        problem = "setting " + std::string(s->key) + "='" + value + "' is not true/false - using default " + s->def;
        return false;
    }
    if (kind == "int") {
        bool ok = !v.empty() && std::all_of(v.begin(), v.end(), [](unsigned char c) { return std::isdigit(c) || c == '_'; });
        if (ok) { v.erase(std::remove(v.begin(), v.end(), '_'), v.end()); value = v; return true; }
        problem = "setting " + std::string(s->key) + "='" + value + "' is not a whole number - using default " + s->def;
        return false;
    }
    if (kind == "size") {
        uint64_t b;
        if (parseSize(v, b)) { value = v; return true; }
        problem = "setting " + std::string(s->key) + "='" + value + "' is not a size like 512mb or 2gb - using default " + s->def;
        return false;
    }
    if (kind == "enum") {
        for (auto& opt : s->values) {
            if (lower(opt) == lower(v)) { value = opt; return true; }
        }
        std::string opts;
        for (size_t i = 0; i < s->values.size() && i < 8; ++i) opts += (i ? ", " : "") + s->values[i];
        if (s->values.size() > 8) opts += ", ...";
        problem = "setting " + std::string(s->key) + "='" + value + "' is not one of: " + opts +
                  (std::string(s->def).empty() ? " (ignored)" : " - using default " + std::string(s->def));
        return false;
    }
    value = v;
    return true;
}

void Runtime::warn(const std::string& category, const std::string& msg) {
    if (warnMode_ == "off") return;
    std::lock_guard<std::mutex> lk(diagMutex_);
    ++warningCount_;
    std::cout.flush();
    std::cerr << kYellow << "warning[" << category << "]" << kReset << ": " << msg << std::endl;
}

void Runtime::enforceSettings(ASTNodePtr ast, const std::string& filename, const std::string& autoComment, int autoCommentLine) {
    std::vector<std::string> pending;
    bool hasScriptSettings = false;

    // 1) Script <settings:> blocks: canonicalise keys, drop invalid entries.
    if (ast && ast->type == NodeType::PROGRAM) {
        for (auto& child : ast->children) {
            if (child->type != NodeType::SETTINGS_DECLARATION) continue;
            hasScriptSettings = true;
            std::unordered_map<std::string, std::string> clean;
            for (auto& [k, v] : child->settings) {
                std::string key = canonicalSettingKey(k), val = v, problem;
                if (!validateSetting(key, val, problem)) {
                    pending.push_back(filename + ":" + std::to_string(child->token.line) + ": " + problem);
                    continue;
                }
                clean[key] = val;
                if (key == "warnings") warnMode_ = val;
            }
            child->settings = std::move(clean);
        }
    }

    // 2) Settings from versscript.vconf / config / CLI.
    std::vector<std::pair<std::string, std::string>> fixes;
    std::vector<std::string> drop;
    for (auto& [k, v] : settings_) {
        if (k.rfind("__", 0) == 0 || k.find('.') != std::string::npos) continue;
        if (k == "CommentMode") continue;   // legacy alias kept by the lexer path
        std::string key = canonicalSettingKey(k), val = v, problem;
        if (!validateSetting(key, val, problem)) {
            std::string src = projectConfigPath_.empty() ? "command line / user config" : projectConfigPath_;
            pending.push_back(src + ": " + problem);
            drop.push_back(k);
            continue;
        }
        if (key != k || val != v) { fixes.push_back({key, val}); drop.push_back(k); }
        if (key == "warnings") warnMode_ = val;
    }
    for (auto& k : drop) settings_.erase(k);
    for (auto& [k, v] : fixes) settings_[k] = v;
    if (const char* env = std::getenv("VERSS_NO_WARNINGS")) if (std::string(env) == "1") warnMode_ = "off";

    // 3) Explain what happens when nothing was configured.
    bool hasProject = !projectConfigPath_.empty() || settings_.count("project.name");
    if (!hasScriptSettings && !hasProject) {
        pending.insert(pending.begin(),
            "no <settings:> block in " + filename + " - running with enforced defaults "
            "(commentMode=auto, strictMode=false, functions=mutable, runtime=mutable, "
            "maxIterations=10000000, maxCallDepth=10000).\n"
            "  Add one as the first line to choose explicitly, e.g.  <settings: commentMode=javascript>\n"
            "  (silence with -nowarn, <settings: warnings=off> or VERSS_NO_WARNINGS=1)");
    }
    if (!autoComment.empty()) {
        std::string mode = autoComment == "#" ? "python" : "lua";
        pending.push_back(filename + ":" + std::to_string(autoCommentLine) + ": '" + autoComment +
                          "' comments used without a commentMode - accepted automatically; add "
                          "<settings: commentMode=" + mode + "> to make this explicit");
    }
    for (auto& w : pending) warn("settings", w);

    // 4) Enforce defaults for everything not configured anywhere.
    std::unordered_map<std::string, std::string> scriptKeys;
    if (ast) for (auto& c : ast->children)
        if (c->type == NodeType::SETTINGS_DECLARATION) for (auto& [k, v] : c->settings) scriptKeys[k] = v;
    for (auto& s : specs()) {
        if (std::string(s.def).empty()) continue;
        if (!settings_.count(s.key) && !scriptKeys.count(s.key)) settings_[s.key] = s.def;
    }
    // Script values are applied for real when the <settings:> node executes;
    // apply the parts that must hold before the first statement now.
    for (auto& [k, v] : scriptKeys) {
        if (k == "maxIterations" || k == "maxCallDepth" || k == "strictMode" || k == "trace" ||
            k == "timing" || k == "debug" || k == "warnings" || k == "functions" || k == "runtime")
            settings_[k] = v;
    }
    applyEnforcedSettings();

    if (debugMode_) {
        std::vector<std::string> keys;
        for (auto& [k, v] : settings_) if (k.rfind("__", 0) != 0) keys.push_back(k);
        std::sort(keys.begin(), keys.end());
        std::cerr << kCyan << "[debug] effective settings for " << filename << ":" << kReset << std::endl;
        for (auto& k : keys) std::cerr << kGray << "    " << std::left << std::setw(20) << k << kReset << settings_[k] << std::endl;
    }
}

void Runtime::applyEnforcedSettings() {
    auto get = [&](const char* k) -> std::string {
        auto it = settings_.find(k);
        return it == settings_.end() ? "" : it->second;
    };
    auto num = [&](const char* k, long long def) -> long long {
        std::string v = get(k);
        if (v.empty()) return def;
        try { return std::stoll(v); } catch (...) { return def; }
    };
    long long iters = num("maxIterations", 10000000);
    sandbox_.setMaxIterations(iters > 2147483647LL ? 2147483647 : (int)iters);
    maxCallDepth_ = (int)std::max(10LL, num("maxCallDepth", 10000));
    if (get("strictMode") == "true") strict_ = true;
    if (get("strictMode") == "false") strict_ = false;
    if (get("devMode") == "true") devMode_ = true;
    if (get("debug") == "true") debugMode_ = true;
    if (get("trace") == "true") trace_ = true;
    if (get("timing") == "true") timing_ = true;
    if (!get("warnings").empty()) warnMode_ = get("warnings");
    uint64_t bytes;
    if (!get("ram").empty() && parseSize(get("ram"), bytes)) sandbox_.setMaxMemory((size_t)bytes);
}

// ─────────────────────────────────────────────────────────────
// Scopes, tracing, breakpoints
// ─────────────────────────────────────────────────────────────

bool Runtime::needsScope(const ASTNodePtr& block) {
    if (block->scopeFlag < 0) {
        int f = 0;
        for (auto& c : block->children) {
            switch (c->type) {
                case NodeType::VAR_DECLARATION: case NodeType::CONST_DECLARATION:
                case NodeType::FUNCTION_DECLARATION: case NodeType::CLASS_DECLARATION:
                case NodeType::ENUM_DECLARATION: case NodeType::MODULE_DECLARATION:
                case NodeType::VARCODE_DECLARATION: case NodeType::RUNTIME_FUNCTION:
                case NodeType::IMPORT_STATEMENT: case NodeType::IMPORT_FILE: case NodeType::IMPORT_COMMUNITY:
                case NodeType::FILEVAR_DECLARATION:
                    f = 1; break;
                default: break;
            }
            if (f) break;
        }
        block->scopeFlag = f;
    }
    return block->scopeFlag == 1;
}

std::string Runtime::sourceLine(const std::string& file, int line) {
    if (file.empty() || line <= 0) return "";
    std::lock_guard<std::mutex> lk(diagMutex_);
    auto it = sourceLines_.find(file);
    if (it == sourceLines_.end()) {
        std::vector<std::string> lines;
        std::ifstream f(file);
        std::string l;
        while (std::getline(f, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); lines.push_back(l); }
        it = sourceLines_.emplace(file, std::move(lines)).first;
    }
    if ((size_t)line > it->second.size()) return "";
    std::string s = it->second[line - 1];
    size_t p = s.find_first_not_of(" \t");
    return p == std::string::npos ? "" : s.substr(p);
}

void Runtime::debugHook(const ASTNodePtr& node, const std::shared_ptr<Environment>& env) {
    if (!node || node->token.line <= 0) return;
    if (trace_) {
        std::string depth(std::min<size_t>(callStack().size(), 20) * 2, ' ');
        std::cout.flush();
        std::cerr << kGray << "[trace] " << depth << std::filesystem::path(node->token.filename).filename().string()
                  << ":" << node->token.line << kReset << "  " << sourceLine(node->token.filename, node->token.line) << std::endl;
    }
    if (stepping_) { debugPrompt(node, env, "step"); return; }
    if (!breakpoints_.empty()) {
        std::string fname = std::filesystem::path(node->token.filename).filename().string();
        if (breakpoints_.count({fname, node->token.line}) || breakpoints_.count({node->token.filename, node->token.line})) {
            debugPrompt(node, env, "breakpoint");
        }
    }
}

void Runtime::printStackTrace(std::ostream& os, const std::vector<CallFrame>& stack) const {
    if (stack.empty()) return;
    os << "Stack trace (most recent call first):" << std::endl;
    int shown = 0;
    for (auto it = stack.rbegin(); it != stack.rend() && shown < 20; ++it, ++shown) {
        os << "    at " << it->name;
        if (it->line > 0)
            os << " (called from " << std::filesystem::path(it->file).filename().string() << ":" << it->line << ")";
        os << std::endl;
    }
    if (stack.size() > 20) os << "    ... " << (stack.size() - 20) << " more frame(s)" << std::endl;
}

void Runtime::printTimingReport(std::ostream& os) const {
    std::lock_guard<std::mutex> lk(diagMutex_);
    if (profile_.empty()) { os << "[timing] no script functions were called" << std::endl; return; }
    std::vector<std::pair<std::string, ProfileEntry>> rows(profile_.begin(), profile_.end());
    std::sort(rows.begin(), rows.end(), [](auto& a, auto& b) { return a.second.totalMs > b.second.totalMs; });
    os << kCyan << "[timing] function profile (inclusive time)" << kReset << std::endl;
    os << "    " << std::left << std::setw(32) << "function" << std::right << std::setw(10) << "calls"
       << std::setw(14) << "total ms" << std::setw(14) << "avg us" << std::endl;
    int n = 0;
    for (auto& [name, e] : rows) {
        if (++n > 25) break;
        os << "    " << std::left << std::setw(32) << name.substr(0, 31) << std::right << std::setw(10) << e.calls
           << std::setw(14) << std::fixed << std::setprecision(2) << e.totalMs
           << std::setw(14) << std::setprecision(1) << (e.calls ? e.totalMs * 1000.0 / e.calls : 0.0) << std::endl;
    }
}

// Interactive prompt:  c(ontinue)  s(tep)  n(ext = step)  p <expr>  vars  bt  q(uit)  help
void Runtime::debugPrompt(ASTNodePtr node, std::shared_ptr<Environment> env, const std::string& reason) {
    std::cout.flush();
    std::string file = node ? node->token.filename : "";
    int line = node ? node->token.line : 0;
    std::cerr << kCyan << "[debug] " << reason << " at " << std::filesystem::path(file).filename().string() << ":" << line
              << kReset << "  " << sourceLine(file, line) << std::endl;
    while (true) {
        std::cerr << "(vsdb) " << std::flush;
        std::string cmd;
        if (!std::getline(std::cin, cmd)) { stepping_ = false; return; }
        while (!cmd.empty() && (cmd.back() == '\r' || cmd.back() == ' ')) cmd.pop_back();
        if (cmd.empty() || cmd == "s" || cmd == "step" || cmd == "n" || cmd == "next") { stepping_ = true; return; }
        if (cmd == "c" || cmd == "continue") { stepping_ = false; return; }
        if (cmd == "q" || cmd == "quit") { std::cout.flush(); std::exit(130); }
        if (cmd == "bt" || cmd == "where") { printStackTrace(std::cerr, callStack()); continue; }
        if (cmd == "vars" || cmd == "locals") {
            int shown = 0;
            for (auto e = env; e && shown < 60; e = e->getParent()) {
                if (!e->getParent()) break;   // skip globals/builtins
                for (auto& name : e->getNames()) {
                    auto v = e->get(name);
                    std::string s = v ? v->toString() : "null";
                    if (s.size() > 120) s = s.substr(0, 117) + "...";
                    std::cerr << "    " << name << " = " << s << std::endl;
                    if (++shown >= 60) break;
                }
            }
            if (!shown) std::cerr << "    (no local variables)" << std::endl;
            continue;
        }
        if (cmd.rfind("p ", 0) == 0 || cmd.rfind("print ", 0) == 0) {
            std::string expr = cmd.substr(cmd.find(' ') + 1);
            try {
                Lexer lx(expr, "<debug>");
                auto toks = lx.tokenize();
                Parser ps(toks, "<debug>");
                auto prog = ps.parse();
                bool savedTrace = trace_, savedStep = stepping_;
                trace_ = false; stepping_ = false;
                ValuePtr v = Value::makeNone();
                for (auto& st : prog->children) v = eval(st, env);
                trace_ = savedTrace; stepping_ = savedStep;
                std::cerr << "    " << (v ? v->toString() : "null") << std::endl;
            } catch (const std::exception& ex) {
                std::cerr << "    error: " << ex.what() << std::endl;
            }
            continue;
        }
        std::cerr << "    commands: c(ontinue)  s(tep)  p <expr>  vars  bt  q(uit)" << std::endl;
    }
}

} // namespace versscript
