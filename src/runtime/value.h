#pragma once
#include <initializer_list>
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <functional>
#include <variant>
#include <sstream>
#include <cmath>

namespace versscript {

// Forward declarations
struct Value;
class Environment;
struct ASTNode;

using ValuePtr = std::shared_ptr<Value>;
using NativeFunction = std::function<ValuePtr(std::vector<ValuePtr>)>;
using ASTNodePtr = std::shared_ptr<ASTNode>;

enum class ValueType {
    NONE,
    INTEGER,
    FLOAT,
    STRING,
    BOOLEAN,
    ARRAY,
    OBJECT,
    FUNCTION,
    NATIVE_FUNCTION,
    CLASS,
    INSTANCE,
    HASHMAP,
    NULL_VALUE,
    VARCODE,
};

struct ClassDef {
    std::string name;
    std::string parentName;
    std::shared_ptr<ClassDef> parent;
    ASTNodePtr constructorNode;
    std::unordered_map<std::string, ASTNodePtr> methods;
    std::unordered_map<std::string, std::string> methodAccess;
};

// A std::unordered_map that allocates nothing until it is first written.
// Every Value carries two maps (objectValue, properties); with MSVC an empty
// unordered_map still allocates a sentinel node and a bucket array, so each
// temporary integer cost five heap allocations. Mutating accessors allocate,
// read-only ones on an empty map use a shared static empty map.
template <class K, class V>
class LazyMap {
public:
    using Map = std::unordered_map<K, V>;
    using iterator = typename Map::iterator;
    using const_iterator = typename Map::const_iterator;
    using key_type = K;
    using mapped_type = V;
    using value_type = typename Map::value_type;
    using size_type = typename Map::size_type;

    LazyMap() = default;
    LazyMap(const LazyMap& o) : m_(o.m_ ? std::make_unique<Map>(*o.m_) : nullptr) {}
    LazyMap(LazyMap&&) noexcept = default;
    LazyMap(const Map& m) : m_(m.empty() ? nullptr : std::make_unique<Map>(m)) {}
    LazyMap(Map&& m) : m_(m.empty() ? nullptr : std::make_unique<Map>(std::move(m))) {}
    LazyMap(std::initializer_list<value_type> il) : m_(il.size() ? std::make_unique<Map>(il) : nullptr) {}
    LazyMap& operator=(const LazyMap& o) { if (this != &o) m_ = o.m_ ? std::make_unique<Map>(*o.m_) : nullptr; return *this; }
    LazyMap& operator=(LazyMap&&) noexcept = default;
    LazyMap& operator=(const Map& m) { m_ = m.empty() ? nullptr : std::make_unique<Map>(m); return *this; }
    LazyMap& operator=(Map&& m) { m_ = m.empty() ? nullptr : std::make_unique<Map>(std::move(m)); return *this; }

    Map& get() { if (!m_) m_ = std::make_unique<Map>(); return *m_; }
    const Map& get() const { return m_ ? *m_ : emptyMap(); }
    operator Map&() { return get(); }
    operator const Map&() const { return get(); }

    V& operator[](const K& k) { return get()[k]; }
    V& at(const K& k) { return get().at(k); }
    const V& at(const K& k) const { return get().at(k); }
    size_type count(const K& k) const { return m_ ? m_->count(k) : 0; }
    bool contains(const K& k) const { return m_ && m_->count(k) > 0; }
    size_type size() const { return m_ ? m_->size() : 0; }
    bool empty() const { return !m_ || m_->empty(); }
    void clear() { if (m_) m_->clear(); }
    size_type erase(const K& k) { return m_ ? m_->erase(k) : 0; }
    iterator erase(const_iterator it) { return get().erase(it); }
    iterator erase(iterator it) { return get().erase(it); }
    iterator find(const K& k) { return get().find(k); }
    const_iterator find(const K& k) const { return get().find(k); }
    iterator begin() { return get().begin(); }
    iterator end() { return get().end(); }
    const_iterator begin() const { return get().begin(); }
    const_iterator end() const { return get().end(); }
    const_iterator cbegin() const { return get().cbegin(); }
    const_iterator cend() const { return get().cend(); }
    template <class... A> auto emplace(A&&... a) { return get().emplace(std::forward<A>(a)...); }
    template <class... A> auto insert(A&&... a) { return get().insert(std::forward<A>(a)...); }
    template <class... A> auto insert_or_assign(A&&... a) { return get().insert_or_assign(std::forward<A>(a)...); }
    template <class... A> auto try_emplace(A&&... a) { return get().try_emplace(std::forward<A>(a)...); }
    void reserve(size_type n) { get().reserve(n); }

private:
    static const Map& emptyMap() { static const Map e; return e; }
    std::unique_ptr<Map> m_;
};

struct Value {
    ValueType type;
    
    // Primitive values
    int64_t intValue = 0;
    double floatValue = 0.0;
    std::string stringValue;
    bool boolValue = false;
    
    // Complex values
    std::vector<ValuePtr> arrayValue;
    LazyMap<std::string, ValuePtr> objectValue;
    
    // Function
    std::string funcName;
    std::vector<std::string> params;
    std::vector<ASTNodePtr> paramDefaults;
    ASTNodePtr funcBody;
    std::shared_ptr<Environment> closure;
    
    // Native function
    NativeFunction nativeFunc;
    
    // Class
    std::shared_ptr<ClassDef> classDef;
    
    // Varcode (executable code blocks)
    std::vector<ASTNodePtr> codeStatements;
    
    // Instance
    std::string className;
    LazyMap<std::string, ValuePtr> properties;
    std::shared_ptr<ClassDef> instanceClass;
    
    // Metadata
    bool frozen = false;
    
    Value() : type(ValueType::NONE) {}
    
    static ValuePtr makeNone() {
        auto v = std::make_shared<Value>();
        v->type = ValueType::NONE;
        return v;
    }
    
    static ValuePtr makeNull() {
        auto v = std::make_shared<Value>();
        v->type = ValueType::NULL_VALUE;
        return v;
    }
    
    static ValuePtr makeInt(int64_t val) {
        auto v = std::make_shared<Value>();
        v->type = ValueType::INTEGER;
        v->intValue = val;
        return v;
    }
    
    static ValuePtr makeFloat(double val) {
        auto v = std::make_shared<Value>();
        v->type = ValueType::FLOAT;
        v->floatValue = val;
        return v;
    }
    
    static ValuePtr makeString(const std::string& val) {
        auto v = std::make_shared<Value>();
        v->type = ValueType::STRING;
        v->stringValue = val;
        return v;
    }
    
    static ValuePtr makeBool(bool val) {
        auto v = std::make_shared<Value>();
        v->type = ValueType::BOOLEAN;
        v->boolValue = val;
        return v;
    }
    
    static ValuePtr makeArray(const std::vector<ValuePtr>& val = {}) {
        auto v = std::make_shared<Value>();
        v->type = ValueType::ARRAY;
        v->arrayValue = val;
        return v;
    }
    
    static ValuePtr makeObject(const std::unordered_map<std::string, ValuePtr>& val = {}) {
        auto v = std::make_shared<Value>();
        v->type = ValueType::OBJECT;
        v->objectValue = val;
        return v;
    }
    
    static ValuePtr makeHashMap() {
        auto v = std::make_shared<Value>();
        v->type = ValueType::HASHMAP;
        return v;
    }
    
    static ValuePtr makeFunction(const std::string& name, const std::vector<std::string>& params,
                                  ASTNodePtr body, std::shared_ptr<Environment> closure) {
        auto v = std::make_shared<Value>();
        v->type = ValueType::FUNCTION;
        v->funcName = name;
        v->params = params;
        v->funcBody = body;
        v->closure = closure;
        return v;
    }
    
    static ValuePtr makeNativeFunction(const std::string& name, NativeFunction func) {
        auto v = std::make_shared<Value>();
        v->type = ValueType::NATIVE_FUNCTION;
        v->funcName = name;
        v->nativeFunc = func;
        return v;
    }
    
    static ValuePtr makeClass(std::shared_ptr<ClassDef> def) {
        auto v = std::make_shared<Value>();
        v->type = ValueType::CLASS;
        v->classDef = def;
        return v;
    }
    
    static ValuePtr makeInstance(const std::string& className, std::shared_ptr<ClassDef> classDef) {
        auto v = std::make_shared<Value>();
        v->type = ValueType::INSTANCE;
        v->className = className;
        v->instanceClass = classDef;
        return v;
    }
    
    static ValuePtr makeVarcode(const std::vector<ASTNodePtr>& statements, std::shared_ptr<Environment> closure) {
        auto v = std::make_shared<Value>();
        v->type = ValueType::VARCODE;
        v->codeStatements = statements;
        v->closure = closure;
        return v;
    }
    
    // Type conversions
    double toNumber() const {
        switch (type) {
            case ValueType::INTEGER: return static_cast<double>(intValue);
            case ValueType::FLOAT: return floatValue;
            case ValueType::STRING: {
                try { return std::stod(stringValue); } catch (...) { return 0; }
            }
            case ValueType::BOOLEAN: return boolValue ? 1.0 : 0.0;
            default: return 0;
        }
    }
    
    int64_t toInt() const {
        switch (type) {
            case ValueType::INTEGER: return intValue;
            case ValueType::FLOAT: return static_cast<int64_t>(floatValue);
            case ValueType::STRING: {
                try { return std::stoll(stringValue); } catch (...) { return 0; }
            }
            case ValueType::BOOLEAN: return boolValue ? 1 : 0;
            default: return 0;
        }
    }
    
    std::string toString() const {
        switch (type) {
            case ValueType::NONE: return "undefined";
            case ValueType::NULL_VALUE: return "null";
            case ValueType::INTEGER: return std::to_string(intValue);
            case ValueType::FLOAT: {
                std::ostringstream ss;
                ss << floatValue;
                return ss.str();
            }
            case ValueType::STRING: return stringValue;
            case ValueType::BOOLEAN: return boolValue ? "true" : "false";
            case ValueType::ARRAY: {
                std::string result = "[";
                for (size_t i = 0; i < arrayValue.size(); i++) {
                    if (i > 0) result += ", ";
                    if (arrayValue[i]->type == ValueType::STRING)
                        result += "\"" + arrayValue[i]->toString() + "\"";
                    else
                        result += arrayValue[i]->toString();
                }
                return result + "]";
            }
            case ValueType::OBJECT:
            case ValueType::HASHMAP: {
                std::string result = "{";
                bool first = true;
                for (const auto& [k, v] : objectValue) {
                    if (!first) result += ", ";
                    result += k + ": ";
                    if (v->type == ValueType::STRING)
                        result += "\"" + v->toString() + "\"";
                    else
                        result += v->toString();
                    first = false;
                }
                return result + "}";
            }
            case ValueType::FUNCTION:
            case ValueType::NATIVE_FUNCTION:
                return "<function " + funcName + ">";
            case ValueType::VARCODE:
                return "<varcode [" + std::to_string(codeStatements.size()) + " statements]>";
            case ValueType::CLASS:
                return "<class " + (classDef ? classDef->name : "?") + ">";
            case ValueType::INSTANCE: {
                std::string result = className + " {";
                bool first = true;
                for (const auto& [k, v] : properties) {
                    if (!first) result += ", ";
                    result += k + ": " + v->toString();
                    first = false;
                }
                return result + "}";
            }
            default: return "unknown";
        }
    }
    
    bool toBool() const {
        switch (type) {
            case ValueType::NONE:
            case ValueType::NULL_VALUE: return false;
            case ValueType::INTEGER: return intValue != 0;
            case ValueType::FLOAT: return floatValue != 0.0;
            case ValueType::STRING: return !stringValue.empty();
            case ValueType::BOOLEAN: return boolValue;
            case ValueType::ARRAY: return !arrayValue.empty();
            default: return true;
        }
    }
};

} // namespace versscript
