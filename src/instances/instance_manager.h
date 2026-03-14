#pragma once
#include <string>
#include <unordered_map>
#include <functional>
#include <thread>
#include <memory>
#include <mutex>
#include <atomic>

namespace versscript {

struct Instance {
    std::string name;
    std::thread thread;
    std::atomic<bool> running{false};
};

class InstanceManager {
public:
    InstanceManager() = default;
    ~InstanceManager();
    
    // Create a new instance (thread)
    void createInstance(const std::string& name, std::function<void()> task);
    
    // Stop an instance
    void stopInstance(const std::string& name);
    
    // Check if instance is running
    bool isRunning(const std::string& name) const;
    
    // Stop all instances
    void stopAll();
    
    // List all instances
    std::vector<std::string> list() const;
    
    // Wait for instance to complete
    void join(const std::string& name);
    
    // Join all instances
    void joinAll();

private:
    std::unordered_map<std::string, std::unique_ptr<Instance>> instances_;
    mutable std::mutex mutex_;
};

} // namespace versscript
