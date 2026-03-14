#pragma once
#include <string>
#include <vector>
#include <unordered_set>

namespace versscript {

class Sandbox {
public:
    Sandbox() = default;
    
    // Enable/disable sandboxing
    void setEnabled(bool enabled) { enabled_ = enabled; }
    bool isEnabled() const { return enabled_; }
    
    // File access control
    void addAllowedPath(const std::string& path);
    bool isPathAllowed(const std::string& path) const;
    
    // Network access control
    void addAllowedHost(const std::string& host);
    bool isHostAllowed(const std::string& host) const;
    
    // Command execution control
    void addAllowedCommand(const std::string& cmd);
    bool isCommandAllowed(const std::string& cmd) const;
    
    // Resource limits
    void setMaxMemory(size_t bytes) { maxMemory_ = bytes; }
    void setMaxCpuTime(double seconds) { maxCpuTime_ = seconds; }
    void setMaxFileSize(size_t bytes) { maxFileSize_ = bytes; }
    void setMaxOpenFiles(int count) { maxOpenFiles_ = count; }
    void setMaxThreads(int count) { maxThreads_ = count; }
    
    size_t maxMemory() const { return maxMemory_; }
    double maxCpuTime() const { return maxCpuTime_; }
    size_t maxFileSize() const { return maxFileSize_; }
    int maxOpenFiles() const { return maxOpenFiles_; }
    int maxThreads() const { return maxThreads_; }
    
    // Operation counting for loop protection
    void setMaxIterations(int max) { maxOps_ = max; }
    int maxIterations() const { return maxOps_; }
    void incrementOps() { if (enabled_ && maxOps_ > 0 && ++opsCount_ > maxOps_) { opsCount_ = 0; } }
    void resetOps() { opsCount_ = 0; }

private:
    bool enabled_ = false;
    std::unordered_set<std::string> allowedPaths_;
    std::unordered_set<std::string> allowedHosts_;
    std::unordered_set<std::string> allowedCommands_;
    
    size_t maxMemory_ = 0;           // 0 = unlimited
    double maxCpuTime_ = 0;          // 0 = unlimited
    size_t maxFileSize_ = 0;         // 0 = unlimited
    int maxOpenFiles_ = 0;           // 0 = unlimited
    int maxOps_ = 10000000;          // default 10M iterations
    int opsCount_ = 0;
    int maxThreads_ = 0;             // 0 = unlimited
};

} // namespace versscript
