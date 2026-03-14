#include "sandbox.h"
#include <filesystem>
#include <algorithm>

namespace versscript {

void Sandbox::addAllowedPath(const std::string& path) {
    allowedPaths_.insert(std::filesystem::absolute(path).string());
}

bool Sandbox::isPathAllowed(const std::string& path) const {
    if (!enabled_) return true;
    if (allowedPaths_.empty()) return true; // No restrictions set
    
    std::string absPath = std::filesystem::absolute(path).string();
    for (const auto& allowed : allowedPaths_) {
        if (absPath.find(allowed) == 0) return true;
    }
    return false;
}

void Sandbox::addAllowedHost(const std::string& host) {
    allowedHosts_.insert(host);
}

bool Sandbox::isHostAllowed(const std::string& host) const {
    if (!enabled_) return true;
    if (allowedHosts_.empty()) return true;
    return allowedHosts_.count(host) > 0 || allowedHosts_.count("*") > 0;
}

void Sandbox::addAllowedCommand(const std::string& cmd) {
    allowedCommands_.insert(cmd);
}

bool Sandbox::isCommandAllowed(const std::string& cmd) const {
    if (!enabled_) return true;
    if (allowedCommands_.empty()) return true;
    return allowedCommands_.count(cmd) > 0 || allowedCommands_.count("*") > 0;
}

} // namespace versscript
