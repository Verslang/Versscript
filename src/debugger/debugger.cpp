#include "debugger.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <cstring>

#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

namespace versscript {

Debugger::Debugger() {}
Debugger::~Debugger() {}

// ========================= Communication =========================

void Debugger::sendEvent(const std::string& json) {
    // Write JSON line to stderr (the debug adapter reads protocol from stderr)
    std::cerr << json << "\n" << std::flush;
}

std::string Debugger::readCommand() {
    std::string line;
    if (!std::getline(std::cin, line)) {
        return "{\"cmd\":\"disconnect\"}";
    }
    return line;
}

// ========================= JSON Helpers =========================

std::string Debugger::escapeJson(const std::string& s) {
    std::string result;
    result.reserve(s.size() + 16);
    for (char c : s) {
        switch (c) {
            case '"':  result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", (unsigned char)c);
                    result += buf;
                } else {
                    result += c;
                }
        }
    }
    return result;
}

std::string Debugger::valueToJson(ValuePtr val, int depth) {
    if (!val) return "{\"type\":\"none\",\"value\":\"none\"}";
    if (depth > 3) return "{\"type\":\"...\",\"value\":\"...\"}";

    std::ostringstream os;
    switch (val->type) {
        case ValueType::INTEGER:
            os << "{\"type\":\"int\",\"value\":\"" << val->intValue << "\"}";
            break;
        case ValueType::FLOAT:
            os << "{\"type\":\"float\",\"value\":\"" << val->floatValue << "\"}";
            break;
        case ValueType::STRING:
            os << "{\"type\":\"string\",\"value\":\"\\\"" << escapeJson(val->stringValue) << "\\\"\"}";
            break;
        case ValueType::BOOLEAN:
            os << "{\"type\":\"bool\",\"value\":\"" << (val->boolValue ? "true" : "false") << "\"}";
            break;
        case ValueType::NULL_VALUE:
            os << "{\"type\":\"null\",\"value\":\"null\"}";
            break;
        case ValueType::NONE:
            os << "{\"type\":\"none\",\"value\":\"none\"}";
            break;
        case ValueType::ARRAY: {
            int ref = nextVarRef_++;
            objRefMap_[ref] = val;
            os << "{\"type\":\"array\",\"value\":\"Array[" << val->arrayValue.size() << "]\",\"ref\":" << ref << "}";
            break;
        }
        case ValueType::OBJECT: {
            int ref = nextVarRef_++;
            objRefMap_[ref] = val;
            os << "{\"type\":\"object\",\"value\":\"Object{" << val->objectValue.size() << "}\",\"ref\":" << ref << "}";
            break;
        }
        case ValueType::INSTANCE: {
            int ref = nextVarRef_++;
            objRefMap_[ref] = val;
            os << "{\"type\":\"instance\",\"value\":\"" << escapeJson(val->className) << " instance\",\"ref\":" << ref << "}";
            break;
        }
        case ValueType::FUNCTION:
            os << "{\"type\":\"function\",\"value\":\"func " << escapeJson(val->funcName) << "(" << val->params.size() << " params)\"}";
            break;
        case ValueType::NATIVE_FUNCTION:
            os << "{\"type\":\"function\",\"value\":\"[native function]\"}";
            break;
        case ValueType::CLASS:
            os << "{\"type\":\"class\",\"value\":\"class " << escapeJson(val->classDef ? val->classDef->name : "?") << "\"}";
            break;
        default:
            os << "{\"type\":\"unknown\",\"value\":\"?\"}";
    }
    return os.str();
}

std::string Debugger::variablesToJson(std::shared_ptr<Environment> env) {
    if (!env) return "[]";
    auto names = env->getNames();
    std::ostringstream os;
    os << "[";
    bool first = true;
    for (auto& name : names) {
        ValuePtr val = env->get(name);
        if (!val) continue;
        // Skip internal variables
        if (name.size() > 2 && name[0] == '_' && name[1] == '_') continue;
        // Skip native functions in top level to reduce noise
        if (val->type == ValueType::NATIVE_FUNCTION) continue;

        if (!first) os << ",";
        first = false;

        auto vj = valueToJson(val);
        os << "{\"name\":\"" << escapeJson(name) << "\",\"info\":" << vj << "}";
    }
    os << "]";
    return os.str();
}

// ========================= Parsing helpers =========================

static std::string extractJsonString(const std::string& json, const std::string& key) {
    std::string searchKey = "\"" + key + "\":\"";
    auto pos = json.find(searchKey);
    if (pos == std::string::npos) return "";
    pos += searchKey.size();
    auto end = json.find('"', pos);
    if (end == std::string::npos) return "";
    return json.substr(pos, end - pos);
}

static int extractJsonInt(const std::string& json, const std::string& key) {
    std::string searchKey = "\"" + key + "\":";
    auto pos = json.find(searchKey);
    if (pos == std::string::npos) return -1;
    pos += searchKey.size();
    // Skip whitespace
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t')) pos++;
    std::string num;
    while (pos < json.size() && (json[pos] >= '0' && json[pos] <= '9')) {
        num += json[pos++];
    }
    return num.empty() ? -1 : std::stoi(num);
}

static std::vector<int> extractJsonIntArray(const std::string& json, const std::string& key) {
    std::vector<int> result;
    std::string searchKey = "\"" + key + "\":[";
    auto pos = json.find(searchKey);
    if (pos == std::string::npos) return result;
    pos += searchKey.size();
    auto end = json.find(']', pos);
    if (end == std::string::npos) return result;
    std::string arr = json.substr(pos, end - pos);
    std::istringstream iss(arr);
    std::string token;
    while (std::getline(iss, token, ',')) {
        // trim
        token.erase(0, token.find_first_not_of(" \t"));
        token.erase(token.find_last_not_of(" \t") + 1);
        if (!token.empty()) {
            try { result.push_back(std::stoi(token)); } catch (...) {}
        }
    }
    return result;
}

// ========================= Debug Hook =========================

void Debugger::onEval(ASTNodePtr node, std::shared_ptr<Environment> env) {
    if (!active_ || !node) return;

    int line = node->token.line;
    std::string file = node->token.filename;
    if (line <= 0 || file.empty()) return;

    // Only break on statement-level nodes, not sub-expressions
    switch (node->type) {
        case NodeType::EXPRESSION_STMT:
        case NodeType::VAR_DECLARATION:
        case NodeType::CONST_DECLARATION:
        case NodeType::ASSIGNMENT:
        case NodeType::COMPOUND_ASSIGNMENT:
        case NodeType::IF_STATEMENT:
        case NodeType::WHILE_STATEMENT:
        case NodeType::FOR_STATEMENT:
        case NodeType::FOREACH_STATEMENT:
        case NodeType::RETURN_STATEMENT:
        case NodeType::THROW_STATEMENT:
        case NodeType::TRY_CATCH:
        case NodeType::SWITCH_STATEMENT:
        case NodeType::IMPORT_STATEMENT:
        case NodeType::IMPORT_FILE:
        case NodeType::IMPORT_COMMUNITY:
        case NodeType::CALL_EXPR:
        case NodeType::FUNCTION_DECLARATION:
        case NodeType::CLASS_DECLARATION:
            break;
        default:
            return; // Skip non-statement nodes
    }

    // Update top stack frame
    if (!callStack_.empty()) {
        callStack_.back().line = line;
        callStack_.back().env = env;
    }

    // Check if we should stop
    if (shouldStop(file, line)) {
        std::string reason = "step";

        // Check breakpoints
        auto it = breakpoints_.find(file);
        if (it != breakpoints_.end() && it->second.count(line)) {
            reason = "breakpoint";
        }

        if (stepMode_.load() == StepMode::PAUSE) {
            reason = "pause";
        }

        pauseAndWait(reason, file, line);
    }
}

bool Debugger::shouldStop(const std::string& file, int line) {
    // Check breakpoints
    auto it = breakpoints_.find(file);
    if (it != breakpoints_.end() && it->second.count(line)) {
        return true;
    }

    // Also try with normalized path
    std::string normalized = file;
    std::replace(normalized.begin(), normalized.end(), '/', '\\');
    it = breakpoints_.find(normalized);
    if (it != breakpoints_.end() && it->second.count(line)) {
        return true;
    }

    StepMode mode = stepMode_.load();
    int depth = (int)callStack_.size();

    switch (mode) {
        case StepMode::PAUSE:
            return true;
        case StepMode::STEP_IN:
            // Stop on next statement (any depth)
            return (file != lastStoppedFile_ || line != lastStoppedLine_);
        case StepMode::STEP_OVER:
            // Stop on next statement at same or shallower depth
            return depth <= stepDepth_ && (file != lastStoppedFile_ || line != lastStoppedLine_);
        case StepMode::STEP_OUT:
            // Stop when we return to a shallower depth
            return depth < stepDepth_;
        case StepMode::NONE:
        default:
            return false;
    }
}

// ========================= Frame Management =========================

void Debugger::pushFrame(const std::string& name, const std::string& file, int line, int col, std::shared_ptr<Environment> env) {
    callStack_.push_back({name, file, line, col, env});
}

void Debugger::popFrame() {
    if (!callStack_.empty()) {
        callStack_.pop_back();
    }
}

// ========================= Pause/Resume =========================

void Debugger::pauseAndWait(const std::string& reason, const std::string& file, int line) {
    stepMode_ = StepMode::NONE;
    lastStoppedLine_ = line;
    lastStoppedFile_ = file;

    // Clear variable references from previous stop
    varRefMap_.clear();
    objRefMap_.clear();
    nextVarRef_ = 1;

    // Send stopped event
    std::ostringstream ev;
    ev << "{\"event\":\"stopped\",\"reason\":\"" << reason
       << "\",\"file\":\"" << escapeJson(file)
       << "\",\"line\":" << line << "}";
    sendEvent(ev.str());

    // Wait for resume command
    while (active_) {
        std::string cmd = readCommand();
        if (cmd.empty()) continue;

        // Check if it's a resume command
        if (cmd.find("\"cmd\":\"continue\"") != std::string::npos) {
            handleContinue();
            return;
        } else if (cmd.find("\"cmd\":\"stepOver\"") != std::string::npos) {
            handleStepOver();
            return;
        } else if (cmd.find("\"cmd\":\"stepIn\"") != std::string::npos) {
            handleStepIn();
            return;
        } else if (cmd.find("\"cmd\":\"stepOut\"") != std::string::npos) {
            handleStepOut();
            return;
        } else if (cmd.find("\"cmd\":\"disconnect\"") != std::string::npos) {
            handleDisconnect();
            return;
        } else {
            // Non-resume commands — handle and continue waiting
            handleCommand(cmd);
        }
    }
}

void Debugger::sendOutput(const std::string& text, const std::string& category) {
    if (!active_) return;
    std::ostringstream ev;
    ev << "{\"event\":\"output\",\"category\":\"" << category
       << "\",\"text\":\"" << escapeJson(text) << "\"}";
    sendEvent(ev.str());
}

// ========================= Command Dispatch =========================

void Debugger::handleCommand(const std::string& cmd) {
    if (cmd.find("\"cmd\":\"setBreakpoints\"") != std::string::npos) {
        handleSetBreakpoints(cmd);
    } else if (cmd.find("\"cmd\":\"stackTrace\"") != std::string::npos) {
        handleStackTrace();
    } else if (cmd.find("\"cmd\":\"scopes\"") != std::string::npos) {
        handleScopes(cmd);
    } else if (cmd.find("\"cmd\":\"variables\"") != std::string::npos) {
        handleVariables(cmd);
    } else if (cmd.find("\"cmd\":\"evaluate\"") != std::string::npos) {
        handleEvaluate(cmd);
    } else if (cmd.find("\"cmd\":\"pause\"") != std::string::npos) {
        handlePause();
    }
}

// ========================= Command Handlers =========================

void Debugger::handleSetBreakpoints(const std::string& json) {
    std::string file = extractJsonString(json, "file");
    auto lines = extractJsonIntArray(json, "lines");

    // Normalize path
    std::replace(file.begin(), file.end(), '/', '\\');

    breakpoints_[file].clear();
    std::ostringstream ev;
    ev << "{\"event\":\"response\",\"cmd\":\"setBreakpoints\",\"breakpoints\":[";
    bool first = true;
    for (int line : lines) {
        breakpoints_[file].insert(line);
        if (!first) ev << ",";
        first = false;
        ev << "{\"line\":" << line << ",\"verified\":true}";
    }
    ev << "]}";
    sendEvent(ev.str());
}

void Debugger::handleContinue() {
    stepMode_ = StepMode::NONE;
}

void Debugger::handleStepOver() {
    stepMode_ = StepMode::STEP_OVER;
    stepDepth_ = (int)callStack_.size();
}

void Debugger::handleStepIn() {
    stepMode_ = StepMode::STEP_IN;
}

void Debugger::handleStepOut() {
    stepMode_ = StepMode::STEP_OUT;
    stepDepth_ = (int)callStack_.size();
}

void Debugger::handlePause() {
    stepMode_ = StepMode::PAUSE;
}

void Debugger::handleStackTrace() {
    std::ostringstream ev;
    ev << "{\"event\":\"response\",\"cmd\":\"stackTrace\",\"frames\":[";
    // Return frames in reverse order (most recent first)
    for (int i = (int)callStack_.size() - 1; i >= 0; i--) {
        auto& f = callStack_[i];
        if (i < (int)callStack_.size() - 1) ev << ",";
        ev << "{\"id\":" << i
           << ",\"name\":\"" << escapeJson(f.name)
           << "\",\"file\":\"" << escapeJson(f.file)
           << "\",\"line\":" << f.line
           << ",\"column\":" << f.column << "}";
    }
    ev << "]}";
    sendEvent(ev.str());
}

void Debugger::handleScopes(const std::string& json) {
    int frameId = extractJsonInt(json, "frameId");
    if (frameId < 0 || frameId >= (int)callStack_.size()) {
        sendEvent("{\"event\":\"response\",\"cmd\":\"scopes\",\"scopes\":[]}");
        return;
    }

    auto& frame = callStack_[frameId];
    int localRef = nextVarRef_++;
    varRefMap_[localRef] = frame.env;

    // Also provide global scope
    int globalRef = nextVarRef_++;
    if (!callStack_.empty()) {
        // Walk up to root environment
        auto env = frame.env;
        while (env->getParent()) env = env->getParent();
        varRefMap_[globalRef] = env;
    }

    std::ostringstream ev;
    ev << "{\"event\":\"response\",\"cmd\":\"scopes\",\"scopes\":["
       << "{\"name\":\"Local\",\"ref\":" << localRef << ",\"expensive\":false},"
       << "{\"name\":\"Global\",\"ref\":" << globalRef << ",\"expensive\":true}"
       << "]}";
    sendEvent(ev.str());
}

void Debugger::handleVariables(const std::string& json) {
    int ref = extractJsonInt(json, "ref");

    // Check if it's an environment reference
    auto envIt = varRefMap_.find(ref);
    if (envIt != varRefMap_.end()) {
        auto vars = variablesToJson(envIt->second);
        std::ostringstream ev;
        ev << "{\"event\":\"response\",\"cmd\":\"variables\",\"variables\":" << vars << "}";
        sendEvent(ev.str());
        return;
    }

    // Check if it's an object/array reference
    auto objIt = objRefMap_.find(ref);
    if (objIt != objRefMap_.end()) {
        ValuePtr val = objIt->second;
        std::ostringstream ev;
        ev << "{\"event\":\"response\",\"cmd\":\"variables\",\"variables\":[";
        bool first = true;

        if (val->type == ValueType::ARRAY) {
            for (size_t i = 0; i < val->arrayValue.size(); i++) {
                if (!first) ev << ",";
                first = false;
                auto vj = valueToJson(val->arrayValue[i]);
                ev << "{\"name\":\"[" << i << "]\",\"info\":" << vj << "}";
            }
        } else if (val->type == ValueType::OBJECT || val->type == ValueType::HASHMAP) {
            for (auto& [k, v] : val->objectValue) {
                if (!first) ev << ",";
                first = false;
                auto vj = valueToJson(v);
                ev << "{\"name\":\"" << escapeJson(k) << "\",\"info\":" << vj << "}";
            }
        } else if (val->type == ValueType::INSTANCE) {
            for (auto& [k, v] : val->properties) {
                if (!first) ev << ",";
                first = false;
                auto vj = valueToJson(v);
                ev << "{\"name\":\"" << escapeJson(k) << "\",\"info\":" << vj << "}";
            }
        }

        ev << "]}";
        sendEvent(ev.str());
        return;
    }

    sendEvent("{\"event\":\"response\",\"cmd\":\"variables\",\"variables\":[]}");
}

void Debugger::handleEvaluate(const std::string& json) {
    std::string expr = extractJsonString(json, "expr");
    int frameId = extractJsonInt(json, "frameId");

    if (expr.empty()) {
        sendEvent("{\"event\":\"response\",\"cmd\":\"evaluate\",\"success\":false,\"error\":\"Empty expression\"}");
        return;
    }

    // Try to look up the expression as a variable name first
    std::shared_ptr<Environment> env;
    if (frameId >= 0 && frameId < (int)callStack_.size()) {
        env = callStack_[frameId].env;
    } else if (!callStack_.empty()) {
        env = callStack_.back().env;
    }

    if (env) {
        ValuePtr val = env->get(expr);
        if (val) {
            auto vj = valueToJson(val);
            std::ostringstream ev;
            ev << "{\"event\":\"response\",\"cmd\":\"evaluate\",\"success\":true,\"result\":" << vj << "}";
            sendEvent(ev.str());
            return;
        }
    }

    sendEvent("{\"event\":\"response\",\"cmd\":\"evaluate\",\"success\":false,\"error\":\"Cannot evaluate: " + escapeJson(expr) + "\"}");
}

void Debugger::handleDisconnect() {
    active_ = false;
}

// ========================= Main Run Loop =========================

void Debugger::run(const std::string& scriptFile) {
#ifdef _WIN32
    // Set stdin/stderr to binary mode to avoid CR/LF issues
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stderr), _O_BINARY);
#endif

    active_ = true;

    // Send initialized event
    sendEvent("{\"event\":\"initialized\"}");

    // Wait for initial configuration (setBreakpoints, configurationDone)
    while (active_) {
        std::string cmd = readCommand();
        if (cmd.find("\"cmd\":\"configurationDone\"") != std::string::npos) {
            break;
        }
        handleCommand(cmd);
    }

    // Push the top-level frame
    std::string absPath = std::filesystem::absolute(scriptFile).string();
    pushFrame("<main>", absPath, 1, 0, nullptr);

    // Send a "started" event
    sendEvent("{\"event\":\"started\"}");

    // The actual script execution is done by the caller (main.cpp)
    // This method just sets up the initial debug protocol exchange
}

} // namespace versscript
