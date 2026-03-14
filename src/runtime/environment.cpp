#include "environment.h"
#include <stdexcept>

namespace versscript {

Environment::Environment(std::shared_ptr<Environment> parent)
    : parent_(parent) {}

void Environment::define(const std::string& name, ValuePtr value) {
    variables_[name] = value;
    constants_[name] = false;
}

void Environment::defineConst(const std::string& name, ValuePtr value) {
    variables_[name] = value;
    constants_[name] = true;
}

ValuePtr Environment::get(const std::string& name) const {
    auto it = variables_.find(name);
    if (it != variables_.end()) return it->second;
    if (parent_) return parent_->get(name);
    return nullptr;
}

void Environment::set(const std::string& name, ValuePtr value) {
    auto it = variables_.find(name);
    if (it != variables_.end()) {
        auto cit = constants_.find(name);
        if (cit != constants_.end() && cit->second) {
            throw std::runtime_error("Cannot reassign constant '" + name + "'");
        }
        it->second = value;
        return;
    }
    if (parent_) {
        parent_->set(name, value);
        return;
    }
    // Implicit declaration at current scope
    variables_[name] = value;
}

bool Environment::has(const std::string& name) const {
    if (variables_.count(name)) return true;
    if (parent_) return parent_->has(name);
    return false;
}

bool Environment::hasLocal(const std::string& name) const {
    return variables_.count(name) > 0;
}

void Environment::remove(const std::string& name) {
    variables_.erase(name);
    constants_.erase(name);
}

std::shared_ptr<Environment> Environment::createChild() {
    return std::make_shared<Environment>(shared_from_this());
}

std::vector<std::string> Environment::getNames() const {
    std::vector<std::string> names;
    for (const auto& [k, v] : variables_) {
        names.push_back(k);
    }
    return names;
}

} // namespace versscript
