#pragma once
#include "runtime/value.h"
#include "runtime/environment.h"
#include "parser/ast.h"
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <mutex>
#include <atomic>
#include <functional>

namespace versscript {

class Runtime; // Forward declaration

enum class StepMode {
    NONE,       // Running freely
    STEP_IN,    // Step into next statement
    STEP_OVER,  // Step over (same or lower depth)
    STEP_OUT,   // Step out (lower depth)
    PAUSE,      // Pause requested
};

struct BreakpointInfo {
    int line = 0;
    std::string condition;     // Conditional breakpoint expression
    std::string hitCondition;  // Hit count condition (e.g., "5", ">3", ">=10", "%2")
    std::string logMessage;    // Logpoint message (with {expr} interpolation)
    int hitCount = 0;          // Current hit count
    bool verified = true;
};

struct StackFrame {
    int id;
    std::string name;
    std::string file;
    int line;
    int column;
    std::shared_ptr<Environment> env;
};

class Debugger {
public:
    Debugger();
    ~Debugger();

    // Main debug hook — called before each node evaluation
    void onEval(ASTNodePtr node, std::shared_ptr<Environment> env);

    // Exception hook — called when an exception is thrown
    // Returns true if the debugger wants to pause (exception breakpoint hit)
    bool onException(const std::string& message, const std::string& file, int line, bool isCaught);

    // Frame management
    void pushFrame(const std::string& name, const std::string& file, int line, int col, std::shared_ptr<Environment> env);
    void popFrame();

    // Start the debug session
    void run(const std::string& scriptFile);

    // Set the runtime pointer for expression evaluation
    void setRuntime(Runtime* rt) { runtime_ = rt; }

    // Called by runtime to redirect print output
    void sendOutput(const std::string& text, const std::string& category = "stdout");

    // Send a protocol event
    void sendEvent(const std::string& json);

    // Track loaded source files
    void addLoadedSource(const std::string& path);

    bool isActive() const { return active_; }

private:
    // Breakpoint management — file -> (line -> info)
    std::unordered_map<std::string, std::unordered_map<int, BreakpointInfo>> breakpoints_;

    // Exception breakpoint filters
    bool breakOnAllExceptions_ = false;
    bool breakOnUncaughtExceptions_ = false;

    // State
    std::atomic<bool> active_{false};
    std::atomic<StepMode> stepMode_{StepMode::NONE};
    int stepDepth_ = 0;
    int lastStoppedLine_ = -1;
    std::string lastStoppedFile_;
    std::vector<StackFrame> callStack_;
    int nextFrameId_ = 0;
    std::mutex mutex_;

    // Runtime pointer for expression evaluation
    Runtime* runtime_ = nullptr;

    // Variable reference tracking
    int nextVarRef_ = 1;
    std::unordered_map<int, std::shared_ptr<Environment>> varRefMap_;
    std::unordered_map<int, ValuePtr> objRefMap_;

    // Loaded sources
    std::vector<std::string> loadedSources_;

    // Communication
    std::string readCommand();
    void handleCommand(const std::string& cmd);

    // Check if we should stop at this location
    bool shouldStop(const std::string& file, int line);

    // Check breakpoint conditions (returns true if should stop, false if should skip)
    bool checkBreakpointConditions(BreakpointInfo& bp, std::shared_ptr<Environment> env);

    // Evaluate an expression string in the given environment
    ValuePtr evaluateExpression(const std::string& expr, std::shared_ptr<Environment> env);

    // Interpolate logpoint message: replaces {expr} with evaluated values
    std::string interpolateLogMessage(const std::string& msg, std::shared_ptr<Environment> env);

    // Pause execution and wait for resume command
    void pauseAndWait(const std::string& reason, const std::string& file, int line,
                      const std::string& description = "", const std::string& text = "");

    // Command handlers
    void handleSetBreakpoints(const std::string& json);
    void handleSetExceptionBreakpoints(const std::string& json);
    void handleContinue();
    void handleStepOver();
    void handleStepIn();
    void handleStepOut();
    void handlePause();
    void handleStackTrace();
    void handleScopes(const std::string& json);
    void handleVariables(const std::string& json);
    void handleEvaluate(const std::string& json);
    void handleSetVariable(const std::string& json);
    void handleLoadedSources();
    void handleSource(const std::string& json);
    void handleDisconnect();

    // JSON helpers
    std::string escapeJson(const std::string& s);
    std::string valueToJson(ValuePtr val, int depth = 0);
    std::string variablesToJson(std::shared_ptr<Environment> env);

    // Normalize file path for consistent comparison
    std::string normalizePath(const std::string& p) const;
};

} // namespace versscript
