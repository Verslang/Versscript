#pragma once
#include <string>
#include <unordered_set>
#include <unordered_map>
#include <stdexcept>

namespace versscript {

// The DLL that the vtile runner compiled from the file's own verslang blocks.
// cpp.load may load exactly this file without the `cpp` permission. It is set
// from C++ (runVtile), never from a script, so scripts cannot widen it.
inline std::string& vtileTrustedDll() {
    static std::string path;
    return path;
}

class PermissionSystem {
public:
    PermissionSystem() = default;
    
    // Grant a permission
    void grant(const std::string& perm);
    
    // Revoke a permission
    void revoke(const std::string& perm);
    
    // Check if permission is granted (throws if not)
    void check(const std::string& perm) const;
    
    // Check if permission is granted (returns bool)
    bool has(const std::string& perm) const;
    
    // Grant all permissions
    void grantAll();
    
    // Revoke all permissions
    void denyAll();
    
    // Set override mode (dev mode - all permissions granted)
    void setOverride(bool override) { override_ = override; }
    
    // List granted permissions
    std::unordered_set<std::string> listGranted() const;
    
    // Get all registered permissions
    static const std::unordered_map<std::string, std::string>& allPermissions();

    // Port management
    bool isPortAllowed(int port) const;
    void setAllowedPorts(const std::string& portSpec);
    void addAllowedPort(int port);

    // Module custom settings
    void setModuleSetting(const std::string& module, const std::string& key, const std::string& value);
    std::string getModuleSetting(const std::string& module, const std::string& key) const;
    bool hasModuleSetting(const std::string& module, const std::string& key) const;

private:
    std::unordered_set<std::string> granted_;
    std::unordered_set<std::string> denied_;   // explicit "deny x" rules
    int decide(const std::string& perm) const;  // 1 granted, 0 denied/unknown
    bool override_ = false;
    std::unordered_set<int> allowedPorts_;
    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> moduleSettings_;
};

} // namespace versscript
