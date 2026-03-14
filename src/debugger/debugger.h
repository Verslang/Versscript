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

namespace versscript {

enum class StepMode {
    NONE,       // Running freely
    STEP_IN,    // Step into next statement
    STEP_OVER,  // Step over (same or lower depth)
    STEP_OUT,   // Step out (lower depth)
    PAUSE,      // Pause requested
};

struct StackFrame {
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

    // Frame management
    void pushFrame(const std::string& name, const std::string& file, int line, int col, std::shared_ptr<Environment> env);
    void popFrame();

    // Start the debug session — reads commands from stdin, writes events to stdout
    void run(const std::string& scriptFile);

    // Called by runtime to redirect print output
    void sendOutput(const std::string& text, const std::string& category = "stdout");

    // Send a protocol event
    void sendEvent(const std::string& json);

    bool isActive() const { return active_; }

private:
    // Breakpoint management
    std::unordered_map<std::string, std::unordered_set<int>> breakpoints_; // file -> line set

    // State
    std::atomic<bool> active_{false};
    std::atomic<StepMode> stepMode_{StepMode::NONE};
    int stepDepth_ = 0;
    int lastStoppedLine_ = -1;
    std::string lastStoppedFile_;
    std::vector<StackFrame> callStack_;
    std::mutex mutex_;

    // Variable reference tracking
    int nextVarRef_ = 1;
    std::unordered_map<int, std::shared_ptr<Environment>> varRefMap_;
    std::unordered_map<int, ValuePtr> objRefMap_;

    // Communication
    std::string readCommand();
    void handleCommand(const std::string& cmd);

    // Check if we should stop at this location
    bool shouldStop(const std::string& file, int line);

    // Pause execution and wait for resume command
    void pauseAndWait(const std::string& reason, const std::string& file, int line);

    // Command handlers
    void handleSetBreakpoints(const std::string& json);
    void handleContinue();
    void handleStepOver();
    void handleStepIn();
    void handleStepOut();
    void handlePause();
    void handleStackTrace();
    void handleScopes(const std::string& json);
    void handleVariables(const std::string& json);
    void handleEvaluate(const std::string& json);
    void handleDisconnect();

    // JSON helpers
    std::string escapeJson(const std::string& s);
    std::string valueToJson(ValuePtr val, int depth = 0);
    std::string variablesToJson(std::shared_ptr<Environment> env);
};

} // namespace versscript
