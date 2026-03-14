// @versscript:utils - Utility Functions Module
// Written entirely in Versscript - no C++ needed!

<settings: commentMode=javascript>

// ===== String Utilities =====

exports.capitalize = func(str) {
    if (str.length() == 0) { return str }
    return str.substr(0, 1).upper() + str.substr(1)
}

exports.words = func(str) {
    return str.split(" ")
}

exports.titleCase = func(str) {
    var parts = str.split(" ")
    var result = []
    foreach (word in parts) {
        result.push(word.substr(0, 1).upper() + word.substr(1).lower())
    }
    return result.join(" ")
}

exports.repeat = func(str, n) {
    var result = ""
    for (var i = 0; i < n; i++) {
        result = result + str
    }
    return result
}

exports.pad = func(str, length, char) {
    if (char == null) { char = " " }
    while (str.length() < length) {
        str = char + str
    }
    return str
}

exports.padEnd = func(str, length, char) {
    if (char == null) { char = " " }
    while (str.length() < length) {
        str = str + char
    }
    return str
}

// ===== Array Utilities =====

exports.range = func(start, end, step) {
    if (step == null) { step = 1 }
    var result = []
    for (var i = start; i < end; i = i + step) {
        result.push(i)
    }
    return result
}

exports.chunk = func(arr, size) {
    var result = []
    for (var i = 0; i < arr.length(); i = i + size) {
        var chunk = []
        for (var j = i; j < i + size && j < arr.length(); j++) {
            chunk.push(arr[j])
        }
        result.push(chunk)
    }
    return result
}

exports.flatten = func(arr) {
    var result = []
    foreach (item in arr) {
        if (typeof(item) == "array") {
            var flat = exports.flatten(item)
            foreach (sub in flat) {
                result.push(sub)
            }
        } else {
            result.push(item)
        }
    }
    return result
}

exports.unique = func(arr) {
    var result = []
    var seen = {}
    foreach (item in arr) {
        var key = toString(item)
        if (!hasProperty(seen, key)) {
            seen[key] = true
            result.push(item)
        }
    }
    return result
}

exports.zip = func(a, b) {
    var result = []
    var len = a.length()
    if (b.length() < len) { len = b.length() }
    for (var i = 0; i < len; i++) {
        result.push([a[i], b[i]])
    }
    return result
}

// ===== Object Utilities =====

exports.pick = func(obj, keysList) {
    var result = {}
    foreach (k in keysList) {
        if (hasProperty(obj, k)) {
            result[k] = obj[k]
        }
    }
    return result
}

exports.omit = func(obj, keysList) {
    var result = {}
    var objKeys = keys(obj)
    foreach (k in objKeys) {
        var found = false
        foreach (omitKey in keysList) {
            if (k == omitKey) { found = true }
        }
        if (!found) {
            result[k] = obj[k]
        }
    }
    return result
}

// ===== Math Utilities =====

exports.clamp = func(val, min, max) {
    if (val < min) { return min }
    if (val > max) { return max }
    return val
}

exports.lerp = func(a, b, t) {
    return a + (b - a) * t
}

exports.isPrime = func(n) {
    if (n < 2) { return false }
    if (n < 4) { return true }
    if (n % 2 == 0) { return false }
    var i = 3
    while (i * i <= n) {
        if (n % i == 0) { return false }
        i = i + 2
    }
    return true
}

exports.version = "1.0.0"
exports.name = "utils"
