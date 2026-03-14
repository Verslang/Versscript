#pragma once
#include "value.h"
#include <string>
#include <unordered_map>
#include <memory>
#include <vector>

namespace versscript {

class Environment : public std::enable_shared_from_this<Environment> {
public:
    explicit Environment(std::shared_ptr<Environment> parent = nullptr);
    
    void define(const std::string& name, ValuePtr value);
    void defineConst(const std::string& name, ValuePtr value);
    ValuePtr get(const std::string& name) const;
    void set(const std::string& name, ValuePtr value);
    bool has(const std::string& name) const;
    bool hasLocal(const std::string& name) const;
    void remove(const std::string& name);
    
    std::shared_ptr<Environment> getParent() const { return parent_; }
    std::shared_ptr<Environment> createChild();
    
    // Get all variable names (for introspection)
    std::vector<std::string> getNames() const;
    
private:
    std::shared_ptr<Environment> parent_;
    std::unordered_map<std::string, ValuePtr> variables_;
    std::unordered_map<std::string, bool> constants_;
};

} // namespace versscript
