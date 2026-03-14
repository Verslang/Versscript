#pragma once
#include "runtime/value.h"
#include <string>
#include <unordered_map>
#include <mutex>

namespace versscript {

struct MemoryBlock {
    std::string name;
    size_t maxSize;
    std::unordered_map<std::string, ValuePtr> data;
    
    size_t used() const { return data.size(); }
};

class MemoryManager {
public:
    MemoryManager() = default;
    
    // Allocate a named memory block
    void allocate(const std::string& name, size_t maxSize);
    
    // Store a value in a block
    void store(const std::string& blockName, const std::string& key, ValuePtr value);
    
    // Get a value from a block
    ValuePtr get(const std::string& blockName, const std::string& key);
    
    // Remove a key from a block
    void remove(const std::string& blockName, const std::string& key);
    
    // Free a memory block
    void free(const std::string& blockName);
    
    // Get block size
    size_t getSize(const std::string& blockName) const;
    
    // Get used entries
    size_t getUsed(const std::string& blockName) const;
    
    // Get keys in a block
    ValuePtr getKeys(const std::string& blockName);
    
    // Clear a block
    void clear(const std::string& blockName);
    
    // Check if block exists
    bool exists(const std::string& blockName) const;
    
    // List all blocks
    ValuePtr listBlocks();
    
    // Get stats
    ValuePtr stats();

private:
    std::unordered_map<std::string, MemoryBlock> blocks_;
    std::mutex mutex_;
};

} // namespace versscript
