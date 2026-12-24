#define _USE_MATH_DEFINES
#include "builtins.h"
#include "runtime/runtime.h"
#include "memory/memory_manager.h"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <thread>
#include <random>
#include <sstream>
#include <array>
#include <cstdio>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <numeric>
#include <regex>
#include <cstdlib>
#include <ctime>
#include <functional>
#include "lexer/lexer.h"
#include "parser/parser.h"

#ifndef _WIN32
#define _popen popen
#define _pclose pclose
#define _putenv_s(name, value) setenv(name, value, 1)
#endif

namespace versscript {

void Builtins::defineFunc(std::shared_ptr<Environment> env, const std::string& name, NativeFunction fn) {
    env->define(name, Value::makeNativeFunction(name, fn));
}

void Builtins::defineNamespace(std::shared_ptr<Environment> env, const std::string& ns,
                                const std::vector<std::pair<std::string, NativeFunction>>& fns) {
    auto obj = Value::makeObject();
    for (auto& [name, fn] : fns) {
        obj->objectValue[name] = Value::makeNativeFunction(ns + "." + name, fn);
    }
    env->define(ns, obj);
}

void Builtins::registerAll(std::shared_ptr<Environment> env, Runtime* rt) {
    registerIO(env, rt);
    registerMath(env, rt);
    registerString(env, rt);
    registerArray(env, rt);
    registerHashMap(env, rt);
    registerObject(env, rt);
    registerDateTime(env, rt);
    registerSystem(env, rt);
    registerFilesystem(env, rt);
    registerJSON(env, rt);
    registerType(env, rt);
    registerConversion(env, rt);
    registerRandom(env, rt);
    registerLog(env, rt);
    registerRAM(env, rt);
    registerCode(env, rt);
    registerThread(env, rt);
    registerRegex(env, rt);
    registerEncoding(env, rt);
    registerAsync(env, rt);
    registerModuleSystem(env, rt);
    registerUtility(env, rt);
}

// ==================== I/O Functions ====================
void Builtins::registerIO(std::shared_ptr<Environment> env, Runtime* rt) {
    // print(...) - Print values to stdout
    defineFunc(env, "print", [](std::vector<ValuePtr> args) -> ValuePtr {
        for (size_t i = 0; i < args.size(); i++) {
            if (i > 0) std::cout << " ";
            std::cout << args[i]->toString();
        }
        std::cout << std::flush;
        return Value::makeNone();
    });

    // println(...) - Print with newline
    defineFunc(env, "println", [](std::vector<ValuePtr> args) -> ValuePtr {
        for (size_t i = 0; i < args.size(); i++) {
            if (i > 0) std::cout << " ";
            std::cout << args[i]->toString();
        }
        std::cout << '\n';   // no per-line flush; std::cerr and std::cin are tied to std::cout
        return Value::makeNone();
    });

    // write(...) - Print without newline
    defineFunc(env, "write", [](std::vector<ValuePtr> args) -> ValuePtr {
        for (auto& a : args) std::cout << a->toString();
        std::cout.flush();
        return Value::makeNone();
    });

    // input(prompt) - Read line from stdin
    defineFunc(env, "input", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (!args.empty()) std::cout << args[0]->toString();
        std::string line;
        std::getline(std::cin, line);
        return Value::makeString(line);
    });

    // readLine() - Read line
    defineFunc(env, "readLine", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string line;
        std::getline(std::cin, line);
        return Value::makeString(line);
    });

    // readChar() - Read single char
    defineFunc(env, "readChar", [](std::vector<ValuePtr> args) -> ValuePtr {
        char c;
        std::cin.get(c);
        return Value::makeString(std::string(1, c));
    });

    // format(template, args...) - String formatting
    defineFunc(env, "format", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        std::string tmpl = args[0]->toString();
        for (size_t i = 1; i < args.size(); i++) {
            std::string placeholder = "{" + std::to_string(i - 1) + "}";
            size_t pos = tmpl.find(placeholder);
            if (pos != std::string::npos) {
                tmpl.replace(pos, placeholder.length(), args[i]->toString());
            }
            // Also handle {} sequential
            pos = tmpl.find("{}");
            if (pos != std::string::npos) {
                tmpl.replace(pos, 2, args[i]->toString());
            }
        }
        return Value::makeString(tmpl);
    });

    // sprintf(format, args...) - C-style format
    defineFunc(env, "sprintf", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("");
        return Value::makeString(args[0]->toString()); // Simplified
    });

    // error(msg) - Print to stderr
    defineFunc(env, "error", [](std::vector<ValuePtr> args) -> ValuePtr {
        for (auto& a : args) std::cerr << a->toString();
        std::cerr << std::endl;
        return Value::makeNone();
    });
}

// ==================== Math Functions ====================
void Builtins::registerMath(std::shared_ptr<Environment> env, Runtime* rt) {
    defineNamespace(env, "math", {
        // Basic math
        {"abs", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::abs(args[0]->toNumber()));
        }},
        {"ceil", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeInt(static_cast<int64_t>(std::ceil(args[0]->toNumber())));
        }},
        {"floor", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeInt(static_cast<int64_t>(std::floor(args[0]->toNumber())));
        }},
        {"round", [](std::vector<ValuePtr> args) -> ValuePtr {
            int precision = args.size() > 1 ? (int)args[1]->toInt() : 0;
            double factor = std::pow(10, precision);
            return Value::makeFloat(std::round(args[0]->toNumber() * factor) / factor);
        }},
        {"max", [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeNull();
            double m = args[0]->toNumber();
            for (size_t i = 1; i < args.size(); i++) m = std::max(m, args[i]->toNumber());
            return Value::makeFloat(m);
        }},
        {"min", [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeNull();
            double m = args[0]->toNumber();
            for (size_t i = 1; i < args.size(); i++) m = std::min(m, args[i]->toNumber());
            return Value::makeFloat(m);
        }},
        {"clamp", [](std::vector<ValuePtr> args) -> ValuePtr {
            double val = args[0]->toNumber();
            double lo = args.size() > 1 ? args[1]->toNumber() : 0;
            double hi = args.size() > 2 ? args[2]->toNumber() : 1;
            return Value::makeFloat(std::clamp(val, lo, hi));
        }},
        {"sign", [](std::vector<ValuePtr> args) -> ValuePtr {
            double v = args[0]->toNumber();
            return Value::makeInt(v > 0 ? 1 : (v < 0 ? -1 : 0));
        }},
        
        // Powers & roots
        {"pow", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::pow(args[0]->toNumber(), args[1]->toNumber()));
        }},
        {"sqrt", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::sqrt(args[0]->toNumber()));
        }},
        {"cbrt", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::cbrt(args[0]->toNumber()));
        }},
        {"nthRoot", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::pow(args[0]->toNumber(), 1.0 / args[1]->toNumber()));
        }},
        {"exp", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::exp(args[0]->toNumber()));
        }},
        {"exp2", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::exp2(args[0]->toNumber()));
        }},
        
        // Logarithms
        {"log", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::log(args[0]->toNumber()));
        }},
        {"log2", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::log2(args[0]->toNumber()));
        }},
        {"log10", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::log10(args[0]->toNumber()));
        }},
        {"logBase", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::log(args[0]->toNumber()) / std::log(args[1]->toNumber()));
        }},
        
        // Trigonometry
        {"sin", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::sin(args[0]->toNumber()));
        }},
        {"cos", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::cos(args[0]->toNumber()));
        }},
        {"tan", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::tan(args[0]->toNumber()));
        }},
        {"asin", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::asin(args[0]->toNumber()));
        }},
        {"acos", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::acos(args[0]->toNumber()));
        }},
        {"atan", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::atan(args[0]->toNumber()));
        }},
        {"atan2", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::atan2(args[0]->toNumber(), args[1]->toNumber()));
        }},
        {"sinh", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::sinh(args[0]->toNumber()));
        }},
        {"cosh", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::cosh(args[0]->toNumber()));
        }},
        {"tanh", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::tanh(args[0]->toNumber()));
        }},
        {"asinh", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::asinh(args[0]->toNumber()));
        }},
        {"acosh", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::acosh(args[0]->toNumber()));
        }},
        {"atanh", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::atanh(args[0]->toNumber()));
        }},
        
        // Angle conversion
        {"toRadians", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(args[0]->toNumber() * M_PI / 180.0);
        }},
        {"toDegrees", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(args[0]->toNumber() * 180.0 / M_PI);
        }},
        
        // Number theory
        {"gcd", [](std::vector<ValuePtr> args) -> ValuePtr {
            int64_t a = args[0]->toInt(), b = args[1]->toInt();
            while (b) { int64_t t = b; b = a % b; a = t; }
            return Value::makeInt(std::abs(a));
        }},
        {"lcm", [](std::vector<ValuePtr> args) -> ValuePtr {
            int64_t a = args[0]->toInt(), b = args[1]->toInt();
            if (a == 0 || b == 0) return Value::makeInt(0);
            int64_t g = a;
            int64_t t = b;
            while (t) { int64_t tmp = t; t = g % t; g = tmp; }
            return Value::makeInt(std::abs(a / g * b));
        }},
        {"factorial", [](std::vector<ValuePtr> args) -> ValuePtr {
            int64_t n = args[0]->toInt();
            if (n < 0) return Value::makeNull();
            int64_t result = 1;
            for (int64_t i = 2; i <= n; i++) result *= i;
            return Value::makeInt(result);
        }},
        {"fibonacci", [](std::vector<ValuePtr> args) -> ValuePtr {
            int64_t n = args[0]->toInt();
            if (n <= 0) return Value::makeInt(0);
            if (n == 1) return Value::makeInt(1);
            int64_t a = 0, b = 1;
            for (int64_t i = 2; i <= n; i++) { int64_t t = a + b; a = b; b = t; }
            return Value::makeInt(b);
        }},
        {"isPrime", [](std::vector<ValuePtr> args) -> ValuePtr {
            int64_t n = args[0]->toInt();
            if (n < 2) return Value::makeBool(false);
            for (int64_t i = 2; i * i <= n; i++) {
                if (n % i == 0) return Value::makeBool(false);
            }
            return Value::makeBool(true);
        }},
        {"primeFactors", [](std::vector<ValuePtr> args) -> ValuePtr {
            int64_t n = args[0]->toInt();
            auto arr = Value::makeArray();
            for (int64_t d = 2; d * d <= n; d++) {
                while (n % d == 0) { arr->arrayValue.push_back(Value::makeInt(d)); n /= d; }
            }
            if (n > 1) arr->arrayValue.push_back(Value::makeInt(n));
            return arr;
        }},
        {"nCr", [](std::vector<ValuePtr> args) -> ValuePtr {
            int64_t n = args[0]->toInt(), r = args[1]->toInt();
            if (r > n) return Value::makeInt(0);
            int64_t result = 1;
            for (int64_t i = 0; i < r; i++) {
                result = result * (n - i) / (i + 1);
            }
            return Value::makeInt(result);
        }},
        {"nPr", [](std::vector<ValuePtr> args) -> ValuePtr {
            int64_t n = args[0]->toInt(), r = args[1]->toInt();
            int64_t result = 1;
            for (int64_t i = 0; i < r; i++) result *= (n - i);
            return Value::makeInt(result);
        }},
        
        // Constants
        {"PI", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeFloat(M_PI); }},
        {"E", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeFloat(M_E); }},
        {"TAU", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeFloat(2 * M_PI); }},
        {"PHI", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeFloat(1.6180339887498949); }},
        {"SQRT2", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeFloat(M_SQRT2); }},
        {"LN2", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeFloat(M_LN2); }},
        {"LN10", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeFloat(M_LN10); }},
        {"INF", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeFloat(std::numeric_limits<double>::infinity()); }},
        {"NaN", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeFloat(std::numeric_limits<double>::quiet_NaN()); }},

        // Rounding
        {"truncate", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeInt(static_cast<int64_t>(args[0]->toNumber()));
        }},
        {"frac", [](std::vector<ValuePtr> args) -> ValuePtr {
            double v = args[0]->toNumber();
            return Value::makeFloat(v - std::floor(v));
        }},

        // Division
        {"divmod", [](std::vector<ValuePtr> args) -> ValuePtr {
            int64_t a = args[0]->toInt(), b = args[1]->toInt();
            auto arr = Value::makeArray();
            arr->arrayValue.push_back(Value::makeInt(a / b));
            arr->arrayValue.push_back(Value::makeInt(a % b));
            return arr;
        }},

        // Linear algebra
        {"dot", [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeFloat(0);
            double sum = 0;
            auto& a = args[0]->arrayValue;
            auto& b = args[1]->arrayValue;
            for (size_t i = 0; i < std::min(a.size(), b.size()); i++) {
                sum += a[i]->toNumber() * b[i]->toNumber();
            }
            return Value::makeFloat(sum);
        }},
        {"cross", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto& a = args[0]->arrayValue;
            auto& b = args[1]->arrayValue;
            auto result = Value::makeArray();
            if (a.size() >= 3 && b.size() >= 3) {
                result->arrayValue.push_back(Value::makeFloat(a[1]->toNumber()*b[2]->toNumber() - a[2]->toNumber()*b[1]->toNumber()));
                result->arrayValue.push_back(Value::makeFloat(a[2]->toNumber()*b[0]->toNumber() - a[0]->toNumber()*b[2]->toNumber()));
                result->arrayValue.push_back(Value::makeFloat(a[0]->toNumber()*b[1]->toNumber() - a[1]->toNumber()*b[0]->toNumber()));
            }
            return result;
        }},
        {"magnitude", [](std::vector<ValuePtr> args) -> ValuePtr {
            double sum = 0;
            for (auto& v : args[0]->arrayValue) sum += v->toNumber() * v->toNumber();
            return Value::makeFloat(std::sqrt(sum));
        }},
        {"normalize", [](std::vector<ValuePtr> args) -> ValuePtr {
            double mag = 0;
            for (auto& v : args[0]->arrayValue) mag += v->toNumber() * v->toNumber();
            mag = std::sqrt(mag);
            auto result = Value::makeArray();
            for (auto& v : args[0]->arrayValue) {
                result->arrayValue.push_back(Value::makeFloat(mag > 0 ? v->toNumber() / mag : 0));
            }
            return result;
        }},
        {"matrixMultiply", [](std::vector<ValuePtr> args) -> ValuePtr {
            // Simple matrix multiplication (2D arrays)
            auto& A = args[0]->arrayValue;
            auto& B = args[1]->arrayValue;
            if (A.empty() || B.empty()) return Value::makeArray();
            size_t rowsA = A.size();
            size_t colsA = A[0]->arrayValue.size();
            size_t colsB = B[0]->arrayValue.size();
            auto result = Value::makeArray();
            for (size_t i = 0; i < rowsA; i++) {
                auto row = Value::makeArray();
                for (size_t j = 0; j < colsB; j++) {
                    double sum = 0;
                    for (size_t k = 0; k < colsA; k++) {
                        sum += A[i]->arrayValue[k]->toNumber() * B[k]->arrayValue[j]->toNumber();
                    }
                    row->arrayValue.push_back(Value::makeFloat(sum));
                }
                result->arrayValue.push_back(row);
            }
            return result;
        }},
        {"transpose", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto& M = args[0]->arrayValue;
            if (M.empty()) return Value::makeArray();
            size_t rows = M.size(), cols = M[0]->arrayValue.size();
            auto result = Value::makeArray();
            for (size_t j = 0; j < cols; j++) {
                auto row = Value::makeArray();
                for (size_t i = 0; i < rows; i++) {
                    row->arrayValue.push_back(M[i]->arrayValue[j]);
                }
                result->arrayValue.push_back(row);
            }
            return result;
        }},
        {"determinant", [](std::vector<ValuePtr> args) -> ValuePtr {
            // 2x2 and 3x3 determinant
            auto& M = args[0]->arrayValue;
            if (M.size() == 2) {
                return Value::makeFloat(
                    M[0]->arrayValue[0]->toNumber() * M[1]->arrayValue[1]->toNumber() -
                    M[0]->arrayValue[1]->toNumber() * M[1]->arrayValue[0]->toNumber()
                );
            }
            if (M.size() == 3) {
                double a = M[0]->arrayValue[0]->toNumber(), b = M[0]->arrayValue[1]->toNumber(), c = M[0]->arrayValue[2]->toNumber();
                double d = M[1]->arrayValue[0]->toNumber(), e = M[1]->arrayValue[1]->toNumber(), f = M[1]->arrayValue[2]->toNumber();
                double g = M[2]->arrayValue[0]->toNumber(), h = M[2]->arrayValue[1]->toNumber(), k = M[2]->arrayValue[2]->toNumber();
                return Value::makeFloat(a*(e*k - f*h) - b*(d*k - f*g) + c*(d*h - e*g));
            }
            return Value::makeFloat(0);
        }},
        {"identity", [](std::vector<ValuePtr> args) -> ValuePtr {
            int n = (int)args[0]->toInt();
            auto result = Value::makeArray();
            for (int i = 0; i < n; i++) {
                auto row = Value::makeArray();
                for (int j = 0; j < n; j++) {
                    row->arrayValue.push_back(Value::makeFloat(i == j ? 1 : 0));
                }
                result->arrayValue.push_back(row);
            }
            return result;
        }},

        // Statistics
        {"mean", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto& arr = args[0]->arrayValue;
            if (arr.empty()) return Value::makeFloat(0);
            double sum = 0;
            for (auto& v : arr) sum += v->toNumber();
            return Value::makeFloat(sum / arr.size());
        }},
        {"median", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto arr = args[0]->arrayValue;
            if (arr.empty()) return Value::makeFloat(0);
            std::sort(arr.begin(), arr.end(), [](const ValuePtr& a, const ValuePtr& b) {
                return a->toNumber() < b->toNumber();
            });
            size_t n = arr.size();
            if (n % 2 == 0) return Value::makeFloat((arr[n/2-1]->toNumber() + arr[n/2]->toNumber()) / 2);
            return Value::makeFloat(arr[n/2]->toNumber());
        }},
        {"mode", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::unordered_map<std::string, int> freq;
            for (auto& v : args[0]->arrayValue) freq[v->toString()]++;
            std::string best; int bestCount = 0;
            for (auto& [k, c] : freq) { if (c > bestCount) { bestCount = c; best = k; } }
            return Value::makeString(best);
        }},
        {"variance", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto& arr = args[0]->arrayValue;
            if (arr.size() < 2) return Value::makeFloat(0);
            double sum = 0;
            for (auto& v : arr) sum += v->toNumber();
            double mean = sum / arr.size();
            double varSum = 0;
            for (auto& v : arr) { double d = v->toNumber() - mean; varSum += d * d; }
            return Value::makeFloat(varSum / (arr.size() - 1));
        }},
        {"stddev", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto& arr = args[0]->arrayValue;
            if (arr.size() < 2) return Value::makeFloat(0);
            double sum = 0;
            for (auto& v : arr) sum += v->toNumber();
            double mean = sum / arr.size();
            double varSum = 0;
            for (auto& v : arr) { double d = v->toNumber() - mean; varSum += d * d; }
            return Value::makeFloat(std::sqrt(varSum / (arr.size() - 1)));
        }},
        {"sum", [](std::vector<ValuePtr> args) -> ValuePtr {
            double s = 0;
            for (auto& v : args[0]->arrayValue) s += v->toNumber();
            return Value::makeFloat(s);
        }},
        {"product", [](std::vector<ValuePtr> args) -> ValuePtr {
            double p = 1;
            for (auto& v : args[0]->arrayValue) p *= v->toNumber();
            return Value::makeFloat(p);
        }},
        {"range", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto& arr = args[0]->arrayValue;
            if (arr.empty()) return Value::makeFloat(0);
            double mn = arr[0]->toNumber(), mx = arr[0]->toNumber();
            for (auto& v : arr) { mn = std::min(mn, v->toNumber()); mx = std::max(mx, v->toNumber()); }
            return Value::makeFloat(mx - mn);
        }},
        {"percentile", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto arr = args[0]->arrayValue;
            double p = args[1]->toNumber();
            std::sort(arr.begin(), arr.end(), [](const ValuePtr& a, const ValuePtr& b) {
                return a->toNumber() < b->toNumber();
            });
            double idx = (p / 100.0) * (arr.size() - 1);
            size_t lo = (size_t)idx;
            double frac = idx - lo;
            if (lo + 1 >= arr.size()) return arr.back();
            return Value::makeFloat(arr[lo]->toNumber() * (1 - frac) + arr[lo + 1]->toNumber() * frac);
        }},

        // Equation solving (quadratic and linear)
        {"solve", [](std::vector<ValuePtr> args) -> ValuePtr {
            // Simple equation solver for common patterns
            std::string eq = args[0]->toString();
            // Parse quadratic ax^2 + bx + c = 0
            // Simplified: look for coefficients
            auto result = Value::makeArray();
            
            double a = 0, b = 0, c = 0;
            // Try to parse "ax^2 + bx + c = 0"
            std::regex quadratic(R"(([+-]?\d*\.?\d*)x\^2\s*([+-]\s*\d*\.?\d*)x\s*([+-]\s*\d*\.?\d*))", std::regex::icase);
            std::smatch match;
            if (std::regex_search(eq, match, quadratic)) {
                std::string sa = match[1].str(); if (sa.empty() || sa == "+") sa = "1"; if (sa == "-") sa = "-1";
                std::string sb = match[2].str(); sb.erase(std::remove(sb.begin(), sb.end(), ' '), sb.end());
                if (sb.empty() || sb == "+") sb = "1"; if (sb == "-") sb = "-1";
                std::string sc = match[3].str(); sc.erase(std::remove(sc.begin(), sc.end(), ' '), sc.end());
                try { a = std::stod(sa); } catch(...) { a = 1; }
                try { b = std::stod(sb); } catch(...) { b = 0; }
                try { c = std::stod(sc); } catch(...) { c = 0; }
            }
            
            if (a != 0) {
                double disc = b*b - 4*a*c;
                if (disc >= 0) {
                    result->arrayValue.push_back(Value::makeFloat((-b + std::sqrt(disc)) / (2*a)));
                    result->arrayValue.push_back(Value::makeFloat((-b - std::sqrt(disc)) / (2*a)));
                }
            }
            
            return result;
        }},

        // Calculus approximations
        {"derivative", [](std::vector<ValuePtr> args) -> ValuePtr {
            // Symbolic derivative for simple expressions
            std::string expr = args[0]->toString();
            // x^n -> n*x^(n-1) basic rule
            std::regex power(R"(x\^(\d+))");
            std::smatch m;
            if (std::regex_search(expr, m, power)) {
                int n = std::stoi(m[1].str());
                if (n == 1) return Value::makeString("1");
                if (n == 2) return Value::makeString(std::to_string(n) + "*x");
                return Value::makeString(std::to_string(n) + "*x^" + std::to_string(n-1));
            }
            if (expr == "sin(x)") return Value::makeString("cos(x)");
            if (expr == "cos(x)") return Value::makeString("-sin(x)");
            if (expr == "x") return Value::makeString("1");
            return Value::makeString("d/dx(" + expr + ")");
        }},

        {"integrate", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string expr = args[0]->toString();
            if (expr == "sin(x)") return Value::makeString("-cos(x) + C");
            if (expr == "cos(x)") return Value::makeString("sin(x) + C");
            if (expr == "x") return Value::makeString("x^2/2 + C");
            std::regex power(R"(x\^(\d+))");
            std::smatch m;
            if (std::regex_search(expr, m, power)) {
                int n = std::stoi(m[1].str());
                return Value::makeString("x^" + std::to_string(n+1) + "/" + std::to_string(n+1) + " + C");
            }
            return Value::makeString("∫(" + expr + ")dx + C");
        }},

        // Interpolation
        {"lerp", [](std::vector<ValuePtr> args) -> ValuePtr {
            double a = args[0]->toNumber(), b = args[1]->toNumber(), t = args[2]->toNumber();
            return Value::makeFloat(a + (b - a) * t);
        }},
        {"inverseLerp", [](std::vector<ValuePtr> args) -> ValuePtr {
            double a = args[0]->toNumber(), b = args[1]->toNumber(), v = args[2]->toNumber();
            return Value::makeFloat((v - a) / (b - a));
        }},
        {"smoothstep", [](std::vector<ValuePtr> args) -> ValuePtr {
            double edge0 = args[0]->toNumber(), edge1 = args[1]->toNumber(), x = args[2]->toNumber();
            double t = std::clamp((x - edge0) / (edge1 - edge0), 0.0, 1.0);
            return Value::makeFloat(t * t * (3 - 2 * t));
        }},
        {"mapRange", [](std::vector<ValuePtr> args) -> ValuePtr {
            double val = args[0]->toNumber();
            double inMin = args[1]->toNumber(), inMax = args[2]->toNumber();
            double outMin = args[3]->toNumber(), outMax = args[4]->toNumber();
            return Value::makeFloat(outMin + (val - inMin) * (outMax - outMin) / (inMax - inMin));
        }},

        // Misc
        {"isNaN", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeBool(std::isnan(args[0]->toNumber()));
        }},
        {"isFinite", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeBool(std::isfinite(args[0]->toNumber()));
        }},
        {"isInf", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeBool(std::isinf(args[0]->toNumber()));
        }},
        {"hypot", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::hypot(args[0]->toNumber(), args[1]->toNumber()));
        }},
        {"fmod", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::fmod(args[0]->toNumber(), args[1]->toNumber()));
        }},
        {"copysign", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeFloat(std::copysign(args[0]->toNumber(), args[1]->toNumber()));
        }},
    }); // end math namespace
    
    // Override constants as plain values (not functions)
    auto mathObj = env->get("math");
    if (mathObj && mathObj->type == ValueType::OBJECT) {
        mathObj->objectValue["PI"] = Value::makeFloat(M_PI);
        mathObj->objectValue["E"] = Value::makeFloat(M_E);
        mathObj->objectValue["TAU"] = Value::makeFloat(2 * M_PI);
        mathObj->objectValue["PHI"] = Value::makeFloat(1.6180339887498949);
        mathObj->objectValue["SQRT2"] = Value::makeFloat(M_SQRT2);
        mathObj->objectValue["LN2"] = Value::makeFloat(M_LN2);
        mathObj->objectValue["LN10"] = Value::makeFloat(M_LN10);
        mathObj->objectValue["INF"] = Value::makeFloat(std::numeric_limits<double>::infinity());
        mathObj->objectValue["NaN"] = Value::makeFloat(std::numeric_limits<double>::quiet_NaN());
    }
}

// ==================== String Functions ====================
void Builtins::registerString(std::shared_ptr<Environment> env, Runtime* rt) {
    defineNamespace(env, "string", {
        {"length", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeInt(args[0]->toString().size());
        }},
        {"upper", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            std::transform(s.begin(), s.end(), s.begin(), ::toupper);
            return Value::makeString(s);
        }},
        {"lower", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            std::transform(s.begin(), s.end(), s.begin(), ::tolower);
            return Value::makeString(s);
        }},
        {"trim", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            s.erase(0, s.find_first_not_of(" \t\r\n"));
            s.erase(s.find_last_not_of(" \t\r\n") + 1);
            return Value::makeString(s);
        }},
        {"trimLeft", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            s.erase(0, s.find_first_not_of(" \t\r\n"));
            return Value::makeString(s);
        }},
        {"trimRight", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            s.erase(s.find_last_not_of(" \t\r\n") + 1);
            return Value::makeString(s);
        }},
        {"split", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            std::string delim = args.size() > 1 ? args[1]->toString() : " ";
            auto arr = Value::makeArray();
            size_t pos = 0;
            if (delim.empty()) {   // split("abc", "") -> ["a", "b", "c"]
                for (char ch : s) arr->arrayValue.push_back(Value::makeString(std::string(1, ch)));
                return arr;
            }
            while ((pos = s.find(delim)) != std::string::npos) {
                arr->arrayValue.push_back(Value::makeString(s.substr(0, pos)));
                s.erase(0, pos + delim.length());
            }
            arr->arrayValue.push_back(Value::makeString(s));
            return arr;
        }},
        {"join", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string delim = args.size() > 1 ? args[1]->toString() : "";
            std::string result;
            for (size_t i = 0; i < args[0]->arrayValue.size(); i++) {
                if (i > 0) result += delim;
                result += args[0]->arrayValue[i]->toString();
            }
            return Value::makeString(result);
        }},
        {"replace", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            std::string from = args[1]->toString(), to = args[2]->toString();
            size_t pos = 0;
            while (!from.empty() && (pos = s.find(from, pos)) != std::string::npos) {
                s.replace(pos, from.length(), to);
                pos += to.length();
            }
            return Value::makeString(s);
        }},
        {"replaceFirst", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            std::string from = args[1]->toString(), to = args[2]->toString();
            size_t pos = s.find(from);
            if (pos != std::string::npos) s.replace(pos, from.length(), to);
            return Value::makeString(s);
        }},
        {"contains", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeBool(args[0]->toString().find(args[1]->toString()) != std::string::npos);
        }},
        {"startsWith", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString(), pre = args[1]->toString();
            return Value::makeBool(s.substr(0, pre.size()) == pre);
        }},
        {"endsWith", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString(), suf = args[1]->toString();
            if (suf.size() > s.size()) return Value::makeBool(false);
            return Value::makeBool(s.compare(s.size()-suf.size(), suf.size(), suf) == 0);
        }},
        {"indexOf", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto pos = args[0]->toString().find(args[1]->toString());
            return Value::makeInt(pos != std::string::npos ? (int64_t)pos : -1);
        }},
        {"lastIndexOf", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto pos = args[0]->toString().rfind(args[1]->toString());
            return Value::makeInt(pos != std::string::npos ? (int64_t)pos : -1);
        }},
        {"substring", [](std::vector<ValuePtr> args) -> ValuePtr {
            int start = (int)args[1]->toInt();
            int len = args.size() > 2 ? (int)args[2]->toInt() : (int)args[0]->toString().size();
            return Value::makeString(args[0]->toString().substr(start, len));
        }},
        {"charAt", [](std::vector<ValuePtr> args) -> ValuePtr {
            int idx = (int)args[1]->toInt();
            std::string s = args[0]->toString();
            if (idx >= 0 && idx < (int)s.size()) return Value::makeString(std::string(1, s[idx]));
            return Value::makeString("");
        }},
        {"repeat", [](std::vector<ValuePtr> args) -> ValuePtr {
            int count = (int)args[1]->toInt();
            std::string result;
            for (int i = 0; i < count; i++) result += args[0]->toString();
            return Value::makeString(result);
        }},
        {"reverse", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            std::reverse(s.begin(), s.end());
            return Value::makeString(s);
        }},
        {"padLeft", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            int targetLen = (int)args[1]->toInt();
            char pad = args.size() > 2 ? args[2]->toString()[0] : ' ';
            while ((int)s.size() < targetLen) s = pad + s;
            return Value::makeString(s);
        }},
        {"padStart", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            int targetLen = (int)args[1]->toInt();
            char pad = args.size() > 2 ? args[2]->toString()[0] : ' ';
            while ((int)s.size() < targetLen) s = pad + s;
            return Value::makeString(s);
        }},
        {"padRight", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            int targetLen = (int)args[1]->toInt();
            char pad = args.size() > 2 ? args[2]->toString()[0] : ' ';
            while ((int)s.size() < targetLen) s += pad;
            return Value::makeString(s);
        }},
        {"padEnd", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            int targetLen = (int)args[1]->toInt();
            char pad = args.size() > 2 ? args[2]->toString()[0] : ' ';
            while ((int)s.size() < targetLen) s += pad;
            return Value::makeString(s);
        }},
        {"capitalize", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            if (!s.empty()) s[0] = toupper(s[0]);
            return Value::makeString(s);
        }},
        {"title", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            bool nextUpper = true;
            for (auto& c : s) {
                if (nextUpper && std::isalpha(c)) { c = toupper(c); nextUpper = false; }
                else if (c == ' ') nextUpper = true;
            }
            return Value::makeString(s);
        }},
        {"isDigit", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            return Value::makeBool(!s.empty() && std::all_of(s.begin(), s.end(), ::isdigit));
        }},
        {"isAlpha", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            return Value::makeBool(!s.empty() && std::all_of(s.begin(), s.end(), ::isalpha));
        }},
        {"isAlphaNumeric", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            return Value::makeBool(!s.empty() && std::all_of(s.begin(), s.end(), ::isalnum));
        }},
        {"isUpper", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            return Value::makeBool(!s.empty() && std::all_of(s.begin(), s.end(), ::isupper));
        }},
        {"isLower", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString();
            return Value::makeBool(!s.empty() && std::all_of(s.begin(), s.end(), ::islower));
        }},
        {"isEmpty", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeBool(args[0]->toString().empty());
        }},
        {"count", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = args[0]->toString(), sub = args[1]->toString();
            int count = 0; size_t pos = 0;
            while (!sub.empty() && (pos = s.find(sub, pos)) != std::string::npos) { count++; pos += sub.length(); }
            return Value::makeInt(count);
        }},
        {"charCodeAt", [](std::vector<ValuePtr> args) -> ValuePtr {
            int idx = args.size() > 1 ? (int)args[1]->toInt() : 0;
            std::string s = args[0]->toString();
            if (idx >= 0 && idx < (int)s.size()) return Value::makeInt((int)s[idx]);
            return Value::makeInt(0);
        }},
        {"fromCharCode", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s;
            for (auto& a : args) s += (char)(int)a->toInt();
            return Value::makeString(s);
        }},
    });
}

// ==================== Array Functions ====================
void Builtins::registerArray(std::shared_ptr<Environment> env, Runtime* rt) {
    defineNamespace(env, "array", {
        {"create", [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeArray();
            int size = (int)args[0]->toInt();
            ValuePtr fill = args.size() > 1 ? args[1] : Value::makeNull();
            auto arr = Value::makeArray();
            for (int i = 0; i < size; i++) arr->arrayValue.push_back(fill);
            return arr;
        }},
        {"range", [](std::vector<ValuePtr> args) -> ValuePtr {
            int start = 0, end = 0, step = 1;
            if (args.size() == 1) { end = (int)args[0]->toInt(); }
            else if (args.size() >= 2) { start = (int)args[0]->toInt(); end = (int)args[1]->toInt(); }
            if (args.size() >= 3) step = (int)args[2]->toInt();
            auto arr = Value::makeArray();
            if (step > 0) for (int i = start; i < end; i += step) arr->arrayValue.push_back(Value::makeInt(i));
            else if (step < 0) for (int i = start; i > end; i += step) arr->arrayValue.push_back(Value::makeInt(i));
            return arr;
        }},
        {"length", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeInt(args[0]->arrayValue.size());
        }},
        {"push", [](std::vector<ValuePtr> args) -> ValuePtr {
            for (size_t i = 1; i < args.size(); i++) args[0]->arrayValue.push_back(args[i]);
            return args[0];
        }},
        {"pop", [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args[0]->arrayValue.empty()) return Value::makeNull();
            auto v = args[0]->arrayValue.back(); args[0]->arrayValue.pop_back(); return v;
        }},
        {"shift", [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args[0]->arrayValue.empty()) return Value::makeNull();
            auto v = args[0]->arrayValue.front(); args[0]->arrayValue.erase(args[0]->arrayValue.begin()); return v;
        }},
        {"unshift", [](std::vector<ValuePtr> args) -> ValuePtr {
            for (size_t i = args.size() - 1; i >= 1; i--) args[0]->arrayValue.insert(args[0]->arrayValue.begin(), args[i]);
            return args[0];
        }},
        {"indexOf", [](std::vector<ValuePtr> args) -> ValuePtr {
            for (size_t i = 0; i < args[0]->arrayValue.size(); i++) {
                if (args[0]->arrayValue[i]->toString() == args[1]->toString()) return Value::makeInt(i);
            }
            return Value::makeInt(-1);
        }},
        {"contains", [](std::vector<ValuePtr> args) -> ValuePtr {
            for (auto& v : args[0]->arrayValue) {
                if (v->toString() == args[1]->toString()) return Value::makeBool(true);
            }
            return Value::makeBool(false);
        }},
        {"reverse", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::reverse(args[0]->arrayValue.begin(), args[0]->arrayValue.end());
            return args[0];
        }},
        {"sort", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::sort(args[0]->arrayValue.begin(), args[0]->arrayValue.end(),
                [](const ValuePtr& a, const ValuePtr& b) { return a->toNumber() < b->toNumber(); });
            return args[0];
        }},
        {"concat", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto result = Value::makeArray();
            for (auto& a : args) {
                if (a->type == ValueType::ARRAY) {
                    for (auto& v : a->arrayValue) result->arrayValue.push_back(v);
                } else {
                    result->arrayValue.push_back(a);
                }
            }
            return result;
        }},
        {"slice", [](std::vector<ValuePtr> args) -> ValuePtr {
            int start = args.size() > 1 ? (int)args[1]->toInt() : 0;
            int end = args.size() > 2 ? (int)args[2]->toInt() : (int)args[0]->arrayValue.size();
            auto result = Value::makeArray();
            for (int i = start; i < end && i < (int)args[0]->arrayValue.size(); i++) {
                result->arrayValue.push_back(args[0]->arrayValue[i]);
            }
            return result;
        }},
        {"splice", [](std::vector<ValuePtr> args) -> ValuePtr {
            int start = (int)args[1]->toInt();
            int deleteCount = args.size() > 2 ? (int)args[2]->toInt() : (int)args[0]->arrayValue.size() - start;
            auto removed = Value::makeArray();
            for (int i = 0; i < deleteCount && start < (int)args[0]->arrayValue.size(); i++) {
                removed->arrayValue.push_back(args[0]->arrayValue[start]);
                args[0]->arrayValue.erase(args[0]->arrayValue.begin() + start);
            }
            for (size_t i = 3; i < args.size(); i++) {
                args[0]->arrayValue.insert(args[0]->arrayValue.begin() + start + (i - 3), args[i]);
            }
            return removed;
        }},
        {"flatten", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto result = Value::makeArray();
            std::function<void(const ValuePtr&)> flattenHelper = [&](const ValuePtr& v) {
                if (v->type == ValueType::ARRAY) {
                    for (auto& sub : v->arrayValue) flattenHelper(sub);
                } else {
                    result->arrayValue.push_back(v);
                }
            };
            flattenHelper(args[0]);
            return result;
        }},
        {"unique", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto result = Value::makeArray();
            std::unordered_set<std::string> seen;
            for (auto& v : args[0]->arrayValue) {
                if (seen.insert(v->toString()).second) result->arrayValue.push_back(v);
            }
            return result;
        }},
        {"zip", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto result = Value::makeArray();
            if (args.size() < 2) return result;
            size_t len = args[0]->arrayValue.size();
            for (size_t i = 1; i < args.size(); i++) len = std::min(len, args[i]->arrayValue.size());
            for (size_t i = 0; i < len; i++) {
                auto pair = Value::makeArray();
                for (auto& a : args) pair->arrayValue.push_back(a->arrayValue[i]);
                result->arrayValue.push_back(pair);
            }
            return result;
        }},
        {"fill", [](std::vector<ValuePtr> args) -> ValuePtr {
            ValuePtr fillVal = args.size() > 1 ? args[1] : Value::makeNull();
            for (auto& v : args[0]->arrayValue) v = fillVal;
            return args[0];
        }},
        {"clear", [](std::vector<ValuePtr> args) -> ValuePtr {
            args[0]->arrayValue.clear();
            return args[0];
        }},
        {"join", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string delim = args.size() > 1 ? args[1]->toString() : ",";
            std::string result;
            for (size_t i = 0; i < args[0]->arrayValue.size(); i++) {
                if (i > 0) result += delim;
                result += args[0]->arrayValue[i]->toString();
            }
            return Value::makeString(result);
        }},
    });
}

// ==================== HashMap Functions ====================
void Builtins::registerHashMap(std::shared_ptr<Environment> env, Runtime* rt) {
    // Global HashMap() constructor
    defineFunc(env, "HashMap", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeHashMap();
    });

    defineNamespace(env, "hashmap", {
        {"create", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeHashMap();
        }},
        {"set", [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 3) return Value::makeNull();
            args[0]->objectValue[args[1]->toString()] = args[2];
            return args[0];
        }},
        {"get", [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::makeNull();
            auto it = args[0]->objectValue.find(args[1]->toString());
            return it != args[0]->objectValue.end() ? it->second : Value::makeNull();
        }},
        {"has", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeBool(args[0]->objectValue.count(args[1]->toString()) > 0);
        }},
        {"remove", [](std::vector<ValuePtr> args) -> ValuePtr {
            args[0]->objectValue.erase(args[1]->toString());
            return args[0];
        }},
        {"keys", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto arr = Value::makeArray();
            for (auto& [k, v] : args[0]->objectValue) arr->arrayValue.push_back(Value::makeString(k));
            return arr;
        }},
        {"values", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto arr = Value::makeArray();
            for (auto& [k, v] : args[0]->objectValue) arr->arrayValue.push_back(v);
            return arr;
        }},
        {"entries", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto arr = Value::makeArray();
            for (auto& [k, v] : args[0]->objectValue) {
                auto pair = Value::makeArray();
                pair->arrayValue.push_back(Value::makeString(k));
                pair->arrayValue.push_back(v);
                arr->arrayValue.push_back(pair);
            }
            return arr;
        }},
        {"size", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeInt(args[0]->objectValue.size());
        }},
        {"clear", [](std::vector<ValuePtr> args) -> ValuePtr {
            args[0]->objectValue.clear();
            return args[0];
        }},
        {"merge", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto result = Value::makeHashMap();
            for (auto& a : args) {
                for (auto& [k, v] : a->objectValue) result->objectValue[k] = v;
            }
            return result;
        }},
    });
}

// ==================== Object Functions ====================
void Builtins::registerObject(std::shared_ptr<Environment> env, Runtime* rt) {
    defineNamespace(env, "object", {
        {"keys", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto arr = Value::makeArray();
            if (args[0]->type == ValueType::OBJECT || args[0]->type == ValueType::HASHMAP) {
                for (auto& [k, v] : args[0]->objectValue) arr->arrayValue.push_back(Value::makeString(k));
            } else if (args[0]->type == ValueType::INSTANCE) {
                for (auto& [k, v] : args[0]->properties) arr->arrayValue.push_back(Value::makeString(k));
            }
            return arr;
        }},
        {"values", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto arr = Value::makeArray();
            if (args[0]->type == ValueType::OBJECT || args[0]->type == ValueType::HASHMAP) {
                for (auto& [k, v] : args[0]->objectValue) arr->arrayValue.push_back(v);
            } else if (args[0]->type == ValueType::INSTANCE) {
                for (auto& [k, v] : args[0]->properties) arr->arrayValue.push_back(v);
            }
            return arr;
        }},
        {"entries", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto arr = Value::makeArray();
            auto& map = (args[0]->type == ValueType::INSTANCE) ? args[0]->properties : args[0]->objectValue;
            for (auto& [k, v] : map) {
                auto pair = Value::makeArray();
                pair->arrayValue.push_back(Value::makeString(k));
                pair->arrayValue.push_back(v);
                arr->arrayValue.push_back(pair);
            }
            return arr;
        }},
        {"assign", [](std::vector<ValuePtr> args) -> ValuePtr {
            for (size_t i = 1; i < args.size(); i++) {
                for (auto& [k, v] : args[i]->objectValue) {
                    args[0]->objectValue[k] = v;
                }
            }
            return args[0];
        }},
        {"freeze", [](std::vector<ValuePtr> args) -> ValuePtr {
            // Mark as frozen (simplified)
            return args[0];
        }},
        {"clone", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto result = Value::makeObject();
            result->objectValue = args[0]->objectValue;
            return result;
        }},
        {"has", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeBool(args[0]->objectValue.count(args[1]->toString()) > 0);
        }},
    });
}

// ==================== Date & Time ====================
void Builtins::registerDateTime(std::shared_ptr<Environment> env, Runtime* rt) {
    defineNamespace(env, "date", {
        {"now", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto now = std::chrono::system_clock::now();
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
            return Value::makeInt(ms);
        }},
        {"timestamp", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeInt(std::time(nullptr));
        }},
        {"format", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::time_t t = args.size() > 0 ? (std::time_t)args[0]->toInt() : std::time(nullptr);
            std::string fmt = args.size() > 1 ? args[1]->toString() : "%Y-%m-%d %H:%M:%S";
            std::tm tm_buf;
#ifdef _WIN32
            localtime_s(&tm_buf, &t);
#else
            localtime_r(&t, &tm_buf);
#endif
            char buf[256];
            std::strftime(buf, sizeof(buf), fmt.c_str(), &tm_buf);
            return Value::makeString(buf);
        }},
        {"year", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::time_t t = args.size() > 0 ? (std::time_t)args[0]->toInt() : std::time(nullptr);
            std::tm tm_buf;
#ifdef _WIN32
            localtime_s(&tm_buf, &t);
#else
            localtime_r(&t, &tm_buf);
#endif
            return Value::makeInt(tm_buf.tm_year + 1900);
        }},
        {"month", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::time_t t = args.size() > 0 ? (std::time_t)args[0]->toInt() : std::time(nullptr);
            std::tm tm_buf;
#ifdef _WIN32
            localtime_s(&tm_buf, &t);
#else
            localtime_r(&t, &tm_buf);
#endif
            return Value::makeInt(tm_buf.tm_mon + 1);
        }},
        {"day", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::time_t t = args.size() > 0 ? (std::time_t)args[0]->toInt() : std::time(nullptr);
            std::tm tm_buf;
#ifdef _WIN32
            localtime_s(&tm_buf, &t);
#else
            localtime_r(&t, &tm_buf);
#endif
            return Value::makeInt(tm_buf.tm_mday);
        }},
        {"hour", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::time_t t = args.size() > 0 ? (std::time_t)args[0]->toInt() : std::time(nullptr);
            std::tm tm_buf;
#ifdef _WIN32
            localtime_s(&tm_buf, &t);
#else
            localtime_r(&t, &tm_buf);
#endif
            return Value::makeInt(tm_buf.tm_hour);
        }},
        {"minute", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::time_t t = args.size() > 0 ? (std::time_t)args[0]->toInt() : std::time(nullptr);
            std::tm tm_buf;
#ifdef _WIN32
            localtime_s(&tm_buf, &t);
#else
            localtime_r(&t, &tm_buf);
#endif
            return Value::makeInt(tm_buf.tm_min);
        }},
        {"second", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::time_t t = args.size() > 0 ? (std::time_t)args[0]->toInt() : std::time(nullptr);
            std::tm tm_buf;
#ifdef _WIN32
            localtime_s(&tm_buf, &t);
#else
            localtime_r(&t, &tm_buf);
#endif
            return Value::makeInt(tm_buf.tm_sec);
        }},
        {"dayOfWeek", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::time_t t = args.size() > 0 ? (std::time_t)args[0]->toInt() : std::time(nullptr);
            std::tm tm_buf;
#ifdef _WIN32
            localtime_s(&tm_buf, &t);
#else
            localtime_r(&t, &tm_buf);
#endif
            return Value::makeInt(tm_buf.tm_wday);
        }},
        {"dayOfYear", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::time_t t = args.size() > 0 ? (std::time_t)args[0]->toInt() : std::time(nullptr);
            std::tm tm_buf;
#ifdef _WIN32
            localtime_s(&tm_buf, &t);
#else
            localtime_r(&t, &tm_buf);
#endif
            return Value::makeInt(tm_buf.tm_yday + 1);
        }},
        {"isLeapYear", [](std::vector<ValuePtr> args) -> ValuePtr {
            int y = (int)args[0]->toInt();
            return Value::makeBool((y % 4 == 0 && y % 100 != 0) || y % 400 == 0);
        }},
        {"daysInMonth", [](std::vector<ValuePtr> args) -> ValuePtr {
            int y = (int)args[0]->toInt(), m = (int)args[1]->toInt();
            int days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
            if (m == 2 && ((y%4==0 && y%100!=0) || y%400==0)) return Value::makeInt(29);
            return Value::makeInt(days[m-1]);
        }},
        {"elapsed", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto start = std::chrono::high_resolution_clock::now();
            // Returns a timer object
            return Value::makeInt(std::chrono::duration_cast<std::chrono::microseconds>(start.time_since_epoch()).count());
        }},
    });

    // Timer functions
    defineFunc(env, "sleep", [](std::vector<ValuePtr> args) -> ValuePtr {
        int ms = args.size() > 0 ? (int)args[0]->toInt() : 1000;
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        return Value::makeNone();
    });

    defineFunc(env, "clock", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto now = std::chrono::high_resolution_clock::now();
        auto us = std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch()).count();
        return Value::makeFloat(us / 1000000.0);
    });

    defineFunc(env, "millis", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto now = std::chrono::high_resolution_clock::now();
        return Value::makeInt(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count());
    });
}

// ==================== System Functions ====================
void Builtins::registerSystem(std::shared_ptr<Environment> env, Runtime* rt) {
    defineNamespace(env, "sys", {
        {"platform", [](std::vector<ValuePtr> args) -> ValuePtr {
#ifdef _WIN32
            return Value::makeString("windows");
#elif __APPLE__
            return Value::makeString("macos");
#else
            return Value::makeString("linux");
#endif
        }},
        {"arch", [](std::vector<ValuePtr> args) -> ValuePtr {
#if defined(__x86_64__) || defined(_M_X64)
            return Value::makeString("x64");
#elif defined(__aarch64__) || defined(_M_ARM64)
            return Value::makeString("arm64");
#else
            return Value::makeString("x86");
#endif
        }},
        {"cpuCount", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeInt(std::thread::hardware_concurrency());
        }},
        {"argv", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeArray(); // Populated by CLI
        }},
        {"env", [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::makeNull();
            const char* val = std::getenv(args[0]->toString().c_str());
            return val ? Value::makeString(val) : Value::makeNull();
        }},
        {"setEnv", [](std::vector<ValuePtr> args) -> ValuePtr {
#ifdef _WIN32
            _putenv_s(args[0]->toString().c_str(), args[1]->toString().c_str());
#else
            setenv(args[0]->toString().c_str(), args[1]->toString().c_str(), 1);
#endif
            return Value::makeNone();
        }},
        {"cwd", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeString(std::filesystem::current_path().string());
        }},
        {"exit", [](std::vector<ValuePtr> args) -> ValuePtr {
            int code = args.size() > 0 ? (int)args[0]->toInt() : 0;
            std::exit(code);
            return Value::makeNone();
        }},
        {"version", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeString("Versscript 1.0.0");
        }},
        {"uptime", [](std::vector<ValuePtr> args) -> ValuePtr {
            static auto start = std::chrono::steady_clock::now();
            auto now = std::chrono::steady_clock::now();
            return Value::makeFloat(std::chrono::duration<double>(now - start).count());
        }},
    });

    defineFunc(env, "exec", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        // Execute system command and capture output
        std::string cmd = args[0]->toString();
        std::array<char, 128> buffer;
        std::string result;
#ifdef _WIN32
        std::unique_ptr<FILE, decltype(&_pclose)> pipe(_popen(cmd.c_str(), "r"), _pclose);
#else
        std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
#endif
        if (!pipe) return Value::makeNull();
        while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
            result += buffer.data();
        }
        return Value::makeString(result);
    });

    // download(url, savePath) - Download a file from the internet (native, no import needed)
    defineFunc(env, "download", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("download(url, savePath) requires 2 arguments");
        rt->permissions().check("net.download");
        std::string url = args[0]->toString();
        std::string savePath = args[1]->toString();
#ifdef _WIN32
        std::string cmd = "powershell -NoProfile -Command \"Invoke-WebRequest -Uri '" + url 
            + "' -OutFile '" + savePath + "'\" 2>&1";
        std::array<char, 256> buffer;
        std::string result;
        FILE* pipe = _popen(cmd.c_str(), "r");
        if (!pipe) return Value::makeBool(false);
        while (fgets(buffer.data(), (int)buffer.size(), pipe) != nullptr) {
            result += buffer.data();
        }
        int exitCode = _pclose(pipe);
        if (exitCode != 0) return Value::makeString("Error: " + result);
#else
        std::string cmd = "curl -L -o '" + savePath + "' '" + url + "' 2>&1";
        int exitCode = std::system(cmd.c_str());
        if (exitCode != 0) return Value::makeBool(false);
#endif
        return Value::makeBool(true);
    });

    // run(filePath) - Execute/run a file using the system default handler
    defineFunc(env, "run", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) throw std::runtime_error("run(filePath) requires 1 argument");
        rt->permissions().check("file.execute");
        std::string path = args[0]->toString();
        if (!std::filesystem::exists(path)) return Value::makeString("Error: File not found: " + path);
#ifdef _WIN32
        std::string cmd = "\"" + path + "\" 2>&1";
        std::array<char, 256> buffer;
        std::string result;
        FILE* pipe = _popen(cmd.c_str(), "r");
        if (!pipe) return Value::makeString("Error: Cannot execute file");
        while (fgets(buffer.data(), (int)buffer.size(), pipe) != nullptr) {
            result += buffer.data();
        }
        _pclose(pipe);
        while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
        return Value::makeString(result);
#else
        std::string cmd = "\"" + path + "\" 2>&1";
        std::array<char, 256> buffer;
        std::string result;
        FILE* pipe = popen(cmd.c_str(), "r");
        if (!pipe) return Value::makeString("Error: Cannot execute file");
        while (fgets(buffer.data(), (int)buffer.size(), pipe) != nullptr) {
            result += buffer.data();
        }
        pclose(pipe);
        while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
        return Value::makeString(result);
#endif
    });

    // open(filePath) - Open a file with the system default application
    defineFunc(env, "open", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) throw std::runtime_error("open(filePath) requires 1 argument");
        rt->permissions().check("file.execute");
        std::string path = args[0]->toString();
#ifdef _WIN32
        std::string cmd = "start \"\" \"" + path + "\"";
        std::system(cmd.c_str());
#elif __APPLE__
        std::string cmd = "open \"" + path + "\"";
        std::system(cmd.c_str());
#else
        std::string cmd = "xdg-open \"" + path + "\" 2>/dev/null";
        std::system(cmd.c_str());
#endif
        return Value::makeBool(true);
    });

    defineFunc(env, "assert", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || !args[0]->toBool()) {
            std::string msg = args.size() > 1 ? args[1]->toString() : "Assertion failed";
            throw std::runtime_error(msg);
        }
        return Value::makeNone();
    });

    defineFunc(env, "length", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeInt(0);
        auto& v = args[0];
        if (v->type == ValueType::STRING) return Value::makeInt(v->stringValue.size());
        if (v->type == ValueType::ARRAY) return Value::makeInt(v->arrayValue.size());
        if (v->type == ValueType::OBJECT || v->type == ValueType::HASHMAP)
            return Value::makeInt(v->objectValue.size());
        return Value::makeInt(0);
    });

    auto parseFloatFn = [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeFloat(0);
        return Value::makeFloat(args[0]->toNumber());
    };
    defineFunc(env, "parseFloat", parseFloatFn);
    defineFunc(env, "toNumber", parseFloatFn);

    defineFunc(env, "parseInt", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeInt(0);
        return Value::makeInt(args[0]->toInt());
    });

    defineFunc(env, "typeof", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeString("undefined");
        switch (args[0]->type) {
            case ValueType::INTEGER: return Value::makeString("integer");
            case ValueType::FLOAT: return Value::makeString("float");
            case ValueType::STRING: return Value::makeString("string");
            case ValueType::BOOLEAN: return Value::makeString("boolean");
            case ValueType::ARRAY: return Value::makeString("array");
            case ValueType::OBJECT: return Value::makeString("object");
            case ValueType::HASHMAP: return Value::makeString("hashmap");
            case ValueType::FUNCTION:
            case ValueType::NATIVE_FUNCTION: return Value::makeString("function");
            case ValueType::CLASS: return Value::makeString("class");
            case ValueType::INSTANCE: return Value::makeString("instance");
            case ValueType::NULL_VALUE: return Value::makeString("null");
            default: return Value::makeString("undefined");
        }
    });

    defineFunc(env, "instanceof", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        if (args[0]->type == ValueType::INSTANCE) {
            // accept a class value or a class name; walk up the inheritance chain
            std::string want = args[1]->classDef ? args[1]->classDef->name : args[1]->toString();
            if (args[0]->className == want) return Value::makeBool(true);
            for (auto c = args[0]->instanceClass; c; c = c->parent)
                if (c->name == want || c->parentName == want) return Value::makeBool(true);
            return Value::makeBool(false);
        }
        return Value::makeBool(false);
    });

    defineFunc(env, "hasKey", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        std::string key = args[1]->toString();
        if (args[0]->type == ValueType::OBJECT || args[0]->type == ValueType::HASHMAP) {
            return Value::makeBool(args[0]->objectValue.count(key) > 0);
        }
        if (args[0]->type == ValueType::INSTANCE) {
            return Value::makeBool(args[0]->properties.count(key) > 0);
        }
        return Value::makeBool(false);
    });

    defineFunc(env, "len", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeInt(0);
        switch (args[0]->type) {
            case ValueType::STRING: return Value::makeInt(args[0]->stringValue.size());
            case ValueType::ARRAY: return Value::makeInt(args[0]->arrayValue.size());
            case ValueType::OBJECT:
            case ValueType::HASHMAP: return Value::makeInt(args[0]->objectValue.size());
            default: return Value::makeInt(0);
        }
    });

    // ── Standalone string convenience functions ──
    defineFunc(env, "substring", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        int start = (int)args[1]->toInt();
        int length = args.size() > 2 ? (int)args[2]->toInt() - start : (int)s.size() - start;
        if (start < 0) start = 0;
        if (start >= (int)s.size()) return Value::makeString("");
        if (length < 0) length = 0;
        return Value::makeString(s.substr(start, length));
    });

    defineFunc(env, "split", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        std::string delim = args.size() > 1 ? args[1]->toString() : " ";
        auto arr = Value::makeArray();
        size_t pos = 0;
        if (delim.empty()) {   // split("abc", "") -> ["a", "b", "c"]
            for (char ch : s) arr->arrayValue.push_back(Value::makeString(std::string(1, ch)));
            return arr;
        }
        while ((pos = s.find(delim)) != std::string::npos) {
            arr->arrayValue.push_back(Value::makeString(s.substr(0, pos)));
            s.erase(0, pos + delim.length());
        }
        arr->arrayValue.push_back(Value::makeString(s));
        return arr;
    });

    defineFunc(env, "toLower", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        std::transform(s.begin(), s.end(), s.begin(), ::tolower);
        return Value::makeString(s);
    });

    defineFunc(env, "toUpper", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        std::transform(s.begin(), s.end(), s.begin(), ::toupper);
        return Value::makeString(s);
    });

    defineFunc(env, "trim", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        s.erase(0, s.find_first_not_of(" \t\r\n"));
        s.erase(s.find_last_not_of(" \t\r\n") + 1);
        return Value::makeString(s);
    });

    defineFunc(env, "startsWith", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString(), pre = args[1]->toString();
        return Value::makeBool(s.size() >= pre.size() && s.substr(0, pre.size()) == pre);
    });

    defineFunc(env, "endsWith", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString(), suf = args[1]->toString();
        if (suf.size() > s.size()) return Value::makeBool(false);
        return Value::makeBool(s.compare(s.size()-suf.size(), suf.size(), suf) == 0);
    });

    defineFunc(env, "indexOf", [](std::vector<ValuePtr> args) -> ValuePtr {
        // indexOf(text, part [, start])
        size_t from = args.size() > 2 && args[2]->toInt() > 0 ? (size_t)args[2]->toInt() : 0;
        auto pos = args[0]->toString().find(args[1]->toString(), from);
        return Value::makeInt(pos != std::string::npos ? (int64_t)pos : -1);
    });

    defineFunc(env, "charAt", [](std::vector<ValuePtr> args) -> ValuePtr {
        int idx = (int)args[1]->toInt();
        std::string s = args[0]->toString();
        if (idx >= 0 && idx < (int)s.size()) return Value::makeString(std::string(1, s[idx]));
        return Value::makeString("");
    });

    defineFunc(env, "replace", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        std::string from = args[1]->toString(), to = args[2]->toString();
        size_t pos = 0;
        while (!from.empty() && (pos = s.find(from, pos)) != std::string::npos) {
            s.replace(pos, from.length(), to);
            pos += to.length();
        }
        return Value::makeString(s);
    });

    defineFunc(env, "contains", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeBool(args[0]->toString().find(args[1]->toString()) != std::string::npos);
    });

    defineFunc(env, "join", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args[0]->type != ValueType::ARRAY) return Value::makeString(args[0]->toString());
        std::string delim = args.size() > 1 ? args[1]->toString() : "";
        std::string result;
        for (size_t i = 0; i < args[0]->arrayValue.size(); i++) {
            if (i > 0) result += delim;
            result += args[0]->arrayValue[i]->toString();
        }
        return Value::makeString(result);
    });
}

// ==================== Filesystem ====================
void Builtins::registerFilesystem(std::shared_ptr<Environment> env, Runtime* rt) {
    defineNamespace(env, "fs", {
        {"readFile", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            rt->permissions().check("file.read");
            std::ifstream file(args[0]->toString());
            if (!file) return Value::makeNull();
            std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
            return Value::makeString(content);
        }},
        {"writeFile", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            rt->permissions().check("file.write");
            std::ofstream file(args[0]->toString());
            if (!file) return Value::makeBool(false);
            file << args[1]->toString();
            return Value::makeBool(true);
        }},
        {"appendFile", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            rt->permissions().check("file.write");
            std::ofstream file(args[0]->toString(), std::ios::app);
            if (!file) return Value::makeBool(false);
            file << args[1]->toString();
            return Value::makeBool(true);
        }},
        {"exists", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeBool(std::filesystem::exists(args[0]->toString()));
        }},
        {"isFile", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeBool(std::filesystem::is_regular_file(args[0]->toString()));
        }},
        {"isDir", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeBool(std::filesystem::is_directory(args[0]->toString()));
        }},
        {"mkdir", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            rt->permissions().check("file.write");
            return Value::makeBool(std::filesystem::create_directories(args[0]->toString()));
        }},
        {"remove", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            rt->permissions().check("file.delete");
            return Value::makeBool(std::filesystem::remove(args[0]->toString()));
        }},
        {"removeAll", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            rt->permissions().check("file.delete");
            return Value::makeInt(std::filesystem::remove_all(args[0]->toString()));
        }},
        {"rename", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            rt->permissions().check("file.write");
            std::filesystem::rename(args[0]->toString(), args[1]->toString());
            return Value::makeBool(true);
        }},
        {"copy", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            rt->permissions().check("file.write");
            std::filesystem::copy(args[0]->toString(), args[1]->toString(),
                                   std::filesystem::copy_options::overwrite_existing);
            return Value::makeBool(true);
        }},
        {"listDir", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto arr = Value::makeArray();
            for (auto& entry : std::filesystem::directory_iterator(args[0]->toString())) {
                arr->arrayValue.push_back(Value::makeString(entry.path().filename().string()));
            }
            return arr;
        }},
        {"listDirRecursive", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto arr = Value::makeArray();
            for (auto& entry : std::filesystem::recursive_directory_iterator(args[0]->toString())) {
                arr->arrayValue.push_back(Value::makeString(entry.path().string()));
            }
            return arr;
        }},
        {"fileSize", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeInt(std::filesystem::file_size(args[0]->toString()));
        }},
        {"absolutePath", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeString(std::filesystem::absolute(args[0]->toString()).string());
        }},
        {"extension", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeString(std::filesystem::path(args[0]->toString()).extension().string());
        }},
        {"filename", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeString(std::filesystem::path(args[0]->toString()).filename().string());
        }},
        {"dirname", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeString(std::filesystem::path(args[0]->toString()).parent_path().string());
        }},
        {"stem", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeString(std::filesystem::path(args[0]->toString()).stem().string());
        }},
        {"tempDir", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeString(std::filesystem::temp_directory_path().string());
        }},
    });
}

// ==================== JSON ====================
// Recursive descent JSON parser
static void jsonSkipWS(const std::string& s, size_t& i) {
    while (i < s.size() && (s[i]==' '||s[i]=='\t'||s[i]=='\n'||s[i]=='\r')) i++;
}

static ValuePtr jsonParseValue(const std::string& s, size_t& i);

static std::string jsonParseString(const std::string& s, size_t& i) {
    if (i >= s.size() || s[i] != '"') throw std::runtime_error("json.parse: expected '\"'");
    i++; // skip opening "
    std::string result;
    while (i < s.size() && s[i] != '"') {
        if (s[i] == '\\' && i + 1 < s.size()) {
            i++;
            switch (s[i]) {
                case '"': result += '"'; break;
                case '\\': result += '\\'; break;
                case '/': result += '/'; break;
                case 'b': result += '\b'; break;
                case 'f': result += '\f'; break;
                case 'n': result += '\n'; break;
                case 'r': result += '\r'; break;
                case 't': result += '\t'; break;
                case 'u': {
                    if (i + 4 < s.size()) {
                        std::string hex = s.substr(i+1, 4);
                        unsigned int cp = std::stoul(hex, nullptr, 16);
                        if (cp < 0x80) result += (char)cp;
                        else if (cp < 0x800) {
                            result += (char)(0xC0 | (cp >> 6));
                            result += (char)(0x80 | (cp & 0x3F));
                        } else {
                            result += (char)(0xE0 | (cp >> 12));
                            result += (char)(0x80 | ((cp >> 6) & 0x3F));
                            result += (char)(0x80 | (cp & 0x3F));
                        }
                        i += 4;
                    }
                    break;
                }
                default: result += s[i]; break;
            }
        } else {
            result += s[i];
        }
        i++;
    }
    if (i < s.size()) i++; // skip closing "
    return result;
}

static ValuePtr jsonParseValue(const std::string& s, size_t& i) {
    jsonSkipWS(s, i);
    if (i >= s.size()) return Value::makeNull();
    
    char c = s[i];
    
    // String
    if (c == '"') {
        return Value::makeString(jsonParseString(s, i));
    }
    // Object
    if (c == '{') {
        i++; // skip {
        auto obj = Value::makeObject();
        jsonSkipWS(s, i);
        if (i < s.size() && s[i] == '}') { i++; return obj; }
        while (i < s.size()) {
            jsonSkipWS(s, i);
            std::string key = jsonParseString(s, i);
            jsonSkipWS(s, i);
            if (i < s.size() && s[i] == ':') i++;
            ValuePtr val = jsonParseValue(s, i);
            obj->objectValue[key] = val;
            jsonSkipWS(s, i);
            if (i < s.size() && s[i] == ',') { i++; continue; }
            break;
        }
        jsonSkipWS(s, i);
        if (i < s.size() && s[i] == '}') i++;
        return obj;
    }
    // Array
    if (c == '[') {
        i++; // skip [
        auto arr = Value::makeArray();
        jsonSkipWS(s, i);
        if (i < s.size() && s[i] == ']') { i++; return arr; }
        while (i < s.size()) {
            arr->arrayValue.push_back(jsonParseValue(s, i));
            jsonSkipWS(s, i);
            if (i < s.size() && s[i] == ',') { i++; continue; }
            break;
        }
        jsonSkipWS(s, i);
        if (i < s.size() && s[i] == ']') i++;
        return arr;
    }
    // true
    if (s.compare(i, 4, "true") == 0) { i += 4; return Value::makeBool(true); }
    // false
    if (s.compare(i, 5, "false") == 0) { i += 5; return Value::makeBool(false); }
    // null
    if (s.compare(i, 4, "null") == 0) { i += 4; return Value::makeNull(); }
    // Number
    if (c == '-' || (c >= '0' && c <= '9')) {
        size_t start = i;
        if (s[i] == '-') i++;
        while (i < s.size() && s[i] >= '0' && s[i] <= '9') i++;
        bool isFloat = false;
        if (i < s.size() && s[i] == '.') { isFloat = true; i++; while (i < s.size() && s[i] >= '0' && s[i] <= '9') i++; }
        if (i < s.size() && (s[i] == 'e' || s[i] == 'E')) { isFloat = true; i++; if (i < s.size() && (s[i]=='+'||s[i]=='-')) i++; while (i < s.size() && s[i] >= '0' && s[i] <= '9') i++; }
        std::string numStr = s.substr(start, i - start);
        if (isFloat) return Value::makeFloat(std::stod(numStr));
        try {
            long long iv = std::stoll(numStr);
            if (iv >= INT_MIN && iv <= INT_MAX) return Value::makeInt((int)iv);
            return Value::makeFloat((double)iv);
        } catch (...) {
            return Value::makeFloat(std::stod(numStr));
        }
    }
    // Unknown — skip character
    i++;
    return Value::makeNull();
}

static std::string jsonStringifyValue(const ValuePtr& v, bool pretty, int indent) {
    std::string pad = pretty ? std::string(indent * 2, ' ') : "";
    std::string innerPad = pretty ? std::string((indent + 1) * 2, ' ') : "";
    std::string nl = pretty ? "\n" : "";
    switch (v->type) {
        case ValueType::NULL_VALUE: return "null";
        case ValueType::NONE: return "null";
        case ValueType::BOOLEAN: return v->boolValue ? "true" : "false";
        case ValueType::INTEGER: return std::to_string(v->intValue);
        case ValueType::FLOAT: {
            std::ostringstream ss; ss << v->floatValue; return ss.str();
        }
        case ValueType::STRING: {
            std::string escaped;
            for (char ch : v->stringValue) {
                switch (ch) {
                    case '"': escaped += "\\\""; break;
                    case '\\': escaped += "\\\\"; break;
                    case '\n': escaped += "\\n"; break;
                    case '\r': escaped += "\\r"; break;
                    case '\t': escaped += "\\t"; break;
                    case '\b': escaped += "\\b"; break;
                    case '\f': escaped += "\\f"; break;
                    default: escaped += ch; break;
                }
            }
            return "\"" + escaped + "\"";
        }
        case ValueType::ARRAY: {
            if (v->arrayValue.empty()) return "[]";
            std::string r = "[" + nl;
            for (size_t i = 0; i < v->arrayValue.size(); i++) {
                if (i > 0) r += "," + nl;
                r += innerPad + jsonStringifyValue(v->arrayValue[i], pretty, indent + 1);
            }
            return r + nl + pad + "]";
        }
        case ValueType::OBJECT:
        case ValueType::HASHMAP:
        case ValueType::INSTANCE: {
            auto& map = (v->type == ValueType::INSTANCE) ? v->properties : v->objectValue;
            if (map.empty()) return "{}";
            std::string r = "{" + nl;
            bool first = true;
            for (auto& [k, val] : map) {
                if (!first) r += "," + nl;
                r += innerPad + "\"" + k + "\":" + (pretty ? " " : "") + jsonStringifyValue(val, pretty, indent + 1);
                first = false;
            }
            return r + nl + pad + "}";
        }
        default: return "null";
    }
}

void Builtins::registerJSON(std::shared_ptr<Environment> env, Runtime* rt) {
    defineNamespace(env, "json", {
        {"parse", [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty() || args[0]->type != ValueType::STRING) return Value::makeNull();
            const std::string& s = args[0]->stringValue;
            if (s.empty()) return Value::makeNull();
            size_t pos = 0;
            return jsonParseValue(s, pos);
        }},
        {"stringify", [](std::vector<ValuePtr> args) -> ValuePtr {
            bool pretty = args.size() > 1 && args[1]->toBool();
            return Value::makeString(jsonStringifyValue(args[0], pretty, 0));
        }},
    });
}

// ==================== Type Functions ====================
void Builtins::registerType(std::shared_ptr<Environment> env, Runtime* rt) {
    // Already have typeof registered above
}

// ==================== Conversion Functions ====================
void Builtins::registerConversion(std::shared_ptr<Environment> env, Runtime* rt) {
    defineFunc(env, "toInt", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeInt(args[0]->toInt());
    });
    defineFunc(env, "toFloat", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeFloat(args[0]->toNumber());
    });
    defineFunc(env, "toString", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeString(args[0]->toString());
    });
    defineFunc(env, "toBool", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeBool(args[0]->toBool());
    });
    defineFunc(env, "toArray", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args[0]->type == ValueType::ARRAY) return args[0];
        auto arr = Value::makeArray();
        arr->arrayValue.push_back(args[0]);
        return arr;
    });
    defineFunc(env, "parseNumber", [](std::vector<ValuePtr> args) -> ValuePtr {
        try { return Value::makeFloat(std::stod(args[0]->toString())); }
        catch (...) { return Value::makeNull(); }
    });
    defineFunc(env, "parseInt", [](std::vector<ValuePtr> args) -> ValuePtr {
        int base = args.size() > 1 ? (int)args[1]->toInt() : 10;
        try { return Value::makeInt(std::stoll(args[0]->toString(), nullptr, base)); }
        catch (...) { return Value::makeNull(); }
    });
    defineFunc(env, "hex", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::stringstream ss;
        ss << std::hex << args[0]->toInt();
        return Value::makeString("0x" + ss.str());
    });
    defineFunc(env, "oct", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::stringstream ss;
        ss << std::oct << args[0]->toInt();
        return Value::makeString("0o" + ss.str());
    });
    defineFunc(env, "bin", [](std::vector<ValuePtr> args) -> ValuePtr {
        int64_t n = args[0]->toInt();
        std::string result;
        if (n == 0) result = "0";
        while (n > 0) { result = (char)('0' + (n & 1)) + result; n >>= 1; }
        return Value::makeString("0b" + result);
    });
    defineFunc(env, "chr", [](std::vector<ValuePtr> args) -> ValuePtr {
        return Value::makeString(std::string(1, (char)args[0]->toInt()));
    });
    defineFunc(env, "ord", [](std::vector<ValuePtr> args) -> ValuePtr {
        std::string s = args[0]->toString();
        return Value::makeInt(s.empty() ? 0 : (int)s[0]);
    });
}

// ==================== Random ====================
void Builtins::registerRandom(std::shared_ptr<Environment> env, Runtime* rt) {
    defineNamespace(env, "random", {
        {"int", [](std::vector<ValuePtr> args) -> ValuePtr {
            static std::mt19937 gen(std::random_device{}());
            int min = args.size() > 0 ? (int)args[0]->toInt() : 0;
            int max = args.size() > 1 ? (int)args[1]->toInt() : 100;
            std::uniform_int_distribution<> dist(min, max);
            return Value::makeInt(dist(gen));
        }},
        {"float", [](std::vector<ValuePtr> args) -> ValuePtr {
            static std::mt19937 gen(std::random_device{}());
            double min = args.size() > 0 ? args[0]->toNumber() : 0.0;
            double max = args.size() > 1 ? args[1]->toNumber() : 1.0;
            std::uniform_real_distribution<> dist(min, max);
            return Value::makeFloat(dist(gen));
        }},
        {"bool", [](std::vector<ValuePtr> args) -> ValuePtr {
            static std::mt19937 gen(std::random_device{}());
            return Value::makeBool(std::uniform_int_distribution<>(0, 1)(gen));
        }},
        {"choice", [](std::vector<ValuePtr> args) -> ValuePtr {
            if (args[0]->arrayValue.empty()) return Value::makeNull();
            static std::mt19937 gen(std::random_device{}());
            std::uniform_int_distribution<> dist(0, (int)args[0]->arrayValue.size() - 1);
            return args[0]->arrayValue[dist(gen)];
        }},
        {"shuffle", [](std::vector<ValuePtr> args) -> ValuePtr {
            static std::mt19937 gen(std::random_device{}());
            std::shuffle(args[0]->arrayValue.begin(), args[0]->arrayValue.end(), gen);
            return args[0];
        }},
        {"sample", [](std::vector<ValuePtr> args) -> ValuePtr {
            static std::mt19937 gen(std::random_device{}());
            int count = args.size() > 1 ? (int)args[1]->toInt() : 1;
            auto arr = args[0]->arrayValue;
            std::shuffle(arr.begin(), arr.end(), gen);
            auto result = Value::makeArray();
            for (int i = 0; i < count && i < (int)arr.size(); i++) {
                result->arrayValue.push_back(arr[i]);
            }
            return result;
        }},
        {"uuid", [](std::vector<ValuePtr> args) -> ValuePtr {
            static std::mt19937 gen(std::random_device{}());
            std::uniform_int_distribution<> dist(0, 15);
            const char* hex = "0123456789abcdef";
            std::string uuid = "xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx";
            for (auto& c : uuid) {
                if (c == 'x') c = hex[dist(gen)];
                else if (c == 'y') c = hex[(dist(gen) & 0x3) | 0x8];
            }
            return Value::makeString(uuid);
        }},
        {"seed", [](std::vector<ValuePtr> args) -> ValuePtr {
            // Seed is per-generator, simplified
            return Value::makeNone();
        }},
        {"gaussian", [](std::vector<ValuePtr> args) -> ValuePtr {
            static std::mt19937 gen(std::random_device{}());
            double mean = args.size() > 0 ? args[0]->toNumber() : 0.0;
            double stddev = args.size() > 1 ? args[1]->toNumber() : 1.0;
            std::normal_distribution<> dist(mean, stddev);
            return Value::makeFloat(dist(gen));
        }},
    });
}

// ==================== Logging ====================
void Builtins::registerLog(std::shared_ptr<Environment> env, Runtime* rt) {
    defineNamespace(env, "log", {
        {"info", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::cout << "[INFO] ";
            for (auto& a : args) std::cout << a->toString() << " ";
            std::cout << std::endl;
            return Value::makeNone();
        }},
        {"warn", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::cout << "[WARN] ";
            for (auto& a : args) std::cout << a->toString() << " ";
            std::cout << std::endl;
            return Value::makeNone();
        }},
        {"error", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::cerr << "[ERROR] ";
            for (auto& a : args) std::cerr << a->toString() << " ";
            std::cerr << std::endl;
            return Value::makeNone();
        }},
        {"debug", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::cout << "[DEBUG] ";
            for (auto& a : args) std::cout << a->toString() << " ";
            std::cout << std::endl;
            return Value::makeNone();
        }},
        {"trace", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::cout << "[TRACE] ";
            for (auto& a : args) std::cout << a->toString() << " ";
            std::cout << std::endl;
            return Value::makeNone();
        }},
        {"fatal", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::cerr << "[FATAL] ";
            for (auto& a : args) std::cerr << a->toString() << " ";
            std::cerr << std::endl;
            std::exit(1);
            return Value::makeNone();
        }},
        {"time", [](std::vector<ValuePtr> args) -> ValuePtr {
            auto now = std::chrono::system_clock::now();
            auto t = std::chrono::system_clock::to_time_t(now);
            std::tm tm_buf;
#ifdef _WIN32
            localtime_s(&tm_buf, &t);
#else
            localtime_r(&t, &tm_buf);
#endif
            char buf[32];
            std::strftime(buf, sizeof(buf), "%H:%M:%S", &tm_buf);
            std::string prefix = args.size() > 0 ? args[0]->toString() : "";
            std::cout << "[" << buf << "] " << prefix << std::endl;
            return Value::makeNone();
        }},
    });
}

// ==================== RAM Memory ====================
void Builtins::registerRAM(std::shared_ptr<Environment> env, Runtime* rt) {
    defineNamespace(env, "ram", {
        {"allocate", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            rt->permissions().check("memory.allocate");
            std::string name = args[0]->toString();
            size_t size = args.size() > 1 ? (size_t)args[1]->toInt() : 1024;
            rt->memory().allocate(name, size);
            return Value::makeBool(true);
        }},
        {"store", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            rt->memory().store(args[0]->toString(), args[1]->toString(), args[2]);
            return Value::makeBool(true);
        }},
        {"get", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            return rt->memory().get(args[0]->toString(), args[1]->toString());
        }},
        {"remove", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            rt->memory().remove(args[0]->toString(), args[1]->toString());
            return Value::makeBool(true);
        }},
        {"free", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            rt->memory().free(args[0]->toString());
            return Value::makeBool(true);
        }},
        {"size", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeInt(rt->memory().getSize(args[0]->toString()));
        }},
        {"used", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeInt(rt->memory().getUsed(args[0]->toString()));
        }},
        {"keys", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            return rt->memory().getKeys(args[0]->toString());
        }},
        {"clear", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            rt->memory().clear(args[0]->toString());
            return Value::makeBool(true);
        }},
        {"exists", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeBool(rt->memory().exists(args[0]->toString()));
        }},
        {"blocks", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            return rt->memory().listBlocks();
        }},
        {"stats", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            return rt->memory().stats();
        }},
    });
}

// ==================== Code Splitting ====================
void Builtins::registerCode(std::shared_ptr<Environment> env, Runtime* rt) {
    defineNamespace(env, "code", {
        {"split", [rt](std::vector<ValuePtr> args) -> ValuePtr {
            // Extract a class/function to a new file
            std::string name = args[0]->toString();
            std::string targetFile = args[1]->toString();
            
            ValuePtr val = rt->globalEnv()->get(name);
            if (!val) {
                throw std::runtime_error("Cannot split: '" + name + "' not found");
            }
            
            // Generate code
            std::string code;
            if (val->type == ValueType::CLASS) {
                code = "// Auto-split from main file\n";
                code += "class " + name + " {\n";
                if (val->classDef) {
                    for (auto& [mName, method] : val->classDef->methods) {
                        code += "    function " + mName + "() {\n";
                        code += "        // Method body\n";
                        code += "    }\n";
                    }
                }
                code += "}\n";
            } else if (val->type == ValueType::FUNCTION) {
                code = "// Auto-split from main file\n";
                code += "function " + name + "() {\n";
                code += "    // Function body\n";
                code += "}\n";
            }
            
            std::ofstream file(targetFile);
            if (file) {
                file << code;
                return Value::makeBool(true);
            }
            return Value::makeBool(false);
        }},
    });
}

// ==================== Thread Utilities ====================
void Builtins::registerThread(std::shared_ptr<Environment> env, Runtime* rt) {
    defineNamespace(env, "thread", {
        {"sleep", [](std::vector<ValuePtr> args) -> ValuePtr {
            int ms = (int)args[0]->toInt();
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));
            return Value::makeNone();
        }},
        {"id", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::stringstream ss;
            ss << std::this_thread::get_id();
            return Value::makeString(ss.str());
        }},
        {"yield", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::this_thread::yield();
            return Value::makeNone();
        }},
        {"cpuCount", [](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::makeInt(std::thread::hardware_concurrency());
        }},
    });
}

// ==================== Regex ====================
void Builtins::registerRegex(std::shared_ptr<Environment> env, Runtime* rt) {
    defineNamespace(env, "regex", {
        {"match", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::regex re(args[1]->toString());
            std::smatch m;
            std::string s = args[0]->toString();
            if (std::regex_search(s, m, re)) {
                auto arr = Value::makeArray();
                for (auto& sub : m) arr->arrayValue.push_back(Value::makeString(sub.str()));
                return arr;
            }
            return Value::makeNull();
        }},
        {"matchAll", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::regex re(args[1]->toString());
            std::string s = args[0]->toString();
            auto arr = Value::makeArray();
            auto begin = std::sregex_iterator(s.begin(), s.end(), re);
            auto end = std::sregex_iterator();
            for (auto it = begin; it != end; ++it) {
                arr->arrayValue.push_back(Value::makeString((*it)[0].str()));
            }
            return arr;
        }},
        {"test", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::regex re(args[1]->toString());
            return Value::makeBool(std::regex_search(args[0]->toString(), re));
        }},
        {"replace", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::regex re(args[1]->toString());
            return Value::makeString(std::regex_replace(args[0]->toString(), re, args[2]->toString()));
        }},
        {"split", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::regex re(args[1]->toString());
            std::string s = args[0]->toString();
            auto arr = Value::makeArray();
            std::sregex_token_iterator begin(s.begin(), s.end(), re, -1);
            std::sregex_token_iterator end;
            for (auto it = begin; it != end; ++it) {
                arr->arrayValue.push_back(Value::makeString(it->str()));
            }
            return arr;
        }},
    });
}

// ==================== Encoding ====================
void Builtins::registerEncoding(std::shared_ptr<Environment> env, Runtime* rt) {
    defineNamespace(env, "encoding", {
        {"base64Encode", [](std::vector<ValuePtr> args) -> ValuePtr {
            static const char table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            std::string input = args[0]->toString();
            std::string output;
            int i = 0;
            unsigned char array3[3], array4[4];
            size_t inLen = input.size();
            const unsigned char* bytesToEncode = reinterpret_cast<const unsigned char*>(input.data());
            
            while (inLen--) {
                array3[i++] = *(bytesToEncode++);
                if (i == 3) {
                    array4[0] = (array3[0] & 0xfc) >> 2;
                    array4[1] = ((array3[0] & 0x03) << 4) + ((array3[1] & 0xf0) >> 4);
                    array4[2] = ((array3[1] & 0x0f) << 2) + ((array3[2] & 0xc0) >> 6);
                    array4[3] = array3[2] & 0x3f;
                    for (i = 0; i < 4; i++) output += table[array4[i]];
                    i = 0;
                }
            }
            if (i) {
                for (int j = i; j < 3; j++) array3[j] = '\0';
                array4[0] = (array3[0] & 0xfc) >> 2;
                array4[1] = ((array3[0] & 0x03) << 4) + ((array3[1] & 0xf0) >> 4);
                array4[2] = ((array3[1] & 0x0f) << 2) + ((array3[2] & 0xc0) >> 6);
                for (int j = 0; j < i + 1; j++) output += table[array4[j]];
                while (i++ < 3) output += '=';
            }
            return Value::makeString(output);
        }},
        {"base64Decode", [](std::vector<ValuePtr> args) -> ValuePtr {
            static const std::string chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            std::string input = args[0]->toString();
            std::string output;
            int i = 0;
            unsigned char array4[4], array3[3];
            
            for (char c : input) {
                if (c == '=') break;
                size_t pos = chars.find(c);
                if (pos == std::string::npos) continue;
                array4[i++] = (unsigned char)pos;
                if (i == 4) {
                    array3[0] = (array4[0] << 2) + ((array4[1] & 0x30) >> 4);
                    array3[1] = ((array4[1] & 0xf) << 4) + ((array4[2] & 0x3c) >> 2);
                    array3[2] = ((array4[2] & 0x3) << 6) + array4[3];
                    for (i = 0; i < 3; i++) output += (char)array3[i];
                    i = 0;
                }
            }
            if (i) {
                for (int j = i; j < 4; j++) array4[j] = 0;
                array3[0] = (array4[0] << 2) + ((array4[1] & 0x30) >> 4);
                array3[1] = ((array4[1] & 0xf) << 4) + ((array4[2] & 0x3c) >> 2);
                for (int j = 0; j < i - 1; j++) output += (char)array3[j];
            }
            return Value::makeString(output);
        }},
        {"urlEncode", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string input = args[0]->toString();
            std::ostringstream encoded;
            for (char c : input) {
                if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
                    encoded << c;
                } else {
                    encoded << '%' << std::uppercase << std::hex << std::setw(2) << std::setfill('0') << (int)(unsigned char)c;
                }
            }
            return Value::makeString(encoded.str());
        }},
        {"urlDecode", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string input = args[0]->toString();
            std::string output;
            for (size_t i = 0; i < input.size(); i++) {
                if (input[i] == '%' && i + 2 < input.size()) {
                    int val;
                    std::istringstream iss(input.substr(i + 1, 2));
                    iss >> std::hex >> val;
                    output += (char)val;
                    i += 2;
                } else if (input[i] == '+') {
                    output += ' ';
                } else {
                    output += input[i];
                }
            }
            return Value::makeString(output);
        }},
        {"hexEncode", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string input = args[0]->toString();
            std::ostringstream ss;
            for (unsigned char c : input) {
                ss << std::hex << std::setw(2) << std::setfill('0') << (int)c;
            }
            return Value::makeString(ss.str());
        }},
        {"hexDecode", [](std::vector<ValuePtr> args) -> ValuePtr {
            std::string input = args[0]->toString();
            std::string output;
            for (size_t i = 0; i + 1 < input.size(); i += 2) {
                int val;
                std::istringstream iss(input.substr(i, 2));
                iss >> std::hex >> val;
                output += (char)val;
            }
            return Value::makeString(output);
        }},
    });
}

// ==================== Async Utilities ====================
void Builtins::registerAsync(std::shared_ptr<Environment> env, Runtime* rt) {
    defineFunc(env, "setTimeout", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        // Simplified async timer
        if (args.size() < 2) return Value::makeNull();
        int delay = (int)args[1]->toInt();
        auto func = args[0];
        rt->instances().createInstance("timer_" + std::to_string(delay), [func, delay, rt]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(delay));
            if (func->type == ValueType::NATIVE_FUNCTION) {
                func->nativeFunc({});
            }
        });
        return Value::makeNone();
    });

    defineFunc(env, "setInterval", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeNull();
        int interval = (int)args[1]->toInt();
        auto func = args[0];
        rt->instances().createInstance("interval_" + std::to_string(interval), [func, interval]() {
            while (true) {
                std::this_thread::sleep_for(std::chrono::milliseconds(interval));
                if (func->type == ValueType::NATIVE_FUNCTION) {
                    func->nativeFunc({});
                }
            }
        });
        return Value::makeNone();
    });
}

// ==================== Module System ====================
void Builtins::registerModuleSystem(std::shared_ptr<Environment> env, Runtime* rt) {
    // createModule() - Create a new empty module object for exporting
    defineFunc(env, "createModule", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto mod = Value::makeObject();
        if (!args.empty()) {
            mod->objectValue["name"] = Value::makeString(args[0]->toString());
        }
        mod->objectValue["version"] = Value::makeString("1.0.0");
        return mod;
    });

    // require(path) - Load a .vs file as a module and return its exports
    defineFunc(env, "require", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) throw std::runtime_error("require(path) needs a file path");
        std::string path = args[0]->toString();
        
        // Resolve relative to current script
        std::string scriptPath = rt->getSetting("__scriptPath__");
        if (!scriptPath.empty() && !std::filesystem::path(path).is_absolute()) {
            auto dir = std::filesystem::absolute(std::filesystem::path(scriptPath)).parent_path();
            auto resolved = dir / path;
            // Try with .vs extension
            if (!std::filesystem::exists(resolved) && !resolved.has_extension()) {
                resolved = dir / (path + ".vs");
            }
            if (std::filesystem::exists(resolved)) {
                path = resolved.string();
            }
        }
        
        // Check file extension
        if (!std::filesystem::exists(path)) {
            std::string tryVs = path + ".vs";
            if (std::filesystem::exists(tryVs)) {
                path = tryVs;
            } else {
                // Try loading as a native module for bare names (e.g., require("compiler"))
                std::string origName = args[0]->toString();
                if (origName.find('/') == std::string::npos && 
                    origName.find('\\') == std::string::npos &&
                    origName.find('.') == std::string::npos) {
                    auto nativeMod = rt->modules().loadNativeModule(origName, rt->globalEnv());
                    if (nativeMod) return nativeMod;
                }
                throw std::runtime_error("Module not found: " + path);
            }
        }
        
        // Read and execute file
        std::ifstream file(path);
        if (!file.is_open()) throw std::runtime_error("Cannot open module: " + path);
        std::string source((std::istreambuf_iterator<char>(file)),
                            std::istreambuf_iterator<char>());
        file.close();
        
        auto moduleEnv = rt->globalEnv()->createChild();
        auto moduleExports = Value::makeObject();
        auto moduleObj = Value::makeObject();
        moduleObj->objectValue["exports"] = moduleExports;
        moduleEnv->define("exports", moduleExports);
        moduleEnv->define("module", moduleObj);
        
        Lexer modLexer(source, path);
        // Check for CommentMode in settings
        auto cmPos = source.find("commentMode=");
        if (cmPos == std::string::npos) cmPos = source.find("commentMode:");
        if (cmPos != std::string::npos) {
            size_t valStart = cmPos + 12;
            if (source[cmPos + 11] == ':') valStart = cmPos + 12;
            while (valStart < source.size() && source[valStart] == ' ') valStart++;
            size_t valEnd = source.find_first_of(",> \t\n\r", valStart);
            if (valEnd == std::string::npos) valEnd = source.size();
            modLexer.setCommentMode(source.substr(valStart, valEnd - valStart));
        }
        
        auto tokens = modLexer.tokenize();
        Parser modParser(tokens, path);
        auto ast = modParser.parse();
        
        // Save and set __scriptPath__ so nested require() resolves relative to this module
        std::string savedScriptPath = rt->getSetting("__scriptPath__");
        rt->setSetting("__scriptPath__", path);
        rt->eval(ast, moduleEnv);
        rt->setSetting("__scriptPath__", savedScriptPath);
        
        // Return module.exports (allows module.exports = value pattern)
        auto finalModule = moduleEnv->get("module");
        if (finalModule && finalModule->type == ValueType::OBJECT) {
            auto exp = finalModule->objectValue.find("exports");
            if (exp != finalModule->objectValue.end()) {
                return exp->second;
            }
        }
        // Fallback to exports object
        auto exp = moduleEnv->get("exports");
        return exp ? exp : moduleExports;
    });

    // defineExport(exports, name, value) - Helper to add exports
    defineFunc(env, "defineExport", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 3) throw std::runtime_error("defineExport(exports, name, value) requires 3 arguments");
        auto exports = args[0];
        if (exports->type != ValueType::OBJECT) throw std::runtime_error("First argument must be an object");
        exports->objectValue[args[1]->toString()] = args[2];
        return exports;
    });

    // structuredClone(value) - Deep copy a value
    defineFunc(env, "structuredClone", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        auto val = args[0];
        if (val->type == ValueType::OBJECT || val->type == ValueType::HASHMAP) {
            auto copy = Value::makeObject();
            for (auto& [k, v] : val->objectValue) {
                copy->objectValue[k] = v; // shallow copy of children
            }
            return copy;
        }
        if (val->type == ValueType::ARRAY) {
            auto copy = Value::makeArray();
            for (auto& item : val->arrayValue) {
                copy->arrayValue.push_back(item);
            }
            return copy;
        }
        return val; // Primitives are immutable
    });

    // keys(object) - Get all keys of an object
    defineFunc(env, "keys", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeArray();
        auto& obj = args[0];
        auto arr = Value::makeArray();
        if (obj->type == ValueType::OBJECT || obj->type == ValueType::HASHMAP) {
            for (auto& [k, v] : obj->objectValue) {
                arr->arrayValue.push_back(Value::makeString(k));
            }
        }
        return arr;
    });

    // values(object) - Get all values of an object
    defineFunc(env, "values", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeArray();
        auto& obj = args[0];
        auto arr = Value::makeArray();
        if (obj->type == ValueType::OBJECT || obj->type == ValueType::HASHMAP) {
            for (auto& [k, v] : obj->objectValue) {
                arr->arrayValue.push_back(v);
            }
        }
        return arr;
    });

    // entries(object) - Get all key-value pairs as arrays
    defineFunc(env, "entries", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeArray();
        auto& obj = args[0];
        auto arr = Value::makeArray();
        if (obj->type == ValueType::OBJECT || obj->type == ValueType::HASHMAP) {
            for (auto& [k, v] : obj->objectValue) {
                auto pair = Value::makeArray();
                pair->arrayValue.push_back(Value::makeString(k));
                pair->arrayValue.push_back(v);
                arr->arrayValue.push_back(pair);
            }
        }
        return arr;
    });

    // assign(target, source) - Copy properties from source to target (like Object.assign)
    defineFunc(env, "assign", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("assign(target, source) requires 2 arguments");
        auto target = args[0];
        for (size_t i = 1; i < args.size(); i++) {
            auto source = args[i];
            if (source->type == ValueType::OBJECT || source->type == ValueType::HASHMAP) {
                for (auto& [k, v] : source->objectValue) {
                    target->objectValue[k] = v;
                }
            }
        }
        return target;
    });

    // freeze(object) - Make object properties read-only (returns a const copy)
    defineFunc(env, "freeze", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        // In Versscript we can't truly freeze, but we return a copy
        auto obj = args[0];
        auto frozen = Value::makeObject();
        if (obj->type == ValueType::OBJECT || obj->type == ValueType::HASHMAP) {
            for (auto& [k, v] : obj->objectValue) {
                frozen->objectValue[k] = v;
            }
        }
        return frozen;
    });

    // hasProperty(object, key) - Check if object has a property
    defineFunc(env, "hasProperty", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        auto& obj = args[0];
        std::string key = args[1]->toString();
        if (obj->type == ValueType::OBJECT || obj->type == ValueType::HASHMAP) {
            return Value::makeBool(obj->objectValue.count(key) > 0);
        }
        if (obj->type == ValueType::INSTANCE) {
            return Value::makeBool(obj->properties.count(key) > 0);
        }
        return Value::makeBool(false);
    });

    // deleteProperty(object, key) - Remove a property from an object
    defineFunc(env, "deleteProperty", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) return Value::makeBool(false);
        auto& obj = args[0];
        std::string key = args[1]->toString();
        if (obj->type == ValueType::OBJECT || obj->type == ValueType::HASHMAP) {
            return Value::makeBool(obj->objectValue.erase(key) > 0);
        }
        return Value::makeBool(false);
    });

    // mixin(target, ...sources) - Mix properties from multiple objects into target
    defineFunc(env, "mixin", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeObject();
        auto target = args[0];
        for (size_t i = 1; i < args.size(); i++) {
            if (args[i]->type == ValueType::OBJECT || args[i]->type == ValueType::HASHMAP) {
                for (auto& [k, v] : args[i]->objectValue) {
                    target->objectValue[k] = v;
                }
            }
        }
        return target;
    });

    // pipe(value, ...functions) - Pipe value through functions: pipe(x, f1, f2) = f2(f1(x))
    defineFunc(env, "pipe", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        auto val = args[0];
        for (size_t i = 1; i < args.size(); i++) {
            val = rt->callFunction(args[i], {val}, rt->globalEnv());
        }
        return val;
    });

    // compose(...functions) - Compose functions: compose(f1, f2) returns func(x) { f1(f2(x)) }
    defineFunc(env, "compose", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        auto fns = args;
        return Value::makeNativeFunction("composed", [fns, rt](std::vector<ValuePtr> callArgs) -> ValuePtr {
            auto val = callArgs.empty() ? Value::makeNull() : callArgs[0];
            for (int i = (int)fns.size() - 1; i >= 0; i--) {
                val = rt->callFunction(fns[i], {val}, rt->globalEnv());
            }
            return val;
        });
    });
}

// ==================== Utility Functions (50 new builtins) ====================
void Builtins::registerUtility(std::shared_ptr<Environment> env, Runtime* rt) {
    // 1. range(start, end, step?) — create array of numbers
    defineFunc(env, "range", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeArray();
        int start = 0, end = 0, step = 1;
        if (args.size() == 1) { end = args[0]->toInt(); }
        else { start = args[0]->toInt(); end = args[1]->toInt(); }
        if (args.size() >= 3) step = args[2]->toInt();
        if (step == 0) throw std::runtime_error("range: step cannot be 0");
        auto arr = Value::makeArray();
        if (step > 0) { for (int i = start; i < end; i += step) arr->arrayValue.push_back(Value::makeInt(i)); }
        else { for (int i = start; i > end; i += step) arr->arrayValue.push_back(Value::makeInt(i)); }
        return arr;
    });

    // 2. zip(arr1, arr2) — merge two arrays into array of pairs
    defineFunc(env, "zip", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("zip(arr1, arr2)");
        auto& a = args[0]->arrayValue;
        auto& b = args[1]->arrayValue;
        auto result = Value::makeArray();
        size_t len = std::min(a.size(), b.size());
        for (size_t i = 0; i < len; i++) {
            auto pair = Value::makeArray();
            pair->arrayValue.push_back(a[i]);
            pair->arrayValue.push_back(b[i]);
            result->arrayValue.push_back(pair);
        }
        return result;
    });

    // 3. enumerate(arr) — array of [index, value] pairs
    defineFunc(env, "enumerate", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) throw std::runtime_error("enumerate(arr)");
        auto result = Value::makeArray();
        for (size_t i = 0; i < args[0]->arrayValue.size(); i++) {
            auto pair = Value::makeArray();
            pair->arrayValue.push_back(Value::makeInt((int)i));
            pair->arrayValue.push_back(args[0]->arrayValue[i]);
            result->arrayValue.push_back(pair);
        }
        return result;
    });

    // 4. map(arr, fn) — transform array elements
    defineFunc(env, "map", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("map(arr, fn)");
        auto result = Value::makeArray();
        for (size_t i = 0; i < args[0]->arrayValue.size(); i++) {
            result->arrayValue.push_back(rt->callFunction(args[1], {args[0]->arrayValue[i], Value::makeInt((int)i)}, rt->globalEnv()));
        }
        return result;
    });

    // 5. filter(arr, fn) — keep elements where fn returns true
    defineFunc(env, "filter", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("filter(arr, fn)");
        auto result = Value::makeArray();
        for (auto& item : args[0]->arrayValue) {
            auto res = rt->callFunction(args[1], {item}, rt->globalEnv());
            if (res->toBool()) result->arrayValue.push_back(item);
        }
        return result;
    });

    // 6. reduce(arr, fn, initial?) — reduce array to single value
    defineFunc(env, "reduce", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("reduce(arr, fn [, initial])");
        auto& arr = args[0]->arrayValue;
        size_t start = 0;
        ValuePtr acc;
        if (args.size() >= 3) { acc = args[2]; }
        else { if (arr.empty()) throw std::runtime_error("reduce: empty array with no initial"); acc = arr[0]; start = 1; }
        for (size_t i = start; i < arr.size(); i++) {
            acc = rt->callFunction(args[1], {acc, arr[i], Value::makeInt((int)i)}, rt->globalEnv());
        }
        return acc;
    });

    // 7. any(arr, fn?) — true if any element is truthy or satisfies fn
    defineFunc(env, "any", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(false);
        for (auto& item : args[0]->arrayValue) {
            if (args.size() >= 2) { if (rt->callFunction(args[1], {item}, rt->globalEnv())->toBool()) return Value::makeBool(true); }
            else { if (item->toBool()) return Value::makeBool(true); }
        }
        return Value::makeBool(false);
    });

    // 8. all(arr, fn?) — true if all elements are truthy or satisfy fn
    defineFunc(env, "all", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(true);
        for (auto& item : args[0]->arrayValue) {
            if (args.size() >= 2) { if (!rt->callFunction(args[1], {item}, rt->globalEnv())->toBool()) return Value::makeBool(false); }
            else { if (!item->toBool()) return Value::makeBool(false); }
        }
        return Value::makeBool(true);
    });

    // 9. none(arr, fn?) — true if no elements are truthy or satisfy fn
    defineFunc(env, "none", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(true);
        for (auto& item : args[0]->arrayValue) {
            if (args.size() >= 2) { if (rt->callFunction(args[1], {item}, rt->globalEnv())->toBool()) return Value::makeBool(false); }
            else { if (item->toBool()) return Value::makeBool(false); }
        }
        return Value::makeBool(true);
    });

    // 10. count(arr, fn?) — count elements matching predicate or total if no fn
    defineFunc(env, "count", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeInt(0);
        if (args.size() < 2) return Value::makeInt((int)args[0]->arrayValue.size());
        int c = 0;
        for (auto& item : args[0]->arrayValue) {
            if (rt->callFunction(args[1], {item}, rt->globalEnv())->toBool()) c++;
        }
        return Value::makeInt(c);
    });

    // 11. sum(arr) — sum of all elements
    defineFunc(env, "sum", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeInt(0);
        double total = 0;
        bool isInt = true;
        for (auto& item : args[0]->arrayValue) {
            total += item->toNumber();
            if (item->type == ValueType::FLOAT) isInt = false;
        }
        return isInt ? Value::makeInt((int64_t)total) : Value::makeFloat(total);
    });

    // 12. product(arr) — product of all elements
    defineFunc(env, "product", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeInt(1);
        double total = 1;
        for (auto& item : args[0]->arrayValue) total *= item->toNumber();
        return Value::makeFloat(total);
    });

    // 13. flat(arr, depth?) — flatten nested arrays
    std::function<void(ValuePtr, int, std::vector<ValuePtr>&)> flattenArr;
    flattenArr = [&flattenArr](ValuePtr arr, int depth, std::vector<ValuePtr>& out) {
        for (auto& item : arr->arrayValue) {
            if (item->type == ValueType::ARRAY && depth > 0) flattenArr(item, depth - 1, out);
            else out.push_back(item);
        }
    };
    defineFunc(env, "flat", [flattenArr](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeArray();
        int depth = args.size() >= 2 ? args[1]->toInt() : 1;
        auto result = Value::makeArray();
        flattenArr(args[0], depth, result->arrayValue);
        return result;
    });

    // 14. chunk(arr, size) — split array into chunks
    defineFunc(env, "chunk", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("chunk(arr, size)");
        int size = args[1]->toInt();
        if (size <= 0) throw std::runtime_error("chunk: size must be > 0");
        auto result = Value::makeArray();
        auto& arr = args[0]->arrayValue;
        for (size_t i = 0; i < arr.size(); i += size) {
            auto ch = Value::makeArray();
            for (size_t j = i; j < arr.size() && j < i + size; j++) ch->arrayValue.push_back(arr[j]);
            result->arrayValue.push_back(ch);
        }
        return result;
    });

    // 15. groupBy(arr, fn) — group array elements by key function
    defineFunc(env, "groupBy", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("groupBy(arr, fn)");
        auto result = Value::makeObject();
        for (auto& item : args[0]->arrayValue) {
            std::string key = rt->callFunction(args[1], {item}, rt->globalEnv())->toString();
            if (result->objectValue.find(key) == result->objectValue.end()) result->objectValue[key] = Value::makeArray();
            result->objectValue[key]->arrayValue.push_back(item);
        }
        return result;
    });

    // 16. partition(arr, fn) — split into [matches, non-matches]
    defineFunc(env, "partition", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("partition(arr, fn)");
        auto yes = Value::makeArray(), no = Value::makeArray();
        for (auto& item : args[0]->arrayValue) {
            if (rt->callFunction(args[1], {item}, rt->globalEnv())->toBool()) yes->arrayValue.push_back(item);
            else no->arrayValue.push_back(item);
        }
        auto result = Value::makeArray();
        result->arrayValue.push_back(yes);
        result->arrayValue.push_back(no);
        return result;
    });

    // 17. take(arr, n) — take first n elements
    defineFunc(env, "take", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("take(arr, n)");
        int n = args[1]->toInt();
        auto result = Value::makeArray();
        for (int i = 0; i < n && i < (int)args[0]->arrayValue.size(); i++) result->arrayValue.push_back(args[0]->arrayValue[i]);
        return result;
    });

    // 18. drop(arr, n) — drop first n elements
    defineFunc(env, "drop", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("drop(arr, n)");
        int n = args[1]->toInt();
        auto result = Value::makeArray();
        for (int i = n; i < (int)args[0]->arrayValue.size(); i++) result->arrayValue.push_back(args[0]->arrayValue[i]);
        return result;
    });

    // 19. find(arr, fn) — find first matching element
    defineFunc(env, "find", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("find(arr, fn)");
        for (auto& item : args[0]->arrayValue) {
            if (rt->callFunction(args[1], {item}, rt->globalEnv())->toBool()) return item;
        }
        return Value::makeNull();
    });

    // 20. findIndex(arr, fn) — find index of first match
    defineFunc(env, "findIndex", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("findIndex(arr, fn)");
        for (size_t i = 0; i < args[0]->arrayValue.size(); i++) {
            if (rt->callFunction(args[1], {args[0]->arrayValue[i]}, rt->globalEnv())->toBool()) return Value::makeInt((int)i);
        }
        return Value::makeInt(-1);
    });

    // 21. first(arr) — get first element
    defineFunc(env, "first", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->arrayValue.empty()) return Value::makeNull();
        return args[0]->arrayValue.front();
    });

    // 22. last(arr) — get last element
    defineFunc(env, "last", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty() || args[0]->arrayValue.empty()) return Value::makeNull();
        return args[0]->arrayValue.back();
    });

    // 23. compact(arr) — remove null/none/false values
    defineFunc(env, "compact", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeArray();
        auto result = Value::makeArray();
        for (auto& item : args[0]->arrayValue) {
            if (item && item->type != ValueType::NONE && item->type != ValueType::NULL_VALUE && item->toBool()) {
                result->arrayValue.push_back(item);
            }
        }
        return result;
    });

    // 24. unique(arr) — remove duplicates
    defineFunc(env, "unique", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeArray();
        auto result = Value::makeArray();
        std::unordered_set<std::string> seen;
        for (auto& item : args[0]->arrayValue) {
            std::string key = item->toString();
            if (seen.insert(key).second) result->arrayValue.push_back(item);
        }
        return result;
    });

    // 25. intersection(arr1, arr2) — common elements
    defineFunc(env, "intersection", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("intersection(arr1, arr2)");
        std::unordered_set<std::string> set2;
        for (auto& item : args[1]->arrayValue) set2.insert(item->toString());
        auto result = Value::makeArray();
        for (auto& item : args[0]->arrayValue) {
            if (set2.count(item->toString())) result->arrayValue.push_back(item);
        }
        return result;
    });

    // 26. difference(arr1, arr2) — elements in arr1 but not arr2
    defineFunc(env, "difference", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("difference(arr1, arr2)");
        std::unordered_set<std::string> set2;
        for (auto& item : args[1]->arrayValue) set2.insert(item->toString());
        auto result = Value::makeArray();
        for (auto& item : args[0]->arrayValue) {
            if (!set2.count(item->toString())) result->arrayValue.push_back(item);
        }
        return result;
    });

    // 27. sortBy(arr, fn) — sort by comparison function
    defineFunc(env, "sortBy", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("sortBy(arr, fn)");
        auto result = Value::makeArray();
        result->arrayValue = args[0]->arrayValue;
        std::sort(result->arrayValue.begin(), result->arrayValue.end(),
            [&](ValuePtr a, ValuePtr b) {
                return rt->callFunction(args[1], {a, b}, rt->globalEnv())->toNumber() < 0;
            });
        return result;
    });

    // 28. reversed(arr) — reverse copy of array
    defineFunc(env, "reversed", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeArray();
        auto result = Value::makeArray();
        result->arrayValue = args[0]->arrayValue;
        std::reverse(result->arrayValue.begin(), result->arrayValue.end());
        return result;
    });

    // 29. pluck(arrOfObjects, key) — extract key from each object
    defineFunc(env, "pluck", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("pluck(arr, key)");
        std::string key = args[1]->toString();
        auto result = Value::makeArray();
        for (auto& item : args[0]->arrayValue) {
            if (item->type == ValueType::OBJECT && item->objectValue.count(key)) result->arrayValue.push_back(item->objectValue[key]);
            else result->arrayValue.push_back(Value::makeNull());
        }
        return result;
    });

    // 30. pick(obj, ...keys) — create object with only specified keys
    defineFunc(env, "pick", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeObject();
        auto result = Value::makeObject();
        for (size_t i = 1; i < args.size(); i++) {
            std::string key = args[i]->toString();
            if (args[0]->objectValue.count(key)) result->objectValue[key] = args[0]->objectValue[key];
        }
        return result;
    });

    // 31. omit(obj, ...keys) — create object without specified keys
    defineFunc(env, "omit", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeObject();
        std::unordered_set<std::string> exclude;
        for (size_t i = 1; i < args.size(); i++) exclude.insert(args[i]->toString());
        auto result = Value::makeObject();
        for (auto& [k, v] : args[0]->objectValue) {
            if (!exclude.count(k)) result->objectValue[k] = v;
        }
        return result;
    });

    // 32. defaults(obj, defaults) — fill missing keys from defaults
    defineFunc(env, "defaults", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("defaults(obj, defaults)");
        auto result = Value::makeObject();
        result->objectValue = args[0]->objectValue;
        for (auto& [k, v] : args[1]->objectValue) {
            if (!result->objectValue.count(k)) result->objectValue[k] = v;
        }
        return result;
    });

    // 33. merge(...objects) — merge multiple objects
    defineFunc(env, "merge", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto result = Value::makeObject();
        for (auto& arg : args) {
            if (arg->type == ValueType::OBJECT) {
                for (auto& [k, v] : arg->objectValue) result->objectValue[k] = v;
            }
        }
        return result;
    });

    // 34. deepClone(val) — deep copy a value
    std::function<ValuePtr(ValuePtr)> deepCloneFn;
    deepCloneFn = [&deepCloneFn](ValuePtr val) -> ValuePtr {
        if (!val) return Value::makeNull();
        if (val->type == ValueType::ARRAY) {
            auto result = Value::makeArray();
            for (auto& item : val->arrayValue) result->arrayValue.push_back(deepCloneFn(item));
            return result;
        }
        if (val->type == ValueType::OBJECT) {
            auto result = Value::makeObject();
            for (auto& [k, v] : val->objectValue) result->objectValue[k] = deepCloneFn(v);
            return result;
        }
        if (val->type == ValueType::HASHMAP) {
            auto result = std::make_shared<Value>();
            result->type = ValueType::HASHMAP;
            for (auto& [k, v] : val->objectValue) result->objectValue[k] = deepCloneFn(v);
            return result;
        }
        return val; // primitives are immutable
    };
    defineFunc(env, "deepClone", [deepCloneFn](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        return deepCloneFn(args[0]);
    });

    // 35. freeze(obj) — make object immutable (shallow: mark as frozen)
    defineFunc(env, "freeze", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        args[0]->frozen = true;
        return args[0];
    });

    // 36. isFrozen(obj)
    defineFunc(env, "isFrozen", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeBool(false);
        return Value::makeBool(args[0]->frozen);
    });

    // 37. memoize(fn) — cache results
    defineFunc(env, "memoize", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) throw std::runtime_error("memoize(fn)");
        auto fn = args[0];
        auto cache = std::make_shared<std::unordered_map<std::string, ValuePtr>>();
        return Value::makeNativeFunction("memoized", [fn, cache, rt](std::vector<ValuePtr> callArgs) -> ValuePtr {
            std::string key;
            for (auto& a : callArgs) key += a->toString() + ",";
            auto it = cache->find(key);
            if (it != cache->end()) return it->second;
            auto result = rt->callFunction(fn, callArgs, rt->globalEnv());
            (*cache)[key] = result;
            return result;
        });
    });

    // 38. once(fn) — call fn only once, return cached result after
    defineFunc(env, "once", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) throw std::runtime_error("once(fn)");
        auto fn = args[0];
        auto called = std::make_shared<bool>(false);
        auto result = std::make_shared<ValuePtr>(Value::makeNull());
        return Value::makeNativeFunction("once", [fn, called, result, rt](std::vector<ValuePtr> callArgs) -> ValuePtr {
            if (!*called) { *result = rt->callFunction(fn, callArgs, rt->globalEnv()); *called = true; }
            return *result;
        });
    });

    // 39. curry(fn, arity) — curry a function
    defineFunc(env, "curry", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("curry(fn, arity)");
        auto fn = args[0];
        int arity = args[1]->toInt();
        auto collected = std::make_shared<std::vector<ValuePtr>>();
        std::function<ValuePtr(std::vector<ValuePtr>)> curried;
        curried = [fn, arity, collected, rt, &curried](std::vector<ValuePtr> callArgs) -> ValuePtr {
            auto newCollected = std::make_shared<std::vector<ValuePtr>>(*collected);
            for (auto& a : callArgs) newCollected->push_back(a);
            if ((int)newCollected->size() >= arity) return rt->callFunction(fn, *newCollected, rt->globalEnv());
            auto nc = newCollected;
            return Value::makeNativeFunction("curried", [fn, arity, nc, rt](std::vector<ValuePtr> moreArgs) -> ValuePtr {
                auto all = *nc;
                for (auto& a : moreArgs) all.push_back(a);
                if ((int)all.size() >= arity) return rt->callFunction(fn, all, rt->globalEnv());
                auto nc2 = std::make_shared<std::vector<ValuePtr>>(all);
                return Value::makeNativeFunction("curried", [fn, arity, nc2, rt](std::vector<ValuePtr> moreArgs2) -> ValuePtr {
                    auto all2 = *nc2;
                    for (auto& a : moreArgs2) all2.push_back(a);
                    return rt->callFunction(fn, all2, rt->globalEnv());
                });
            });
        };
        return Value::makeNativeFunction("curried", curried);
    });

    // 40. partial(fn, ...args) — partially apply arguments
    defineFunc(env, "partial", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) throw std::runtime_error("partial(fn, ...args)");
        auto fn = args[0];
        std::vector<ValuePtr> bound(args.begin() + 1, args.end());
        return Value::makeNativeFunction("partial", [fn, bound, rt](std::vector<ValuePtr> callArgs) -> ValuePtr {
            std::vector<ValuePtr> all = bound;
            for (auto& a : callArgs) all.push_back(a);
            return rt->callFunction(fn, all, rt->globalEnv());
        });
    });

    // 41. tap(val, fn) — call fn(val) then return val (for chaining)
    defineFunc(env, "tap", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("tap(val, fn)");
        rt->callFunction(args[1], {args[0]}, rt->globalEnv());
        return args[0];
    });

    // 42. identity(val) — returns the value unchanged
    defineFunc(env, "identity", [](std::vector<ValuePtr> args) -> ValuePtr {
        return args.empty() ? Value::makeNull() : args[0];
    });

    // 43. constant(val) — returns fn that always returns val
    defineFunc(env, "constant", [](std::vector<ValuePtr> args) -> ValuePtr {
        auto val = args.empty() ? Value::makeNull() : args[0];
        return Value::makeNativeFunction("constant", [val](std::vector<ValuePtr>) -> ValuePtr { return val; });
    });

    // 44. noop() — does nothing, returns null
    defineFunc(env, "noop", [](std::vector<ValuePtr>) -> ValuePtr { return Value::makeNull(); });

    // 45. times(n, fn) — call fn n times, return results array
    defineFunc(env, "times", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("times(n, fn)");
        int n = args[0]->toInt();
        auto result = Value::makeArray();
        for (int i = 0; i < n; i++) {
            result->arrayValue.push_back(rt->callFunction(args[1], {Value::makeInt(i)}, rt->globalEnv()));
        }
        return result;
    });

    // 46. attempt(fn) — try calling fn, return {value, error}
    defineFunc(env, "attempt", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) throw std::runtime_error("attempt(fn)");
        auto result = Value::makeObject();
        try {
            result->objectValue["value"] = rt->callFunction(args[0], {}, rt->globalEnv());
            result->objectValue["error"] = Value::makeNull();
        } catch (const std::exception& e) {
            result->objectValue["value"] = Value::makeNull();
            result->objectValue["error"] = Value::makeString(e.what());
        }
        return result;
    });

    // 47. pipe(val, ...fns) — pipe value through functions
    defineFunc(env, "pipe", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.empty()) return Value::makeNull();
        auto val = args[0];
        for (size_t i = 1; i < args.size(); i++) {
            val = rt->callFunction(args[i], {val}, rt->globalEnv());
        }
        return val;
    });

    // 48. clamp(val, min, max) — clamp number between bounds
    defineFunc(env, "clamp", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 3) throw std::runtime_error("clamp(val, min, max)");
        double val = args[0]->toNumber();
        double lo = args[1]->toNumber();
        double hi = args[2]->toNumber();
        if (val < lo) val = lo;
        if (val > hi) val = hi;
        return Value::makeFloat(val);
    });

    // 49. lerp(a, b, t) — linear interpolation
    defineFunc(env, "lerp", [](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 3) throw std::runtime_error("lerp(a, b, t)");
        double a = args[0]->toNumber(), b = args[1]->toNumber(), t = args[2]->toNumber();
        return Value::makeFloat(a + (b - a) * t);
    });

    // 50. debounce(fn, delayMs) — returns debounced function
    defineFunc(env, "debounce", [rt](std::vector<ValuePtr> args) -> ValuePtr {
        if (args.size() < 2) throw std::runtime_error("debounce(fn, delayMs)");
        auto fn = args[0];
        int delayMs = args[1]->toInt();
        auto lastCall = std::make_shared<std::chrono::steady_clock::time_point>(std::chrono::steady_clock::now() - std::chrono::hours(1));
        return Value::makeNativeFunction("debounced", [fn, delayMs, lastCall, rt](std::vector<ValuePtr> callArgs) -> ValuePtr {
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - *lastCall).count();
            if (elapsed >= delayMs) {
                *lastCall = now;
                return rt->callFunction(fn, callArgs, rt->globalEnv());
            }
            return Value::makeNull();
        });
    });
}

} // namespace versscript
