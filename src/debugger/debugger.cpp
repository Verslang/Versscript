#include "debugger.h"
#include "runtime/runtime.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <cstring>
#include <fstream>
#include <regex>

#ifdef _WIN32
#define NOMINMAX
#include <io.h>
#include <fcntl.h>
#endif

namespace versscript {

Debugger::Debugger() {}
Debugger::~Debugger() {}

// ========================= Path Normalization =========================

std::string Debugger::normalizePath(const std::string& p) const {
    std::string result = p;
    // Normalize separators to backslash on Windows, forward slash elsewhere
#ifdef _WIN32
    std::replace(result.begin(), result.end(), '/', '\\');
#else
    std::replace(result.begin(), result.end(), '\\', '/');
#endif
    // Lowercase drive letter on Windows for consistent comparison
#ifdef _WIN32
    if (result.size() >= 2 && result[1] == ':' && std::isupper(result[0])) {
        result[0] = std::tolower(result[0]);
    }
#endif
    return result;
}

// ========================= Communication =========================

void Debugger::sendEvent(const std::string& json) {
    std::cerr << json << "\n" << std::flush;
}

std::string Debugger::readCommand() {
    std::string line;
    if (!std::getline(std::cin, line)) {
        return "{\"cmd\":\"disconnect\"}";
    }
    // Trim trailing \r if present (Windows line endings)
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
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
            case '\b': result += "\\b"; break;
            case '\f': result += "\\f"; break;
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
    if (!val) return "{\"type\":\"undefined\",\"value\":\"undefined\"}";
    if (depth > 5) return "{\"type\":\"...\",\"value\":\"...\"}";

    std::ostringstream os;
    switch (val->type) {
        case ValueType::INTEGER:
            os << "{\"type\":\"int\",\"value\":\"" << val->intValue << "\"}";
            break;
        case ValueType::FLOAT: {
            os << "{\"type\":\"float\",\"value\":\"";
            // Format float nicely
            double fv = val->floatValue;
            if (fv == (int64_t)fv && fv >= -1e15 && fv <= 1e15) {
                os << (int64_t)fv << ".0";
            } else {
                os << fv;
            }
            os << "\"}";
            break;
        }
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
            // Show first few elements in preview
            std::string preview = "Array[" + std::to_string(val->arrayValue.size()) + "]";
            if (!val->arrayValue.empty() && val->arrayValue.size() <= 5) {
                preview += " [";
                for (size_t i = 0; i < val->arrayValue.size() && i < 5; i++) {
                    if (i > 0) preview += ", ";
                    if (val->arrayValue[i]) {
                        if (val->arrayValue[i]->type == ValueType::STRING)
                            preview += "\"" + val->arrayValue[i]->stringValue.substr(0, 20) + "\"";
                        else if (val->arrayValue[i]->type == ValueType::INTEGER)
                            preview += std::to_string(val->arrayValue[i]->intValue);
                        else if (val->arrayValue[i]->type == ValueType::BOOLEAN)
                            preview += val->arrayValue[i]->boolValue ? "true" : "false";
                        else
                            preview += "...";
                    }
                }
                preview += "]";
            }
            os << "{\"type\":\"array\",\"value\":\"" << escapeJson(preview) << "\",\"ref\":" << ref
               << ",\"indexedVariables\":" << val->arrayValue.size() << "}";
            break;
        }
        case ValueType::OBJECT: {
            int ref = nextVarRef_++;
            objRefMap_[ref] = val;
            os << "{\"type\":\"object\",\"value\":\"Object{" << val->objectValue.size()
               << "}\",\"ref\":" << ref
               << ",\"namedVariables\":" << val->objectValue.size() << "}";
            break;
        }
        case ValueType::HASHMAP: {
            int ref = nextVarRef_++;
            objRefMap_[ref] = val;
            os << "{\"type\":\"hashmap\",\"value\":\"HashMap{" << val->objectValue.size()
               << "}\",\"ref\":" << ref
               << ",\"namedVariables\":" << val->objectValue.size() << "}";
            break;
        }
        case ValueType::INSTANCE: {
            int ref = nextVarRef_++;
            objRefMap_[ref] = val;
            os << "{\"type\":\"" << escapeJson(val->className) << "\",\"value\":\""
               << escapeJson(val->className) << " {" << val->properties.size()
               << "}\",\"ref\":" << ref
               << ",\"namedVariables\":" << val->properties.size() << "}";
            break;
        }
        case ValueType::FUNCTION:
            os << "{\"type\":\"function\",\"value\":\"function "
               << escapeJson(val->funcName.empty() ? "(anonymous)" : val->funcName)
               << "(" << val->params.size() << " params)\"}";
            break;
        case ValueType::NATIVE_FUNCTION:
            os << "{\"type\":\"function\",\"value\":\"[native function]\"}";
            break;
        case ValueType::CLASS:
            os << "{\"type\":\"class\",\"value\":\"class "
               << escapeJson(val->classDef ? val->classDef->name : "?") << "\"}";
            break;
        default:
            os << "{\"type\":\"unknown\",\"value\":\"" << escapeJson(val->toString()) << "\"}";
    }
    return os.str();
}

std::string Debugger::variablesToJson(std::shared_ptr<Environment> env) {
    if (!env) return "[]";
    auto names = env->getNames();

    // Sort variable names for consistent display
    std::sort(names.begin(), names.end());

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

    // Handle escaped characters within the string value
    std::string result;
    bool escaped = false;
    for (size_t i = pos; i < json.size(); i++) {
        if (escaped) {
            switch (json[i]) {
                case '"':  result += '"'; break;
                case '\\': result += '\\'; break;
                case 'n':  result += '\n'; break;
                case 'r':  result += '\r'; break;
                case 't':  result += '\t'; break;
                default:   result += json[i]; break;
            }
            escaped = false;
        } else if (json[i] == '\\') {
            escaped = true;
        } else if (json[i] == '"') {
            break;
        } else {
            result += json[i];
        }
    }
    return result;
}

static int extractJsonInt(const std::string& json, const std::string& key) {
    std::string searchKey = "\"" + key + "\":";
    auto pos = json.find(searchKey);
    if (pos == std::string::npos) return -1;
    pos += searchKey.size();
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t')) pos++;
    std::string num;
    if (pos < json.size() && json[pos] == '-') {
        num += '-';
        pos++;
    }
    while (pos < json.size() && json[pos] >= '0' && json[pos] <= '9') {
        num += json[pos++];
    }
    return num.empty() ? -1 : std::stoi(num);
}

static bool extractJsonBool(const std::string& json, const std::string& key, bool defaultVal = false) {
    std::string searchKey = "\"" + key + "\":";
    auto pos = json.find(searchKey);
    if (pos == std::string::npos) return defaultVal;
    pos += searchKey.size();
    while (pos < json.size() && json[pos] == ' ') pos++;
    if (pos + 4 <= json.size() && json.substr(pos, 4) == "true") return true;
    if (pos + 5 <= json.size() && json.substr(pos, 5) == "false") return false;
    return defaultVal;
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
        token.erase(0, token.find_first_not_of(" \t"));
        token.erase(token.find_last_not_of(" \t") + 1);
        if (!token.empty()) {
            try { result.push_back(std::stoi(token)); } catch (...) {}
        }
    }
    return result;
}

static std::vector<std::string> extractJsonStringArray(const std::string& json, const std::string& key) {
    std::vector<std::string> result;
    std::string searchKey = "\"" + key + "\":[";
    auto pos = json.find(searchKey);
    if (pos == std::string::npos) return result;
    pos += searchKey.size();
    auto end = json.find(']', pos);
    if (end == std::string::npos) return result;
    std::string arr = json.substr(pos, end - pos);
    // Parse string array ["a","b","c"]
    size_t i = 0;
    while (i < arr.size()) {
        auto qStart = arr.find('"', i);
        if (qStart == std::string::npos) break;
        auto qEnd = arr.find('"', qStart + 1);
        if (qEnd == std::string::npos) break;
        result.push_back(arr.substr(qStart + 1, qEnd - qStart - 1));
        i = qEnd + 1;
    }
    return result;
}

// Extract a breakpoint object array: [{line:N,condition:"...",hitCondition:"...",logMessage:"..."},...]
static std::vector<BreakpointInfo> extractBreakpoints(const std::string& json) {
    std::vector<BreakpointInfo> result;
    std::string searchKey = "\"breakpoints\":[";
    auto pos = json.find(searchKey);
    if (pos == std::string::npos) {
        // Fall back to simple lines array
        auto lines = extractJsonIntArray(json, "lines");
        for (int line : lines) {
            BreakpointInfo bp;
            bp.line = line;
            result.push_back(bp);
        }
        return result;
    }
    pos += searchKey.size();

    // Find matching closing bracket
    int depth = 1;
    size_t end = pos;
    while (end < json.size() && depth > 0) {
        if (json[end] == '[') depth++;
        else if (json[end] == ']') depth--;
        if (depth > 0) end++;
    }

    std::string arr = json.substr(pos, end - pos);

    // Parse each {line:N,...} object
    size_t objStart = 0;
    while (objStart < arr.size()) {
        auto braceStart = arr.find('{', objStart);
        if (braceStart == std::string::npos) break;
        auto braceEnd = arr.find('}', braceStart);
        if (braceEnd == std::string::npos) break;

        std::string obj = arr.substr(braceStart, braceEnd - braceStart + 1);
        BreakpointInfo bp;
        bp.line = extractJsonInt(obj, "line");
        bp.condition = extractJsonString(obj, "condition");
        bp.hitCondition = extractJsonString(obj, "hitCondition");
        bp.logMessage = extractJsonString(obj, "logMessage");
        if (bp.line > 0) {
            result.push_back(bp);
        }
        objStart = braceEnd + 1;
    }
    return result;
}

// ========================= Expression Evaluation =========================

ValuePtr Debugger::evaluateExpression(const std::string& expr, std::shared_ptr<Environment> env) {
    if (!runtime_ || !env || expr.empty()) return nullptr;

    try {
        Lexer lexer(expr, "<eval>");
        auto tokens = lexer.tokenize();
        Parser parser(tokens, "<eval>");
        auto ast = parser.parse();
        if (!ast || ast->children.empty()) return nullptr;

        // Evaluate the first expression
        auto node = ast->children[0];
        // If it's an expression statement, unwrap it
        if (node->type == NodeType::EXPRESSION_STMT && node->left) {
            node = node->left;
        }

        // Temporarily disable debugger to prevent recursion
        auto* savedDebugger = runtime_->debugger();
        runtime_->setDebugger(nullptr);

        ValuePtr result;
        try {
            result = runtime_->eval(node, env);
        } catch (const std::exception& e) {
            runtime_->setDebugger(savedDebugger);
            // Return the error as a string value for display
            return Value::makeString(std::string("Error: ") + e.what());
        }

        runtime_->setDebugger(savedDebugger);
        return result;
    } catch (...) {
        return nullptr;
    }
}

std::string Debugger::interpolateLogMessage(const std::string& msg, std::shared_ptr<Environment> env) {
    std::string result;
    size_t i = 0;
    while (i < msg.size()) {
        if (msg[i] == '{') {
            auto close = msg.find('}', i + 1);
            if (close != std::string::npos) {
                std::string expr = msg.substr(i + 1, close - i - 1);
                ValuePtr val = evaluateExpression(expr, env);
                if (val) {
                    if (val->type == ValueType::STRING)
                        result += val->stringValue;
                    else
                        result += val->toString();
                } else {
                    result += "{" + expr + "}";
                }
                i = close + 1;
            } else {
                result += msg[i++];
            }
        } else {
            result += msg[i++];
        }
    }
    return result;
}

// ========================= Breakpoint Condition Checking =========================

bool Debugger::checkBreakpointConditions(BreakpointInfo& bp, std::shared_ptr<Environment> env) {
    // Increment hit count
    bp.hitCount++;

    // Check condition expression
    if (!bp.condition.empty()) {
        ValuePtr condResult = evaluateExpression(bp.condition, env);
        if (!condResult || !condResult->toBool()) {
            return false; // Condition not met
        }
    }

    // Check hit condition
    if (!bp.hitCondition.empty()) {
        std::string hc = bp.hitCondition;
        int hitTarget = 0;

        // Parse formats: "5", ">3", ">=10", "<5", "<=5", "%2", "==5"
        if (hc[0] == '>' && hc.size() > 1) {
            if (hc[1] == '=') {
                hitTarget = std::stoi(hc.substr(2));
                if (bp.hitCount < hitTarget) return false;
            } else {
                hitTarget = std::stoi(hc.substr(1));
                if (bp.hitCount <= hitTarget) return false;
            }
        } else if (hc[0] == '<' && hc.size() > 1) {
            if (hc[1] == '=') {
                hitTarget = std::stoi(hc.substr(2));
                if (bp.hitCount > hitTarget) return false;
            } else {
                hitTarget = std::stoi(hc.substr(1));
                if (bp.hitCount >= hitTarget) return false;
            }
        } else if (hc[0] == '%' && hc.size() > 1) {
            hitTarget = std::stoi(hc.substr(1));
            if (hitTarget <= 0 || (bp.hitCount % hitTarget) != 0) return false;
        } else if (hc[0] == '=' && hc.size() > 1 && hc[1] == '=') {
            hitTarget = std::stoi(hc.substr(2));
            if (bp.hitCount != hitTarget) return false;
        } else {
            // Plain number — break when hitCount equals it
            try {
                hitTarget = std::stoi(hc);
                if (bp.hitCount != hitTarget) return false;
            } catch (...) {
                // Invalid hit condition
            }
        }
    }

    // Check if it's a logpoint
    if (!bp.logMessage.empty()) {
        // Logpoints output a message but don't break
        std::string message = interpolateLogMessage(bp.logMessage, env);
        sendOutput(message + "\n", "console");
        return false; // Don't break
    }

    return true; // Should break
}

// ========================= Debug Hook =========================

void Debugger::onEval(ASTNodePtr node, std::shared_ptr<Environment> env) {
    if (!active_ || !node) return;

    int line = node->token.line;
    std::string file = node->token.filename;
    if (line <= 0 || file.empty()) return;

    // Only break on statement-level nodes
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
            return;
    }

    // Update top stack frame
    if (!callStack_.empty()) {
        callStack_.back().line = line;
        callStack_.back().env = env;
        if (!file.empty()) callStack_.back().file = file;
    }

    // Normalize file path for comparison
    std::string normalizedFile = normalizePath(file);

    // Check breakpoints first
    bool hitBreakpoint = false;
    auto bpIt = breakpoints_.find(normalizedFile);
    if (bpIt != breakpoints_.end()) {
        auto lineIt = bpIt->second.find(line);
        if (lineIt != bpIt->second.end()) {
            if (checkBreakpointConditions(lineIt->second, env)) {
                hitBreakpoint = true;
            }
        }
    }

    // Check stepping
    bool hitStep = false;
    if (!hitBreakpoint) {
        StepMode mode = stepMode_.load();
        int depth = (int)callStack_.size();
        switch (mode) {
            case StepMode::PAUSE:
                hitStep = true;
                break;
            case StepMode::STEP_IN:
                hitStep = (normalizedFile != normalizePath(lastStoppedFile_) || line != lastStoppedLine_);
                break;
            case StepMode::STEP_OVER:
                hitStep = depth <= stepDepth_ &&
                          (normalizedFile != normalizePath(lastStoppedFile_) || line != lastStoppedLine_);
                break;
            case StepMode::STEP_OUT:
                hitStep = depth < stepDepth_;
                break;
            default:
                break;
        }
    }

    if (hitBreakpoint || hitStep) {
        std::string reason = hitBreakpoint ? "breakpoint" : "step";
        if (stepMode_.load() == StepMode::PAUSE) reason = "pause";
        pauseAndWait(reason, file, line);
    }
}

bool Debugger::shouldStop(const std::string& file, int line) {
    // This method is now simplified — main logic is in onEval
    return false;
}

// ========================= Exception Hook =========================

bool Debugger::onException(const std::string& message, const std::string& file, int line, bool isCaught) {
    if (!active_) return false;

    bool shouldBreak = false;
    if (breakOnAllExceptions_) {
        shouldBreak = true;
    } else if (breakOnUncaughtExceptions_ && !isCaught) {
        shouldBreak = true;
    }

    if (shouldBreak) {
        // Update stack frame
        if (!callStack_.empty()) {
            callStack_.back().line = line;
        }
        pauseAndWait("exception", file, line, message, message);
        return true;
    }
    return false;
}

// ========================= Source Tracking =========================

void Debugger::addLoadedSource(const std::string& path) {
    std::string normalized = normalizePath(path);
    for (auto& s : loadedSources_) {
        if (normalizePath(s) == normalized) return; // Already tracked
    }
    loadedSources_.push_back(path);
    // Send loadedSource event
    std::ostringstream ev;
    ev << "{\"event\":\"loadedSource\",\"reason\":\"new\",\"source\":{\"name\":\""
       << escapeJson(std::filesystem::path(path).filename().string())
       << "\",\"path\":\"" << escapeJson(path) << "\"}}";
    sendEvent(ev.str());
}

// ========================= Frame Management =========================

void Debugger::pushFrame(const std::string& name, const std::string& file, int line, int col, std::shared_ptr<Environment> env) {
    int id = nextFrameId_++;
    callStack_.push_back({id, name, file, line, col, env});
}

void Debugger::popFrame() {
    if (!callStack_.empty()) {
        callStack_.pop_back();
    }
}

// ========================= Pause/Resume =========================

void Debugger::pauseAndWait(const std::string& reason, const std::string& file, int line,
                            const std::string& description, const std::string& text) {
    stepMode_ = StepMode::NONE;
    lastStoppedLine_ = line;
    lastStoppedFile_ = file;

    // Clear variable references from previous stop
    varRefMap_.clear();
    objRefMap_.clear();
    nextVarRef_ = 1;

    // Send stopped event with full details
    std::ostringstream ev;
    ev << "{\"event\":\"stopped\",\"reason\":\"" << escapeJson(reason)
       << "\",\"file\":\"" << escapeJson(file)
       << "\",\"line\":" << line
       << ",\"threadId\":1"
       << ",\"allThreadsStopped\":true";
    if (!description.empty()) {
        ev << ",\"description\":\"" << escapeJson(description) << "\"";
    }
    if (!text.empty()) {
        ev << ",\"text\":\"" << escapeJson(text) << "\"";
    }
    ev << "}";
    sendEvent(ev.str());

    // Wait for resume command
    while (active_) {
        std::string cmd = readCommand();
        if (cmd.empty()) continue;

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
            handleCommand(cmd);
        }
    }
}

void Debugger::sendOutput(const std::string& text, const std::string& category) {
    if (!active_) return;
    std::ostringstream ev;
    ev << "{\"event\":\"output\",\"category\":\"" << escapeJson(category)
       << "\",\"text\":\"" << escapeJson(text) << "\"}";
    sendEvent(ev.str());
}

// ========================= Command Dispatch =========================

void Debugger::handleCommand(const std::string& cmd) {
    if (cmd.find("\"cmd\":\"setBreakpoints\"") != std::string::npos) {
        handleSetBreakpoints(cmd);
    } else if (cmd.find("\"cmd\":\"setExceptionBreakpoints\"") != std::string::npos) {
        handleSetExceptionBreakpoints(cmd);
    } else if (cmd.find("\"cmd\":\"stackTrace\"") != std::string::npos) {
        handleStackTrace();
    } else if (cmd.find("\"cmd\":\"scopes\"") != std::string::npos) {
        handleScopes(cmd);
    } else if (cmd.find("\"cmd\":\"variables\"") != std::string::npos) {
        handleVariables(cmd);
    } else if (cmd.find("\"cmd\":\"evaluate\"") != std::string::npos) {
        handleEvaluate(cmd);
    } else if (cmd.find("\"cmd\":\"setVariable\"") != std::string::npos) {
        handleSetVariable(cmd);
    } else if (cmd.find("\"cmd\":\"loadedSources\"") != std::string::npos) {
        handleLoadedSources();
    } else if (cmd.find("\"cmd\":\"source\"") != std::string::npos) {
        handleSource(cmd);
    } else if (cmd.find("\"cmd\":\"pause\"") != std::string::npos) {
        handlePause();
    }
}

// ========================= Command Handlers =========================

void Debugger::handleSetBreakpoints(const std::string& json) {
    std::string file = extractJsonString(json, "file");
    std::string normalizedFile = normalizePath(file);

    // Clear existing breakpoints for this file
    breakpoints_[normalizedFile].clear();

    // Parse breakpoints with conditions
    auto bps = extractBreakpoints(json);

    std::ostringstream ev;
    ev << "{\"event\":\"response\",\"cmd\":\"setBreakpoints\",\"breakpoints\":[";
    bool first = true;
    for (auto& bp : bps) {
        breakpoints_[normalizedFile][bp.line] = bp;

        if (!first) ev << ",";
        first = false;
        ev << "{\"line\":" << bp.line << ",\"verified\":true";
        if (!bp.condition.empty()) ev << ",\"condition\":\"" << escapeJson(bp.condition) << "\"";
        if (!bp.hitCondition.empty()) ev << ",\"hitCondition\":\"" << escapeJson(bp.hitCondition) << "\"";
        if (!bp.logMessage.empty()) ev << ",\"logMessage\":\"" << escapeJson(bp.logMessage) << "\"";
        ev << "}";
    }
    ev << "]}";
    sendEvent(ev.str());
}

void Debugger::handleSetExceptionBreakpoints(const std::string& json) {
    auto filters = extractJsonStringArray(json, "filters");
    breakOnAllExceptions_ = false;
    breakOnUncaughtExceptions_ = false;

    for (auto& filter : filters) {
        if (filter == "all" || filter == "raised") {
            breakOnAllExceptions_ = true;
        } else if (filter == "uncaught") {
            breakOnUncaughtExceptions_ = true;
        }
    }

    sendEvent("{\"event\":\"response\",\"cmd\":\"setExceptionBreakpoints\"}");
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
        ev << "{\"id\":" << f.id
           << ",\"name\":\"" << escapeJson(f.name)
           << "\",\"file\":\"" << escapeJson(f.file)
           << "\",\"line\":" << f.line
           << ",\"column\":" << f.column
           << ",\"source\":{\"name\":\""
           << escapeJson(std::filesystem::path(f.file).filename().string())
           << "\",\"path\":\"" << escapeJson(f.file) << "\"}}";
    }
    ev << "],\"totalFrames\":" << callStack_.size() << "}";
    sendEvent(ev.str());
}

void Debugger::handleScopes(const std::string& json) {
    int frameId = extractJsonInt(json, "frameId");

    // Find the frame by id
    StackFrame* targetFrame = nullptr;
    for (auto& frame : callStack_) {
        if (frame.id == frameId) {
            targetFrame = &frame;
            break;
        }
    }

    if (!targetFrame || !targetFrame->env) {
        sendEvent("{\"event\":\"response\",\"cmd\":\"scopes\",\"scopes\":[]}");
        return;
    }

    // Local scope
    int localRef = nextVarRef_++;
    varRefMap_[localRef] = targetFrame->env;

    // Closure scope (parent of local, if it exists and isn't the global)
    auto parentEnv = targetFrame->env->getParent();

    // Global scope — walk to root
    auto env = targetFrame->env;
    while (env->getParent()) env = env->getParent();
    int globalRef = nextVarRef_++;
    varRefMap_[globalRef] = env;

    std::ostringstream ev;
    ev << "{\"event\":\"response\",\"cmd\":\"scopes\",\"scopes\":[";
    ev << "{\"name\":\"Local\",\"ref\":" << localRef << ",\"expensive\":false,\"presentationHint\":\"locals\"}";

    // Add closure scope if it's different from local and global
    if (parentEnv && parentEnv != env && parentEnv->getParent()) {
        int closureRef = nextVarRef_++;
        varRefMap_[closureRef] = parentEnv;
        ev << ",{\"name\":\"Closure\",\"ref\":" << closureRef << ",\"expensive\":false,\"presentationHint\":\"arguments\"}";
    }

    ev << ",{\"name\":\"Global\",\"ref\":" << globalRef << ",\"expensive\":true,\"presentationHint\":\"globals\"}";
    ev << "]}";
    sendEvent(ev.str());
}

void Debugger::handleVariables(const std::string& json) {
    int ref = extractJsonInt(json, "ref");
    int start = extractJsonInt(json, "start");
    int count = extractJsonInt(json, "count");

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
            size_t startIdx = (start >= 0) ? (size_t)start : 0;
            size_t endIdx = (count > 0) ? std::min(startIdx + (size_t)count, val->arrayValue.size())
                                        : val->arrayValue.size();
            for (size_t i = startIdx; i < endIdx; i++) {
                if (!first) ev << ",";
                first = false;
                auto vj = valueToJson(val->arrayValue[i]);
                ev << "{\"name\":\"[" << i << "]\",\"info\":" << vj << "}";
            }
            // Add length property
            if (start < 0 || start == 0) {
                if (!first) ev << ",";
                ev << "{\"name\":\"length\",\"info\":{\"type\":\"int\",\"value\":\""
                   << val->arrayValue.size() << "\"}}";
            }
        } else if (val->type == ValueType::OBJECT || val->type == ValueType::HASHMAP) {
            for (auto& [k, v] : val->objectValue) {
                if (!first) ev << ",";
                first = false;
                auto vj = valueToJson(v);
                ev << "{\"name\":\"" << escapeJson(k) << "\",\"info\":" << vj << "}";
            }
        } else if (val->type == ValueType::INSTANCE) {
            // Show class name as first "property"
            if (!first) ev << ",";
            first = false;
            ev << "{\"name\":\"[[Class]]\",\"info\":{\"type\":\"string\",\"value\":\"\\\""
               << escapeJson(val->className) << "\\\"\"}}";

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
    std::string context = extractJsonString(json, "context"); // "watch", "repl", "hover"

    if (expr.empty()) {
        sendEvent("{\"event\":\"response\",\"cmd\":\"evaluate\",\"success\":false,\"error\":\"Empty expression\"}");
        return;
    }

    // Find the appropriate environment
    std::shared_ptr<Environment> env;
    for (auto& frame : callStack_) {
        if (frame.id == frameId && frame.env) {
            env = frame.env;
            break;
        }
    }
    if (!env && !callStack_.empty()) {
        env = callStack_.back().env;
    }

    if (!env) {
        sendEvent("{\"event\":\"response\",\"cmd\":\"evaluate\",\"success\":false,\"error\":\"No execution context\"}");
        return;
    }

    // Try simple variable lookup first (faster for hover)
    ValuePtr val = env->get(expr);
    if (val) {
        auto vj = valueToJson(val);
        std::ostringstream ev;
        ev << "{\"event\":\"response\",\"cmd\":\"evaluate\",\"success\":true,\"result\":" << vj << "}";
        sendEvent(ev.str());
        return;
    }

    // Try dot-notation member access (e.g., "obj.prop")
    auto dotPos = expr.find('.');
    if (dotPos != std::string::npos) {
        std::string objName = expr.substr(0, dotPos);
        std::string propName = expr.substr(dotPos + 1);
        ValuePtr objVal = env->get(objName);
        if (objVal) {
            ValuePtr propVal;
            if ((objVal->type == ValueType::OBJECT || objVal->type == ValueType::HASHMAP) &&
                objVal->objectValue.count(propName)) {
                propVal = objVal->objectValue[propName];
            } else if (objVal->type == ValueType::INSTANCE && objVal->properties.count(propName)) {
                propVal = objVal->properties[propName];
            }
            if (propVal) {
                auto vj = valueToJson(propVal);
                std::ostringstream ev;
                ev << "{\"event\":\"response\",\"cmd\":\"evaluate\",\"success\":true,\"result\":" << vj << "}";
                sendEvent(ev.str());
                return;
            }
        }
    }

    // Full expression evaluation (for watch/repl/debug console)
    if (runtime_) {
        ValuePtr result = evaluateExpression(expr, env);
        if (result) {
            auto vj = valueToJson(result);
            std::ostringstream ev;
            ev << "{\"event\":\"response\",\"cmd\":\"evaluate\",\"success\":true,\"result\":" << vj << "}";
            sendEvent(ev.str());
            return;
        }
    }

    sendEvent("{\"event\":\"response\",\"cmd\":\"evaluate\",\"success\":false,\"error\":\"Cannot evaluate: " +
              escapeJson(expr) + "\"}");
}

void Debugger::handleSetVariable(const std::string& json) {
    int ref = extractJsonInt(json, "variablesReference");
    std::string name = extractJsonString(json, "name");
    std::string value = extractJsonString(json, "value");

    if (name.empty()) {
        sendEvent("{\"event\":\"response\",\"cmd\":\"setVariable\",\"success\":false,\"error\":\"No variable name\"}");
        return;
    }

    // Find the environment for this variable reference
    auto envIt = varRefMap_.find(ref);
    if (envIt == varRefMap_.end()) {
        sendEvent("{\"event\":\"response\",\"cmd\":\"setVariable\",\"success\":false,\"error\":\"Invalid reference\"}");
        return;
    }

    auto env = envIt->second;

    // Parse the new value
    ValuePtr newVal;
    if (value == "null") {
        newVal = Value::makeNull();
    } else if (value == "true") {
        newVal = Value::makeBool(true);
    } else if (value == "false") {
        newVal = Value::makeBool(false);
    } else if (value == "none") {
        newVal = Value::makeNone();
    } else if (!value.empty() && (value[0] == '"' || value[0] == '\'')) {
        // String value — strip quotes
        newVal = Value::makeString(value.substr(1, value.size() - 2));
    } else {
        // Try as number
        try {
            if (value.find('.') != std::string::npos) {
                newVal = Value::makeFloat(std::stod(value));
            } else {
                newVal = Value::makeInt(std::stoll(value));
            }
        } catch (...) {
            // Try as expression
            if (runtime_) {
                newVal = evaluateExpression(value, env);
            }
            if (!newVal) {
                // Fall back to string
                newVal = Value::makeString(value);
            }
        }
    }

    // Set the variable
    try {
        env->set(name, newVal);
        auto vj = valueToJson(newVal);
        std::ostringstream ev;
        ev << "{\"event\":\"response\",\"cmd\":\"setVariable\",\"success\":true,\"result\":" << vj << "}";
        sendEvent(ev.str());
    } catch (const std::exception& e) {
        std::ostringstream ev;
        ev << "{\"event\":\"response\",\"cmd\":\"setVariable\",\"success\":false,\"error\":\""
           << escapeJson(e.what()) << "\"}";
        sendEvent(ev.str());
    }
}

void Debugger::handleLoadedSources() {
    std::ostringstream ev;
    ev << "{\"event\":\"response\",\"cmd\":\"loadedSources\",\"sources\":[";
    bool first = true;
    for (auto& src : loadedSources_) {
        if (!first) ev << ",";
        first = false;
        ev << "{\"name\":\"" << escapeJson(std::filesystem::path(src).filename().string())
           << "\",\"path\":\"" << escapeJson(src) << "\"}";
    }
    ev << "]}";
    sendEvent(ev.str());
}

void Debugger::handleSource(const std::string& json) {
    std::string filePath = extractJsonString(json, "path");
    if (filePath.empty()) {
        sendEvent("{\"event\":\"response\",\"cmd\":\"source\",\"success\":false}");
        return;
    }

    // Read file contents
    std::ifstream file(filePath);
    if (!file.is_open()) {
        sendEvent("{\"event\":\"response\",\"cmd\":\"source\",\"success\":false}");
        return;
    }

    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();

    std::ostringstream ev;
    ev << "{\"event\":\"response\",\"cmd\":\"source\",\"success\":true,\"content\":\""
       << escapeJson(content) << "\"}";
    sendEvent(ev.str());
}

void Debugger::handleDisconnect() {
    active_ = false;
}

// ========================= Main Run Loop =========================

void Debugger::run(const std::string& scriptFile) {
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stderr), _O_BINARY);
#endif

    active_ = true;

    // Send initialized event
    sendEvent("{\"event\":\"initialized\"}");

    // Wait for initial configuration (setBreakpoints, setExceptionBreakpoints, configurationDone)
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

    // Track the main file as a loaded source
    addLoadedSource(absPath);

    // Send started event
    sendEvent("{\"event\":\"started\"}");
}

} // namespace versscript
