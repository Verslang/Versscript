#include "memory_manager.h"
#include <stdexcept>

namespace versscript {

void MemoryManager::allocate(const std::string& name, size_t maxSize) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (blocks_.count(name)) {
        throw std::runtime_error("Memory block '" + name + "' already exists");
    }
    blocks_[name] = MemoryBlock{name, maxSize, {}};
}

void MemoryManager::store(const std::string& blockName, const std::string& key, ValuePtr value) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = blocks_.find(blockName);
    if (it == blocks_.end()) {
        throw std::runtime_error("Memory block '" + blockName + "' not found");
    }
    if (it->second.maxSize > 0 && it->second.data.size() >= it->second.maxSize) {
        throw std::runtime_error("Memory block '" + blockName + "' is full");
    }
    it->second.data[key] = value;
}

ValuePtr MemoryManager::get(const std::string& blockName, const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = blocks_.find(blockName);
    if (it == blocks_.end()) return Value::makeNull();
    auto dit = it->second.data.find(key);
    if (dit == it->second.data.end()) return Value::makeNull();
    return dit->second;
}

void MemoryManager::remove(const std::string& blockName, const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = blocks_.find(blockName);
    if (it != blocks_.end()) {
        it->second.data.erase(key);
    }
}

void MemoryManager::free(const std::string& blockName) {
    std::lock_guard<std::mutex> lock(mutex_);
    blocks_.erase(blockName);
}

size_t MemoryManager::getSize(const std::string& blockName) const {
    auto it = blocks_.find(blockName);
    return it != blocks_.end() ? it->second.maxSize : 0;
}

size_t MemoryManager::getUsed(const std::string& blockName) const {
    auto it = blocks_.find(blockName);
    return it != blocks_.end() ? it->second.data.size() : 0;
}

ValuePtr MemoryManager::getKeys(const std::string& blockName) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto arr = Value::makeArray();
    auto it = blocks_.find(blockName);
    if (it != blocks_.end()) {
        for (auto& [k, v] : it->second.data) {
            arr->arrayValue.push_back(Value::makeString(k));
        }
    }
    return arr;
}

void MemoryManager::clear(const std::string& blockName) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = blocks_.find(blockName);
    if (it != blocks_.end()) {
        it->second.data.clear();
    }
}

bool MemoryManager::exists(const std::string& blockName) const {
    return blocks_.count(blockName) > 0;
}

ValuePtr MemoryManager::listBlocks() {
    std::lock_guard<std::mutex> lock(mutex_);
    auto arr = Value::makeArray();
    for (auto& [name, block] : blocks_) {
        auto info = Value::makeObject();
        info->objectValue["name"] = Value::makeString(name);
        info->objectValue["maxSize"] = Value::makeInt(block.maxSize);
        info->objectValue["used"] = Value::makeInt(block.data.size());
        arr->arrayValue.push_back(info);
    }
    return arr;
}

ValuePtr MemoryManager::stats() {
    std::lock_guard<std::mutex> lock(mutex_);
    auto info = Value::makeObject();
    size_t totalBlocks = blocks_.size();
    size_t totalEntries = 0;
    size_t totalCapacity = 0;
    for (auto& [name, block] : blocks_) {
        totalEntries += block.data.size();
        totalCapacity += block.maxSize;
    }
    info->objectValue["blocks"] = Value::makeInt(totalBlocks);
    info->objectValue["entries"] = Value::makeInt(totalEntries);
    info->objectValue["capacity"] = Value::makeInt(totalCapacity);
    return info;
}

} // namespace versscript
