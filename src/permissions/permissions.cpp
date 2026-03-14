#include "permissions.h"

namespace versscript {

void PermissionSystem::grant(const std::string& perm) {
    granted_.insert(perm);
}

void PermissionSystem::revoke(const std::string& perm) {
    granted_.erase(perm);
}

void PermissionSystem::check(const std::string& perm) const {
    if (override_) return;
    if (!granted_.count(perm)) {
        // Check parent permission (e.g., "file" covers "file.read")
        auto dot = perm.find('.');
        if (dot != std::string::npos) {
            std::string parent = perm.substr(0, dot);
            if (granted_.count(parent)) return;
        }
        if (granted_.count("*")) return; // Wildcard
        throw std::runtime_error("Permission denied: " + perm + 
            "\nGrant with: <permissions: " + perm + ">");
    }
}

bool PermissionSystem::has(const std::string& perm) const {
    if (override_) return true;
    if (granted_.count(perm) || granted_.count("*")) return true;
    auto dot = perm.find('.');
    if (dot != std::string::npos) {
        return granted_.count(perm.substr(0, dot)) > 0;
    }
    return false;
}

void PermissionSystem::grantAll() {
    granted_.insert("*");
}

void PermissionSystem::denyAll() {
    granted_.clear();
}

std::unordered_set<std::string> PermissionSystem::listGranted() const {
    return granted_;
}

const std::unordered_map<std::string, std::string>& PermissionSystem::allPermissions() {
    static const std::unordered_map<std::string, std::string> perms = {
        // File system
        {"file.read", "Read files from disk"},
        {"file.write", "Write files to disk"},
        {"file.delete", "Delete files from disk"},
        {"file.execute", "Execute files"},
        {"file", "All file operations"},
        
        // Network
        {"net.http", "Make HTTP requests"},
        {"net.tcp", "Open TCP connections"},
        {"net.udp", "Open UDP connections"},
        {"net.websocket", "Open WebSocket connections"},
        {"net.listen", "Listen on network ports"},
        {"net.dns", "DNS resolution"},
        {"net.download", "Download files from the internet"},
        {"net", "All network operations"},
        
        // System
        {"sys.exec", "Execute system commands"},
        {"sys.env", "Access environment variables"},
        {"sys.process", "Manage processes"},
        {"sys.info", "Access system info"},
        {"sys", "All system operations"},
        
        // Memory
        {"memory.allocate", "Allocate RAM blocks"},
        {"memory.free", "Free RAM blocks"},
        {"memory", "All memory operations"},
        
        // Instance
        {"instance.create", "Create instances/threads"},
        {"instance.manage", "Manage instances"},
        {"instance", "All instance operations"},
        
        // Crypto
        {"crypto.hash", "Hash operations"},
        {"crypto.encrypt", "Encryption operations"},
        {"crypto.decrypt", "Decryption operations"},
        {"crypto.sign", "Signing operations"},
        {"crypto.random", "Crypto-grade random"},
        {"crypto", "All crypto operations"},
        
        // Database
        {"db.create", "Create databases"},
        {"db.read", "Read from databases"},
        {"db.write", "Write to databases"},
        {"db.delete", "Delete from databases"},
        {"db", "All database operations"},
        
        // Server
        {"server.create", "Create servers"},
        {"server.listen", "Listen on ports"},
        {"server", "All server operations"},
        
        // Module
        {"module.load", "Load modules"},
        {"module.native", "Load native modules"},
        {"module", "All module operations"},
        
        // Runtime
        {"runtime.modify", "Modify functions at runtime"},
        {"runtime.delete", "Delete functions at runtime"},
        {"runtime.eval", "Evaluate code strings"},
        {"runtime", "All runtime operations"},
        
        // Code
        {"code.split", "Split code into files"},
        {"code.generate", "Generate code"},
        {"code", "All code operations"},
        
        // UI
        {"ui.window", "Create windows"},
        {"ui.dialog", "Show dialogs"},
        {"ui", "All UI operations"},
        
        // Wildcard
        {"*", "All permissions"},
    };
    return perms;
}

} // namespace versscript
