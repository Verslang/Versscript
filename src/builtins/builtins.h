#pragma once
#include "runtime/value.h"
#include "runtime/environment.h"
#include <memory>

namespace versscript {

class Runtime;

class Builtins {
public:
    static void registerAll(std::shared_ptr<Environment> env, Runtime* rt);

private:
    static void registerIO(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerMath(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerString(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerArray(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerHashMap(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerObject(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerDateTime(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerSystem(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerFilesystem(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerJSON(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerType(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerConversion(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerRandom(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerLog(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerRAM(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerCode(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerThread(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerRegex(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerEncoding(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerAsync(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerModuleSystem(std::shared_ptr<Environment> env, Runtime* rt);
    static void registerUtility(std::shared_ptr<Environment> env, Runtime* rt);

    static void defineFunc(std::shared_ptr<Environment> env, const std::string& name, NativeFunction fn);
    static void defineNamespace(std::shared_ptr<Environment> env, const std::string& ns,
                                const std::vector<std::pair<std::string, NativeFunction>>& fns);
};

} // namespace versscript
