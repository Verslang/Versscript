#include "instance_manager.h"
#include <iostream>

namespace versscript {

InstanceManager::~InstanceManager() {
    stopAll();
}

void InstanceManager::createInstance(const std::string& name, std::function<void()> task) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Stop existing instance with same name if any
    auto it = instances_.find(name);
    if (it != instances_.end()) {
        it->second->running = false;
        if (it->second->thread.joinable()) {
            it->second->thread.detach();
        }
    }
    
    auto inst = std::make_unique<Instance>();
    inst->name = name;
    inst->running = true;
    
    auto* instPtr = inst.get();
    inst->thread = std::thread([task, instPtr]() {
        try {
            task();
        } catch (const std::exception& e) {
            std::cerr << "[Instance " << instPtr->name << "] Error: " << e.what() << std::endl;
        }
        instPtr->running = false;
    });
    
    instances_[name] = std::move(inst);
}

void InstanceManager::stopInstance(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = instances_.find(name);
    if (it != instances_.end()) {
        it->second->running = false;
        if (it->second->thread.joinable()) {
            it->second->thread.detach();
        }
        instances_.erase(it);
    }
}

bool InstanceManager::isRunning(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = instances_.find(name);
    return it != instances_.end() && it->second->running;
}

void InstanceManager::stopAll() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& [name, inst] : instances_) {
        inst->running = false;
        if (inst->thread.joinable()) {
            inst->thread.detach();
        }
    }
    instances_.clear();
}

std::vector<std::string> InstanceManager::list() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> names;
    for (auto& [name, inst] : instances_) {
        names.push_back(name);
    }
    return names;
}

void InstanceManager::join(const std::string& name) {
    std::unique_lock<std::mutex> lock(mutex_);
    auto it = instances_.find(name);
    if (it != instances_.end() && it->second->thread.joinable()) {
        auto& thread = it->second->thread;
        lock.unlock();
        thread.join();
    }
}

void InstanceManager::joinAll() {
    // Collect threads to join outside lock
    std::vector<std::thread*> threads;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& [name, inst] : instances_) {
            if (inst->thread.joinable()) {
                threads.push_back(&inst->thread);
            }
        }
    }
    for (auto* t : threads) {
        if (t->joinable()) t->join();
    }
}

} // namespace versscript
