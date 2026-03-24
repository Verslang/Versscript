// ================================================================
// Language Converter Module — Main Entry Point
// Convert source code between programming languages
// Supports: Java, JavaScript, Python, C++, C#, TypeScript
// ================================================================

<settings: commentMode=javascript>

Permissions: file.read file.write

/// @module langconvert
/// Source code language converter for Versscript.
/// Performs structural pattern-based conversion between languages.
/// Not a full compiler — handles common patterns and syntax transformations.

// ============================================================
// Supported Languages
// ============================================================

var languages = ["java", "javascript", "python", "cpp", "csharp", "typescript"]

// ============================================================
// Utility Functions
// ============================================================

func detectLanguage(code) {
    // Check for Python patterns
    if (contains(code, "def ") && contains(code, ":") && !contains(code, "{")) {
        return "python"
    }
    // Check for Java patterns
    if (contains(code, "public class ") || contains(code, "public static void main")) {
        return "java"
    }
    // Check for C# patterns
    if (contains(code, "namespace ") && contains(code, "using System")) {
        return "csharp"
    }
    // Check for C++ patterns
    if (contains(code, "#include") || contains(code, "std::") || contains(code, "cout")) {
        return "cpp"
    }
    // Check for TypeScript patterns
    if (contains(code, ": string") || contains(code, ": number") || contains(code, "interface ")) {
        return "typescript"
    }
    return "javascript"
}

func detectByExtension(path) {
    var ext = toLower(path)
    if (endsWith(ext, ".java")) { return "java" }
    if (endsWith(ext, ".py")) { return "python" }
    if (endsWith(ext, ".cpp") || endsWith(ext, ".cc") || endsWith(ext, ".cxx") || endsWith(ext, ".h") || endsWith(ext, ".hpp")) { return "cpp" }
    if (endsWith(ext, ".cs")) { return "csharp" }
    if (endsWith(ext, ".ts") || endsWith(ext, ".tsx")) { return "typescript" }
    if (endsWith(ext, ".js") || endsWith(ext, ".jsx") || endsWith(ext, ".mjs")) { return "javascript" }
    return "unknown"
}

func getTargetExtension(lang) {
    if (lang == "java") { return ".java" }
    if (lang == "python") { return ".py" }
    if (lang == "cpp") { return ".cpp" }
    if (lang == "csharp") { return ".cs" }
    if (lang == "typescript") { return ".ts" }
    return ".js"
}

// ============================================================
// Line-level helpers
// ============================================================

func splitLines(code) {
    return split(code, "\n")
}

func joinLines(lines) {
    return join(lines, "\n")
}

func trimStr(s) {
    var result = s
    while (startsWith(result, " ") || startsWith(result, "\t")) {
        result = substring(result, 1)
    }
    while (endsWith(result, " ") || endsWith(result, "\t")) {
        result = substring(result, 0, length(result) - 1)
    }
    return result
}

func getIndent(line) {
    var indent = ""
    var i = 0
    while (i < length(line)) {
        var ch = substring(line, i, i + 1)
        if (ch == " " || ch == "\t") {
            indent = indent + ch
            i = i + 1
        } else {
            break
        }
    }
    return indent
}

func countChar(s, ch) {
    var count = 0
    var i = 0
    while (i < length(s)) {
        if (substring(s, i, i + 1) == ch) {
            count = count + 1
        }
        i = i + 1
    }
    return count
}

// ============================================================
// Type Mappings
// ============================================================

func javaTypeToJS(t) {
    if (t == "int" || t == "long" || t == "float" || t == "double" || t == "short" || t == "byte") { return "" }
    if (t == "Integer" || t == "Long" || t == "Float" || t == "Double" || t == "Short" || t == "Byte") { return "" }
    if (t == "String") { return "" }
    if (t == "boolean" || t == "Boolean") { return "" }
    if (t == "char" || t == "Character") { return "" }
    if (t == "void") { return "" }
    if (startsWith(t, "List<") || startsWith(t, "ArrayList<")) { return "" }
    if (startsWith(t, "Map<") || startsWith(t, "HashMap<")) { return "" }
    if (startsWith(t, "Set<") || startsWith(t, "HashSet<")) { return "" }
    return t
}

func jsTypeToPython(t) {
    if (t == "number") { return "int" }
    if (t == "string") { return "str" }
    if (t == "boolean") { return "bool" }
    if (t == "object") { return "dict" }
    if (t == "Array" || t == "array") { return "list" }
    return t
}

func javaTypeToPython(t) {
    if (t == "int" || t == "Integer") { return "int" }
    if (t == "long" || t == "Long") { return "int" }
    if (t == "float" || t == "Float" || t == "double" || t == "Double") { return "float" }
    if (t == "String") { return "str" }
    if (t == "boolean" || t == "Boolean") { return "bool" }
    if (t == "char") { return "str" }
    if (t == "void") { return "None" }
    if (startsWith(t, "List<") || startsWith(t, "ArrayList<")) { return "list" }
    if (startsWith(t, "Map<") || startsWith(t, "HashMap<")) { return "dict" }
    return t
}

func cppTypeToJS(t) {
    if (t == "int" || t == "long" || t == "float" || t == "double" || t == "unsigned" || t == "size_t") { return "" }
    if (t == "std::string" || t == "string") { return "" }
    if (t == "bool") { return "" }
    if (t == "void") { return "" }
    if (t == "char" || t == "char*" || t == "const char*") { return "" }
    if (startsWith(t, "std::vector")) { return "" }
    if (startsWith(t, "std::map") || startsWith(t, "std::unordered_map")) { return "" }
    return t
}

// ============================================================
// Java → JavaScript Converter
// ============================================================

func javaToJs(code) {
    var lines = splitLines(code)
    var result = []
    var inClass = false
    var className = ""

    foreach (line in lines) {
        var trimmed = trimStr(line)
        var indent = getIndent(line)

        // Skip package & import
        if (startsWith(trimmed, "package ")) { continue }
        if (startsWith(trimmed, "import ")) {
            // Convert to JS import if recognizable
            continue
        }

        // Class declaration
        if (contains(trimmed, "class ") && contains(trimmed, "{")) {
            className = regex.replace(trimmed, "^.*class\\s+(\\w+).*$", "$1")
            result.push(indent + "class " + className + " {")
            inClass = true
            continue
        }

        // Method declarations — strip access modifiers and return types
        if ((startsWith(trimmed, "public ") || startsWith(trimmed, "private ") || startsWith(trimmed, "protected ")) && contains(trimmed, "(") && !contains(trimmed, "class ") && !contains(trimmed, className + "(")) {
            // Remove access modifier
            var converted = regex.replace(trimmed, "^(public|private|protected)\\s+", "")
            // Remove static
            var isStatic = contains(converted, "static ")
            converted = regex.replace(converted, "^static\\s+", "")
            // Remove return type (first word before method name)
            converted = regex.replace(converted, "^\\w+\\s+(\\w+)", "$1")
            // Strip parameter types: "int a, String b" → "a, b"
            converted = regex.replace(converted, "(int|long|float|double|String\\[\\]|String|boolean|char|void|Object|Integer|Long|Float|Double|Boolean)\\s+(\\w+)", "$2")
            // Ensure trailing brace
            if (!endsWith(trimStr(converted), "{")) {
                converted = regex.replace(converted, "\\)\\s*$", ") {")
            }
            if (isStatic) {
                result.push(indent + "static " + converted)
            } else {
                result.push(indent + converted)
            }
            continue
        }

        // Constructor
        if (contains(trimmed, className + "(") && !contains(trimmed, "new ")) {
            var params = regex.replace(trimmed, "^.*" + className + "\\s*\\((.*)\\)\\s*\\{?", "$1")
            params = regex.replace(params, "\\w+\\s+(\\w+)", "$1")
            result.push(indent + "constructor(" + params + ") {")
            continue
        }

        // Variable declarations
        if (startsWith(trimmed, "int ") || startsWith(trimmed, "long ") || startsWith(trimmed, "float ") || startsWith(trimmed, "double ") || startsWith(trimmed, "String ") || startsWith(trimmed, "boolean ") || startsWith(trimmed, "char ") || startsWith(trimmed, "final ")) {
            var converted = regex.replace(trimmed, "^(final\\s+)?\\w+\\s+(\\w+)", "let $2")
            if (contains(trimmed, "final ")) {
                converted = regex.replace(converted, "^let ", "const ")
            }
            result.push(indent + converted)
            continue
        }

        // System.out.println → console.log
        if (contains(trimmed, "System.out.println")) {
            var converted = regex.replace(trimmed, "System\\.out\\.println", "console.log")
            result.push(indent + converted)
            continue
        }
        if (contains(trimmed, "System.out.print(")) {
            var converted = regex.replace(trimmed, "System\\.out\\.print\\(", "process.stdout.write(")
            result.push(indent + converted)
            continue
        }

        // .equals() → ===
        if (contains(trimmed, ".equals(")) {
            var converted = regex.replace(trimmed, "(\\w+)\\.equals\\((.*?)\\)", "$1 === $2")
            result.push(indent + converted)
            continue
        }

        // .length() → .length
        var converted = regex.replace(line, "\\.length\\(\\)", ".length")
        // .size() → .length
        converted = regex.replace(converted, "\\.size\\(\\)", ".length")
        // .charAt() → []
        converted = regex.replace(converted, "(\\w+)\\.charAt\\((\\d+)\\)", "$1[$2]")
        // .substring → .slice
        converted = regex.replace(converted, "\\.substring\\(", ".slice(")
        // .toString() stays the same
        // new ArrayList<>() → []
        converted = regex.replace(converted, "new\\s+ArrayList<.*?>\\(\\)", "[]")
        // new HashMap<>() → {}
        converted = regex.replace(converted, "new\\s+HashMap<.*?>\\(\\)", "{}")

        result.push(converted)
    }

    return joinLines(result)
}

// ============================================================
// JavaScript → Java Converter
// ============================================================

func jsToJava(code, className) {
    if (!className) { className = "Main" }
    var lines = splitLines(code)
    var result = []
    var hasMain = false

    result.push("public class " + className + " {")

    foreach (line in lines) {
        var trimmed = trimStr(line)
        var indent = "    " + getIndent(line)

        // Skip empty lines
        if (trimmed == "") {
            result.push("")
            continue
        }

        // function → method
        if (startsWith(trimmed, "function ") || startsWith(trimmed, "func ")) {
            var name = regex.replace(trimmed, "^(?:function|func)\\s+(\\w+)\\s*\\((.*)\\)\\s*\\{?", "$1")
            var params = regex.replace(trimmed, "^(?:function|func)\\s+\\w+\\s*\\((.*)\\)\\s*\\{?", "$1")
            // Add Object type to params
            var paramList = split(params, ",")
            var typedParams = []
            foreach (p in paramList) {
                var pt = trimStr(p)
                if (pt != "") {
                    typedParams.push("Object " + pt)
                }
            }
            if (name == "main") {
                result.push(indent + "public static void main(String[] args) {")
                hasMain = true
            } else {
                result.push(indent + "public static Object " + name + "(" + join(typedParams, ", ") + ") {")
            }
            continue
        }

        // let/const/var → typed declaration
        if (startsWith(trimmed, "let ") || startsWith(trimmed, "const ") || startsWith(trimmed, "var ")) {
            var converted = regex.replace(trimmed, "^(let|const|var)\\s+(\\w+)\\s*=\\s*(.+)", "Object $2 = $3")
            // Detect string literals
            if (contains(converted, "\"")) {
                converted = regex.replace(converted, "^Object", "String")
            }
            // Detect numbers
            if (regex.test(converted, "=\\s*\\d+;?$")) {
                converted = regex.replace(converted, "^Object", "int")
            }
            if (regex.test(converted, "=\\s*\\d+\\.\\d+;?$")) {
                converted = regex.replace(converted, "^Object", "double")
            }
            // Detect booleans
            if (contains(converted, "= true") || contains(converted, "= false")) {
                converted = regex.replace(converted, "^Object", "boolean")
            }
            // Detect arrays
            if (contains(converted, "= [")) {
                converted = regex.replace(converted, "^Object", "List<Object>")
                converted = regex.replace(converted, "\\[", "Arrays.asList(")
                converted = regex.replace(converted, "\\]", ")")
            }
            // Add semicolon
            if (!endsWith(trimStr(converted), ";") && !endsWith(trimStr(converted), "{")) {
                converted = converted + ";"
            }
            result.push(indent + converted)
            continue
        }

        // console.log → System.out.println
        if (contains(trimmed, "console.log")) {
            var converted = regex.replace(trimmed, "console\\.log", "System.out.println")
            if (!endsWith(trimStr(converted), ";")) { converted = converted + ";" }
            result.push(indent + converted)
            continue
        }

        // === → .equals() for strings, == for primitives
        if (contains(trimmed, "===")) {
            var converted = regex.replace(trimmed, "===", "==")
            result.push(indent + converted)
            continue
        }

        // .length → .length() for strings, .size() for lists
        var converted = regex.replace(line, "\\.length(?!\\()", ".length()")
        // .push → .add
        converted = regex.replace(converted, "\\.push\\(", ".add(")
        // .slice → .substring
        converted = regex.replace(converted, "\\.slice\\(", ".substring(")
        // Template literals (basic)
        converted = regex.replace(converted, "`([^`]*)`", "\"$1\"")

        // Add semicolon to statements
        var tc = trimStr(converted)
        if (tc != "" && !endsWith(tc, "{") && !endsWith(tc, "}") && !endsWith(tc, ";") && !startsWith(tc, "//") && !startsWith(tc, "/*") && !startsWith(tc, "*")) {
            converted = converted + ";"
        }

        result.push("    " + converted)
    }

    result.push("}")
    return joinLines(result)
}

// ============================================================
// Python → JavaScript Converter
// ============================================================

func pythonToJs(code) {
    var lines = splitLines(code)
    var result = []
    var indentStack = [0]
    var prevIndent = 0

    foreach (line in lines) {
        var trimmed = trimStr(line)
        var indent = getIndent(line)
        var indentLevel = length(indent)

        // Close braces for dedented blocks
        while (indentLevel < prevIndent && length(indentStack) > 1) {
            var last = indentStack[length(indentStack) - 1]
            if (indentLevel <= last) {
                indentStack.push("__pop__")
                // Remove last two elements (the pushed marker and the value)
                var newStack = []
                var i = 0
                while (i < length(indentStack) - 2) {
                    newStack.push(indentStack[i])
                    i = i + 1
                }
                indentStack = newStack
                var closeIndent = ""
                var ci = 0
                while (ci < last) { closeIndent = closeIndent + " "; ci = ci + 1 }
                result.push(closeIndent + "}")
                if (length(indentStack) > 0) {
                    prevIndent = indentStack[length(indentStack) - 1]
                } else {
                    prevIndent = 0
                }
            } else {
                break
            }
        }

        if (trimmed == "") {
            result.push("")
            prevIndent = indentLevel
            continue
        }

        // Skip imports (basic)
        if (startsWith(trimmed, "import ") || startsWith(trimmed, "from ")) {
            result.push(indent + "// " + trimmed)
            prevIndent = indentLevel
            continue
        }

        // Comments
        if (startsWith(trimmed, "#")) {
            result.push(indent + "//" + substring(trimmed, 1))
            prevIndent = indentLevel
            continue
        }

        // def → function
        if (startsWith(trimmed, "def ")) {
            var name = regex.replace(trimmed, "^def\\s+(\\w+)\\s*\\((.*)\\)\\s*:", "$1")
            var params = regex.replace(trimmed, "^def\\s+\\w+\\s*\\((.*)\\)\\s*:", "$1")
            // Strip type annotations from params
            params = regex.replace(params, ":\\s*\\w+", "")
            // Strip default values formatting
            result.push(indent + "function " + name + "(" + params + ") {")
            indentStack.push(indentLevel)
            prevIndent = indentLevel
            continue
        }

        // class
        if (startsWith(trimmed, "class ")) {
            var name = regex.replace(trimmed, "^class\\s+(\\w+).*:", "$1")
            var parent = ""
            if (contains(trimmed, "(") && !contains(trimmed, "()")) {
                parent = regex.replace(trimmed, "^class\\s+\\w+\\((.+?)\\).*:", "$1")
                if (parent != "object" && parent != trimmed) {
                    result.push(indent + "class " + name + " extends " + parent + " {")
                } else {
                    result.push(indent + "class " + name + " {")
                }
            } else {
                result.push(indent + "class " + name + " {")
            }
            indentStack.push(indentLevel)
            prevIndent = indentLevel
            continue
        }

        // if/elif/else
        if (startsWith(trimmed, "if ") && endsWith(trimmed, ":")) {
            var cond = regex.replace(trimmed, "^if\\s+(.+):", "$1")
            cond = regex.replace(cond, "\\band\\b", "&&")
            cond = regex.replace(cond, "\\bor\\b", "||")
            cond = regex.replace(cond, "\\bnot\\b", "!")
            cond = regex.replace(cond, "\\bTrue\\b", "true")
            cond = regex.replace(cond, "\\bFalse\\b", "false")
            cond = regex.replace(cond, "\\bNone\\b", "null")
            result.push(indent + "if (" + cond + ") {")
            indentStack.push(indentLevel)
            prevIndent = indentLevel
            continue
        }
        if (startsWith(trimmed, "elif ") && endsWith(trimmed, ":")) {
            var cond = regex.replace(trimmed, "^elif\\s+(.+):", "$1")
            cond = regex.replace(cond, "\\band\\b", "&&")
            cond = regex.replace(cond, "\\bor\\b", "||")
            cond = regex.replace(cond, "\\bnot\\b", "!")
            result.push(indent + "} else if (" + cond + ") {")
            prevIndent = indentLevel
            continue
        }
        if (trimmed == "else:") {
            result.push(indent + "} else {")
            prevIndent = indentLevel
            continue
        }

        // for loop
        if (startsWith(trimmed, "for ") && endsWith(trimmed, ":")) {
            var loopPart = regex.replace(trimmed, "^for\\s+(.+):", "$1")
            if (contains(loopPart, " in range(")) {
                var varName = regex.replace(loopPart, "^(\\w+)\\s+in\\s+range.*", "$1")
                var rangeArgs = regex.replace(loopPart, ".*range\\((.+)\\)", "$1")
                var parts = split(rangeArgs, ",")
                if (length(parts) == 1) {
                    result.push(indent + "for (let " + varName + " = 0; " + varName + " < " + trimStr(parts[0]) + "; " + varName + "++) {")
                } else if (length(parts) == 2) {
                    result.push(indent + "for (let " + varName + " = " + trimStr(parts[0]) + "; " + varName + " < " + trimStr(parts[1]) + "; " + varName + "++) {")
                } else {
                    result.push(indent + "for (let " + varName + " = " + trimStr(parts[0]) + "; " + varName + " < " + trimStr(parts[1]) + "; " + varName + " += " + trimStr(parts[2]) + ") {")
                }
            } else if (contains(loopPart, " in ")) {
                var varName = regex.replace(loopPart, "^(\\w+)\\s+in\\s+.*", "$1")
                var iterable = regex.replace(loopPart, "^\\w+\\s+in\\s+(.*)", "$1")
                result.push(indent + "for (const " + varName + " of " + iterable + ") {")
            } else {
                result.push(indent + "for (" + loopPart + ") {")
            }
            indentStack.push(indentLevel)
            prevIndent = indentLevel
            continue
        }

        // while
        if (startsWith(trimmed, "while ") && endsWith(trimmed, ":")) {
            var cond = regex.replace(trimmed, "^while\\s+(.+):", "$1")
            cond = regex.replace(cond, "\\bTrue\\b", "true")
            cond = regex.replace(cond, "\\bFalse\\b", "false")
            result.push(indent + "while (" + cond + ") {")
            indentStack.push(indentLevel)
            prevIndent = indentLevel
            continue
        }

        // try/except/finally
        if (trimmed == "try:") {
            result.push(indent + "try {")
            indentStack.push(indentLevel)
            prevIndent = indentLevel
            continue
        }
        if (startsWith(trimmed, "except") && endsWith(trimmed, ":")) {
            var exc = regex.replace(trimmed, "^except\\s*(.*?)\\s*(?:as\\s+(\\w+))?:", "$1")
            if (trimmed == "except:") {
                result.push(indent + "} catch (e) {")
            } else {
                result.push(indent + "} catch (e) {")
            }
            prevIndent = indentLevel
            continue
        }
        if (trimmed == "finally:") {
            result.push(indent + "} finally {")
            prevIndent = indentLevel
            continue
        }

        // return
        if (startsWith(trimmed, "return ")) {
            var val = regex.replace(trimmed, "^return\\s+(.+)", "$1")
            val = regex.replace(val, "\\bNone\\b", "null")
            val = regex.replace(val, "\\bTrue\\b", "true")
            val = regex.replace(val, "\\bFalse\\b", "false")
            result.push(indent + "return " + val + ";")
            prevIndent = indentLevel
            continue
        }

        // print → console.log
        if (startsWith(trimmed, "print(")) {
            var converted = regex.replace(trimmed, "^print\\((.*)\\)$", "console.log($1);")
            result.push(indent + converted)
            prevIndent = indentLevel
            continue
        }

        // self. → this.
        var converted = regex.replace(trimmed, "\\bself\\.", "this.")
        // None → null
        converted = regex.replace(converted, "\\bNone\\b", "null")
        // True/False → true/false
        converted = regex.replace(converted, "\\bTrue\\b", "true")
        converted = regex.replace(converted, "\\bFalse\\b", "false")
        // len() → .length
        converted = regex.replace(converted, "\\blen\\((\\w+)\\)", "$1.length")
        // str() → String()
        converted = regex.replace(converted, "\\bstr\\(", "String(")
        // int() → parseInt()
        converted = regex.replace(converted, "\\bint\\(", "parseInt(")
        // float() → parseFloat()
        converted = regex.replace(converted, "\\bfloat\\(", "parseFloat(")
        // append → push
        converted = regex.replace(converted, "\\.append\\(", ".push(")
        // f-string (basic) → template literal
        if (contains(converted, "f\"")) {
            converted = regex.replace(converted, "f\"([^\"]*)\"", "`$1`")
            converted = regex.replace(converted, "\\{(\\w+)\\}", "${$1}")
        }

        // Add semicolon
        if (!endsWith(trimStr(converted), ";") && !endsWith(trimStr(converted), "{") && !endsWith(trimStr(converted), "}")) {
            converted = converted + ";"
        }

        result.push(indent + converted)
        prevIndent = indentLevel
    }

    // Close remaining blocks
    while (length(indentStack) > 1) {
        var last = indentStack[length(indentStack) - 1]
        var newStack = []
        var i = 0
        while (i < length(indentStack) - 1) {
            newStack.push(indentStack[i])
            i = i + 1
        }
        indentStack = newStack
        var closeIndent = ""
        var ci = 0
        while (ci < last) { closeIndent = closeIndent + " "; ci = ci + 1 }
        result.push(closeIndent + "}")
    }

    return joinLines(result)
}

// ============================================================
// JavaScript → Python Converter
// ============================================================

func jsToPython(code) {
    var lines = splitLines(code)
    var result = []

    foreach (line in lines) {
        var trimmed = trimStr(line)
        var indent = getIndent(line)

        if (trimmed == "") {
            result.push("")
            continue
        }

        // Skip braces
        if (trimmed == "{" || trimmed == "}") {
            continue
        }

        // Comments
        if (startsWith(trimmed, "//")) {
            result.push(indent + "#" + substring(trimmed, 2))
            continue
        }

        // function → def
        if (startsWith(trimmed, "function ")) {
            var name = regex.replace(trimmed, "^function\\s+(\\w+)\\s*\\((.*)\\)\\s*\\{?", "$1")
            var params = regex.replace(trimmed, "^function\\s+\\w+\\s*\\((.*)\\)\\s*\\{?", "$1")
            result.push(indent + "def " + name + "(" + params + "):")
            continue
        }

        // Arrow functions (basic)
        if (contains(trimmed, "=>")) {
            var converted = regex.replace(trimmed, "(const|let|var)\\s+(\\w+)\\s*=\\s*\\((.*)\\)\\s*=>\\s*\\{?", "def $2($3):")
            converted = regex.replace(converted, "(const|let|var)\\s+(\\w+)\\s*=\\s*(\\w+)\\s*=>\\s*\\{?", "def $2($3):")
            if (converted != trimmed) {
                result.push(indent + converted)
                continue
            }
        }

        // class
        if (startsWith(trimmed, "class ")) {
            var converted = trimmed
            converted = regex.replace(converted, "\\{$", ":")
            converted = regex.replace(converted, "extends\\s+(\\w+)", "($1)")
            result.push(indent + converted)
            continue
        }

        // constructor → __init__
        if (startsWith(trimmed, "constructor(")) {
            var params = regex.replace(trimmed, "^constructor\\((.*)\\)\\s*\\{?", "$1")
            if (params != "") {
                result.push(indent + "def __init__(self, " + params + "):")
            } else {
                result.push(indent + "def __init__(self):")
            }
            continue
        }

        // Method definitions (inside class)
        if (contains(trimmed, "(") && contains(trimmed, ")") && endsWith(trimmed, "{") && !contains(trimmed, "=") && !startsWith(trimmed, "if") && !startsWith(trimmed, "while") && !startsWith(trimmed, "for") && !startsWith(trimmed, "function") && !startsWith(trimmed, "class")) {
            var name = regex.replace(trimmed, "^(\\w+)\\s*\\((.*)\\)\\s*\\{?", "$1")
            var params = regex.replace(trimmed, "^\\w+\\s*\\((.*)\\)\\s*\\{?", "$1")
            if (params != "") {
                result.push(indent + "def " + name + "(self, " + params + "):")
            } else {
                result.push(indent + "def " + name + "(self):")
            }
            continue
        }

        // if/else if/else
        if (startsWith(trimmed, "if (") || startsWith(trimmed, "if(")) {
            var cond = regex.replace(trimmed, "^if\\s*\\((.+?)\\)\\s*\\{?", "$1")
            cond = regex.replace(cond, "&&", "and")
            cond = regex.replace(cond, "\\|\\|", "or")
            cond = regex.replace(cond, "!(?!=)", "not ")
            cond = regex.replace(cond, "===", "==")
            cond = regex.replace(cond, "!==", "!=")
            cond = regex.replace(cond, "\\bnull\\b", "None")
            cond = regex.replace(cond, "\\bundefined\\b", "None")
            cond = regex.replace(cond, "\\btrue\\b", "True")
            cond = regex.replace(cond, "\\bfalse\\b", "False")
            result.push(indent + "if " + cond + ":")
            continue
        }
        if (contains(trimmed, "else if") && contains(trimmed, "(")) {
            var cond = regex.replace(trimmed, "^\\}?\\s*else\\s+if\\s*\\((.+?)\\)\\s*\\{?", "$1")
            cond = regex.replace(cond, "&&", "and")
            cond = regex.replace(cond, "\\|\\|", "or")
            cond = regex.replace(cond, "===", "==")
            cond = regex.replace(cond, "!==", "!=")
            result.push(indent + "elif " + cond + ":")
            continue
        }
        if (trimmed == "else {" || trimmed == "} else {" || trimmed == "else" || trimmed == "} else") {
            result.push(indent + "else:")
            continue
        }

        // for loop
        if (startsWith(trimmed, "for (") || startsWith(trimmed, "for(")) {
            // for...of → for...in
            if (contains(trimmed, " of ")) {
                var varName = regex.replace(trimmed, "^for\\s*\\((?:const|let|var)\\s+(\\w+)\\s+of\\s+(.+?)\\)\\s*\\{?", "$1")
                var iterable = regex.replace(trimmed, "^for\\s*\\((?:const|let|var)\\s+\\w+\\s+of\\s+(.+?)\\)\\s*\\{?", "$1")
                result.push(indent + "for " + varName + " in " + iterable + ":")
            }
            // for...in → for...in
            else if (contains(trimmed, " in ")) {
                var varName = regex.replace(trimmed, "^for\\s*\\((?:const|let|var)\\s+(\\w+)\\s+in\\s+(.+?)\\)\\s*\\{?", "$1")
                var obj = regex.replace(trimmed, "^for\\s*\\((?:const|let|var)\\s+\\w+\\s+in\\s+(.+?)\\)\\s*\\{?", "$1")
                result.push(indent + "for " + varName + " in " + obj + ":")
            }
            // Classic for (let i = 0; i < n; i++) → for i in range(n)
            else {
                var parts = regex.replace(trimmed, "^for\\s*\\((.+)\\)\\s*\\{?", "$1")
                var varName = regex.replace(parts, "(?:let|var|const)\\s+(\\w+)\\s*=\\s*(\\d+).*", "$1")
                var start = regex.replace(parts, "(?:let|var|const)\\s+\\w+\\s*=\\s*(\\d+).*", "$1")
                var limit = regex.replace(parts, ".*;\\s*\\w+\\s*<\\s*(\\w+).*", "$1")
                if (start == "0") {
                    result.push(indent + "for " + varName + " in range(" + limit + "):")
                } else {
                    result.push(indent + "for " + varName + " in range(" + start + ", " + limit + "):")
                }
            }
            continue
        }

        // while
        if (startsWith(trimmed, "while (") || startsWith(trimmed, "while(")) {
            var cond = regex.replace(trimmed, "^while\\s*\\((.+?)\\)\\s*\\{?", "$1")
            cond = regex.replace(cond, "\\btrue\\b", "True")
            cond = regex.replace(cond, "\\bfalse\\b", "False")
            result.push(indent + "while " + cond + ":")
            continue
        }

        // return
        if (startsWith(trimmed, "return ") || trimmed == "return;") {
            var val = regex.replace(trimmed, "^return\\s*;?$", "return")
            val = regex.replace(val, "^return\\s+(.+);?$", "return $1")
            val = regex.replace(val, "\\bnull\\b", "None")
            val = regex.replace(val, "\\btrue\\b", "True")
            val = regex.replace(val, "\\bfalse\\b", "False")
            val = regex.replace(val, ";$", "")
            result.push(indent + val)
            continue
        }

        // console.log → print
        if (contains(trimmed, "console.log(")) {
            var converted = regex.replace(trimmed, "console\\.log\\((.*)\\)", "print($1)")
            converted = regex.replace(converted, ";$", "")
            result.push(indent + converted)
            continue
        }

        // Variable declarations
        if (startsWith(trimmed, "let ") || startsWith(trimmed, "const ") || startsWith(trimmed, "var ")) {
            var converted = regex.replace(trimmed, "^(?:let|const|var)\\s+", "")
            converted = regex.replace(converted, ";$", "")
            // this. → self.
            converted = regex.replace(converted, "\\bthis\\.", "self.")
            result.push(indent + converted)
            continue
        }

        // General transformations
        var converted = trimmed
        converted = regex.replace(converted, "\\bthis\\.", "self.")
        converted = regex.replace(converted, "\\bnull\\b", "None")
        converted = regex.replace(converted, "\\btrue\\b", "True")
        converted = regex.replace(converted, "\\bfalse\\b", "False")
        converted = regex.replace(converted, "\\.push\\(", ".append(")
        converted = regex.replace(converted, "\\.length\\b", ".__len__()")
        converted = regex.replace(converted, "===", "==")
        converted = regex.replace(converted, "!==", "!=")
        // Remove semicolons
        converted = regex.replace(converted, ";$", "")
        // Remove trailing braces
        converted = regex.replace(converted, "\\s*\\{\\s*$", ":")

        result.push(indent + converted)
    }

    return joinLines(result)
}

// ============================================================
// C++ → JavaScript Converter
// ============================================================

func cppToJs(code) {
    var lines = splitLines(code)
    var result = []

    foreach (line in lines) {
        var trimmed = trimStr(line)
        var indent = getIndent(line)

        if (trimmed == "") { result.push(""); continue }

        // Skip #include
        if (startsWith(trimmed, "#include")) {
            result.push(indent + "// " + trimmed)
            continue
        }

        // Skip #pragma, #define etc.
        if (startsWith(trimmed, "#")) {
            result.push(indent + "// " + trimmed)
            continue
        }

        // using namespace
        if (startsWith(trimmed, "using namespace")) {
            continue
        }

        // main function
        if (contains(trimmed, "int main(") || contains(trimmed, "int main (")) {
            result.push(indent + "function main() {")
            continue
        }

        // Function declarations with return types
        if ((startsWith(trimmed, "void ") || startsWith(trimmed, "int ") || startsWith(trimmed, "float ") || startsWith(trimmed, "double ") || startsWith(trimmed, "bool ") || startsWith(trimmed, "string ") || startsWith(trimmed, "auto ") || startsWith(trimmed, "char ") || startsWith(trimmed, "long ") || startsWith(trimmed, "unsigned ") || startsWith(trimmed, "size_t ")) && contains(trimmed, "(") && !contains(trimmed, "=")) {
            var name = regex.replace(trimmed, "^\\w+(?:\\s+\\w+)*\\s+(\\w+)\\s*\\((.*)\\)\\s*\\{?", "$1")
            var params = regex.replace(trimmed, "^\\w+(?:\\s+\\w+)*\\s+\\w+\\s*\\((.*)\\)\\s*\\{?", "$1")
            // Strip parameter types
            params = regex.replace(params, "(const\\s+)?\\w+(?:::\\w+)*[&*]?\\s+(\\w+)", "$2")
            result.push(indent + "function " + name + "(" + params + ") {")
            continue
        }

        // Variable declarations with types
        if ((startsWith(trimmed, "int ") || startsWith(trimmed, "float ") || startsWith(trimmed, "double ") || startsWith(trimmed, "bool ") || startsWith(trimmed, "char ") || startsWith(trimmed, "auto ") || startsWith(trimmed, "long ") || startsWith(trimmed, "unsigned ") || startsWith(trimmed, "size_t ") || startsWith(trimmed, "string ")) && contains(trimmed, "=")) {
            var converted = regex.replace(trimmed, "^(?:const\\s+)?(?:int|float|double|bool|char|auto|long|unsigned|size_t|std::string|string)\\s+(\\w+)", "let $1")
            result.push(indent + converted)
            continue
        }

        // std::cout → console.log
        if (contains(trimmed, "cout") || contains(trimmed, "std::cout")) {
            var parts = regex.replace(trimmed, "(?:std::)?cout\\s*<<\\s*", "")
            parts = regex.replace(parts, "\\s*<<\\s*(?:std::)?endl\\s*;?", "")
            parts = regex.replace(parts, "\\s*<<\\s*\"\\\\n\"\\s*;?", "")
            parts = regex.replace(parts, "\\s*<<\\s*", " + ")
            parts = regex.replace(parts, ";$", "")
            result.push(indent + "console.log(" + parts + ");")
            continue
        }

        // std::cin → prompt (basic)
        if (contains(trimmed, "cin") || contains(trimmed, "std::cin")) {
            var varName = regex.replace(trimmed, ".*>>\\s*(\\w+).*", "$1")
            result.push(indent + "let " + varName + " = prompt();")
            continue
        }

        // std::vector → Array
        if (contains(trimmed, "std::vector") || contains(trimmed, "vector<")) {
            var converted = regex.replace(trimmed, "(?:std::)?vector<[^>]+>\\s+(\\w+)", "let $1 = []")
            converted = regex.replace(converted, "\\.push_back\\(", ".push(")
            result.push(indent + converted)
            continue
        }

        // std::string operations
        var converted = line
        converted = regex.replace(converted, "std::string", "string")
        converted = regex.replace(converted, "std::", "")
        converted = regex.replace(converted, "\\.push_back\\(", ".push(")
        converted = regex.replace(converted, "\\.substr\\(", ".slice(")
        converted = regex.replace(converted, "\\.find\\(", ".indexOf(")
        converted = regex.replace(converted, "nullptr", "null")
        converted = regex.replace(converted, "NULL", "null")
        // Remove type casts
        converted = regex.replace(converted, "\\((?:int|float|double|char|bool)\\)\\s*", "")

        result.push(converted)
    }

    return joinLines(result)
}

// ============================================================
// JavaScript → C++ Converter
// ============================================================

func jsToCpp(code) {
    var lines = splitLines(code)
    var result = []
    result.push("#include <iostream>")
    result.push("#include <string>")
    result.push("#include <vector>")
    result.push("#include <map>")
    result.push("")
    result.push("using namespace std;")
    result.push("")

    foreach (line in lines) {
        var trimmed = trimStr(line)
        var indent = getIndent(line)

        if (trimmed == "") { result.push(""); continue }

        // function → typed function
        if (startsWith(trimmed, "function ")) {
            var name = regex.replace(trimmed, "^function\\s+(\\w+)\\s*\\((.*)\\)\\s*\\{?", "$1")
            var params = regex.replace(trimmed, "^function\\s+\\w+\\s*\\((.*)\\)\\s*\\{?", "$1")
            // Add auto type to params
            var paramList = split(params, ",")
            var typedParams = []
            foreach (p in paramList) {
                var pt = trimStr(p)
                if (pt != "") {
                    typedParams.push("auto " + pt)
                }
            }
            if (name == "main") {
                result.push(indent + "int main() {")
            } else {
                result.push(indent + "auto " + name + "(" + join(typedParams, ", ") + ") {")
            }
            continue
        }

        // let/const/var → auto
        if (startsWith(trimmed, "let ") || startsWith(trimmed, "const ") || startsWith(trimmed, "var ")) {
            var converted = regex.replace(trimmed, "^(?:let|const|var)\\s+", "auto ")
            // Detect specific types for better C++
            if (contains(converted, "= \"") || contains(converted, "= '")) {
                converted = regex.replace(converted, "^auto ", "string ")
            } else if (regex.test(converted, "=\\s*\\d+;")) {
                converted = regex.replace(converted, "^auto ", "int ")
            } else if (regex.test(converted, "=\\s*\\d+\\.\\d+")) {
                converted = regex.replace(converted, "^auto ", "double ")
            } else if (contains(converted, "= true") || contains(converted, "= false")) {
                converted = regex.replace(converted, "^auto ", "bool ")
            } else if (contains(converted, "= [")) {
                converted = regex.replace(converted, "^auto ", "vector<auto> ")
                converted = regex.replace(converted, "\\[", "{")
                converted = regex.replace(converted, "\\]", "}")
            }
            result.push(indent + converted)
            continue
        }

        // console.log → cout
        if (contains(trimmed, "console.log(")) {
            var content = regex.replace(trimmed, "console\\.log\\((.*)\\);?", "$1")
            result.push(indent + "cout << " + content + " << endl;")
            continue
        }

        // General transformations
        var converted = line
        converted = regex.replace(converted, "\\.push\\(", ".push_back(")
        converted = regex.replace(converted, "\\.length\\b", ".size()")
        converted = regex.replace(converted, "\\.slice\\(", ".substr(")
        converted = regex.replace(converted, "\\.indexOf\\(", ".find(")
        converted = regex.replace(converted, "\\bnull\\b", "nullptr")
        converted = regex.replace(converted, "===", "==")
        converted = regex.replace(converted, "!==", "!=")

        result.push(converted)
    }

    return joinLines(result)
}

// ============================================================
// TypeScript → JavaScript (strip types)
// ============================================================

func tsToJs(code) {
    var lines = splitLines(code)
    var result = []

    foreach (line in lines) {
        var trimmed = trimStr(line)
        var indent = getIndent(line)

        // Skip interface/type declarations
        if (startsWith(trimmed, "interface ") || startsWith(trimmed, "type ") && contains(trimmed, "=")) {
            continue
        }

        // Remove type annotations
        var converted = line
        // Remove : Type from parameters and variables
        converted = regex.replace(converted, ":\\s*(string|number|boolean|any|void|never|unknown|object|null|undefined)(\\s*[,;)=\\]])", "$2")
        converted = regex.replace(converted, ":\\s*(string|number|boolean|any|void|never|unknown|object|null|undefined)\\s*$", "")
        // Remove Array<Type>
        converted = regex.replace(converted, ":\\s*Array<[^>]+>", "")
        // Remove generic types
        converted = regex.replace(converted, "<[A-Z]\\w*(?:,\\s*[A-Z]\\w*)*>", "")
        // Remove 'as Type' assertions
        converted = regex.replace(converted, "\\s+as\\s+\\w+", "")
        // Remove access modifiers
        converted = regex.replace(converted, "\\b(public|private|protected|readonly)\\s+", "")
        // Remove return type annotations
        converted = regex.replace(converted, "\\):\\s*\\w+(?:\\[\\])?\\s*\\{", ") {")
        converted = regex.replace(converted, "\\):\\s*\\w+(?:\\[\\])?\\s*=>", ") =>")

        result.push(converted)
    }

    return joinLines(result)
}

// ============================================================
// C# → JavaScript Converter
// ============================================================

func csharpToJs(code) {
    var lines = splitLines(code)
    var result = []

    foreach (line in lines) {
        var trimmed = trimStr(line)
        var indent = getIndent(line)

        if (trimmed == "") { result.push(""); continue }

        // Skip using statements
        if (startsWith(trimmed, "using ") && endsWith(trimmed, ";")) {
            continue
        }

        // Skip namespace (just open block)
        if (startsWith(trimmed, "namespace ")) {
            continue
        }

        // Class declaration
        if (contains(trimmed, "class ") && (startsWith(trimmed, "public ") || startsWith(trimmed, "private ") || startsWith(trimmed, "internal ") || startsWith(trimmed, "protected ") || startsWith(trimmed, "static ") || startsWith(trimmed, "class "))) {
            var name = regex.replace(trimmed, "^.*class\\s+(\\w+).*", "$1")
            if (contains(trimmed, ":")) {
                var parent = regex.replace(trimmed, "^.*:\\s*(\\w+).*", "$1")
                result.push(indent + "class " + name + " extends " + parent + " {")
            } else {
                result.push(indent + "class " + name + " {")
            }
            continue
        }

        // Method declarations
        if ((startsWith(trimmed, "public ") || startsWith(trimmed, "private ") || startsWith(trimmed, "protected ") || startsWith(trimmed, "internal ")) && contains(trimmed, "(") && !contains(trimmed, "class ")) {
            var name = regex.replace(trimmed, "^.*?\\s(\\w+)\\s*\\((.*)\\)\\s*\\{?", "$1")
            var params = regex.replace(trimmed, "^.*?\\s\\w+\\s*\\((.*)\\)\\s*\\{?", "$1")
            // Strip parameter types
            params = regex.replace(params, "\\w+\\s+(\\w+)", "$1")
            var prefix = ""
            if (contains(trimmed, "static ")) { prefix = "static " }
            if (contains(trimmed, "async ")) { prefix = prefix + "async " }
            if (name == "Main") {
                result.push(indent + prefix + "main() {")
            } else {
                result.push(indent + prefix + name + "(" + params + ") {")
            }
            continue
        }

        // Console.WriteLine → console.log
        if (contains(trimmed, "Console.WriteLine")) {
            var converted = regex.replace(trimmed, "Console\\.WriteLine", "console.log")
            result.push(indent + converted)
            continue
        }

        // Variable declarations
        if (startsWith(trimmed, "int ") || startsWith(trimmed, "float ") || startsWith(trimmed, "double ") || startsWith(trimmed, "bool ") || startsWith(trimmed, "string ") || startsWith(trimmed, "var ") || startsWith(trimmed, "char ") || startsWith(trimmed, "long ") || startsWith(trimmed, "decimal ")) {
            var converted = regex.replace(trimmed, "^(?:int|float|double|bool|string|var|char|long|decimal)\\s+(\\w+)", "let $1")
            result.push(indent + converted)
            continue
        }

        // General transformations
        var converted = line
        converted = regex.replace(converted, "\\.Count\\b", ".length")
        converted = regex.replace(converted, "\\.Length\\b", ".length")
        converted = regex.replace(converted, "\\.Add\\(", ".push(")
        converted = regex.replace(converted, "\\.Remove\\(", ".splice(")
        converted = regex.replace(converted, "\\.Contains\\(", ".includes(")
        converted = regex.replace(converted, "\\.ToLower\\(\\)", ".toLowerCase()")
        converted = regex.replace(converted, "\\.ToUpper\\(\\)", ".toUpperCase()")
        converted = regex.replace(converted, "\\.Substring\\(", ".slice(")
        converted = regex.replace(converted, "\\.IndexOf\\(", ".indexOf(")
        converted = regex.replace(converted, "\\bnew List<[^>]*>\\(\\)", "[]")
        converted = regex.replace(converted, "\\bnew Dictionary<[^>]*>\\(\\)", "{}")
        converted = regex.replace(converted, "\\bforeach\\s*\\((?:var|\\w+)\\s+(\\w+)\\s+in\\s+", "for (const $1 of ")
        converted = regex.replace(converted, "\\bnull\\b", "null")

        result.push(converted)
    }

    return joinLines(result)
}

// ============================================================
// Generic Convert Function
// ============================================================

func convert(code, from, to) {
    from = toLower(from)
    to = toLower(to)

    // Normalize aliases
    if (from == "js") { from = "javascript" }
    if (to == "js") { to = "javascript" }
    if (from == "ts") { from = "typescript" }
    if (to == "ts") { to = "typescript" }
    if (from == "c++" || from == "cc" || from == "cxx") { from = "cpp" }
    if (to == "c++" || to == "cc" || to == "cxx") { to = "cpp" }
    if (from == "c#" || from == "cs") { from = "csharp" }
    if (to == "c#" || to == "cs") { to = "csharp" }
    if (from == "py") { from = "python" }
    if (to == "py") { to = "python" }

    // Same language
    if (from == to) { return code }

    // Direct converters
    if (from == "java" && to == "javascript") { return javaToJs(code) }
    if (from == "javascript" && to == "java") { return jsToJava(code) }
    if (from == "python" && to == "javascript") { return pythonToJs(code) }
    if (from == "javascript" && to == "python") { return jsToPython(code) }
    if (from == "cpp" && to == "javascript") { return cppToJs(code) }
    if (from == "javascript" && to == "cpp") { return jsToCpp(code) }
    if (from == "typescript" && to == "javascript") { return tsToJs(code) }
    if (from == "csharp" && to == "javascript") { return csharpToJs(code) }

    // Two-hop via JavaScript
    var jsCode = code
    if (from != "javascript") {
        if (from == "java") { jsCode = javaToJs(code) }
        else if (from == "python") { jsCode = pythonToJs(code) }
        else if (from == "cpp") { jsCode = cppToJs(code) }
        else if (from == "typescript") { jsCode = tsToJs(code) }
        else if (from == "csharp") { jsCode = csharpToJs(code) }
        else {
            print("Unsupported source language: " + from)
            return code
        }
    }

    if (to == "javascript") { return jsCode }
    if (to == "java") { return jsToJava(jsCode) }
    if (to == "python") { return jsToPython(jsCode) }
    if (to == "cpp") { return jsToCpp(jsCode) }
    else {
        print("Unsupported target language: " + to)
        return jsCode
    }
}

// ============================================================
// File Conversion
// ============================================================

func convertFile(inputPath, outputPath, from, to) {
    if (!from) { from = detectByExtension(inputPath) }
    if (!to) { to = detectByExtension(outputPath) }
    if (from == "unknown" || to == "unknown") {
        print("Could not detect language from file extension")
        return false
    }
    var code = file.read(inputPath)
    if (!code) {
        print("Could not read: " + inputPath)
        return false
    }
    var result = convert(code, from, to)
    file.write(outputPath, result)
    print("Converted: " + inputPath + " -> " + outputPath)
    return true
}

// ============================================================
// Exports
// ============================================================

exports.javaToJavascript = func(code) { return javaToJs(code) }
exports.javascriptToJava = func(code, className) { return jsToJava(code, className) }
exports.pythonToJavascript = func(code) { return pythonToJs(code) }
exports.javascriptToPython = func(code) { return jsToPython(code) }
exports.cppToJavascript = func(code) { return cppToJs(code) }
exports.javascriptToCpp = func(code) { return jsToCpp(code) }
exports.typescriptToJavascript = func(code) { return tsToJs(code) }
exports.csharpToJavascript = func(code) { return csharpToJs(code) }
exports.detectLang = func(code) { return detectLanguage(code) }
exports.convert = convert
exports.convertFile = convertFile
exports.supported = languages
