// ============================================================================
// Versscript Native Module — compiler
// Full Compiler Framework — define, compile, interpret custom languages
// Combines lexer, parser, codegen, and language modules
//
// Usage:
//   import compiler
//
//   // Define a language
//   var myLang = compiler.define({
//       name: "MyLang",
//       version: "1.0",
//       fileExt: ".ml",
//       lineComment: "//",
//       operators: ["+", "-", "*", "/", "(", ")", ";"],
//       keywords: ["var", "print"],
//       evalFunc: func(ast) { ... }
//   })
//
//   // Compile source code
//   var result = compiler.compile("MyLang", "1 + 2 * 3", "js")
//   print(result.output)
//
//   // Or evaluate directly
//   var value = compiler.eval("Calc", "2 + 3 * 4")
//   print(value)  // 14
//
//   // Access sub-modules
//   var lex = compiler.Lexer.create()
//   var p = compiler.Parser.createPratt(tokens)
//   var gen = compiler.Codegen.create()
// ============================================================================

<settings: commentMode=javascript>

var Language = require("language")
var Lexer = require("lexer")
var Parser = require("parser")
var Codegen = require("codegen")

var languages = {}

// Register a language
var register = func(lang) {
    languages[lang.name] = lang
}

// Define and register a new language from config
var define = func(config) {
    var lang = Language.define(config)
    register(lang)
    return lang
}

// Get a registered language
var getLang = func(name) {
    if (hasProperty(languages, name)) { return languages[name] }
    return null
}

// List registered languages
var listLangs = func() {
    var result = []
    foreach (name in keys(languages)) {
        var l = languages[name]
        result.push({ name: l.name, version: l.version, ext: l.fileExt })
    }
    return result
}

// Compile source code of a given language to a target
var compile = func(langName, source, target) {
    var lang = getLang(langName)
    if (lang == null) { throw "Unknown language: " + langName }
    return lang.compile(source, target)
}

// Tokenize only
var tokenize = func(langName, source) {
    var lang = getLang(langName)
    if (lang == null) { throw "Unknown language: " + langName }
    return lang.tokenize(source)
}

// Evaluate/interpret source code
var evaluate = func(langName, source) {
    var lang = getLang(langName)
    if (lang == null) { throw "Unknown language: " + langName }
    if (lang.eval == null) { throw "Language '" + langName + "' has no interpreter" }
    return lang.eval(source)
}

// Compile a file from disk
var compileFile = func(langName, srcPath, destPath, target) {
    var source = file.read(srcPath)
    var result = compile(langName, source, target)
    if (destPath != null) {
        file.write(destPath, result.output)
    }
    return result
}

// ---- Register built-in languages on load ----

// Calculator language
var calc = Language.createCalcLang()
register(calc)

// Generic C-like language
define({
    name: "MiniC",
    version: "1.0",
    fileExt: ".mc",
    lineComment: "//",
    blockCommentStart: "/*",
    blockCommentEnd: "*/",
    operators: ["==", "!=", "<=", ">=", "&&", "||", "++", "--",
                "+", "-", "*", "/", "%", "=", "<", ">", "!",
                "(", ")", "{", "}", "[", "]", ";", ",", "."],
    keywords: ["var", "func", "return", "if", "else", "while", "for",
               "print", "true", "false", "null"]
})

// Simple assembly-like language
define({
    name: "VersASM",
    version: "1.0",
    fileExt: ".vasm",
    lineComment: ";",
    operators: [",", ":", "[", "]", "+", "-"],
    keywords: ["mov", "add", "sub", "mul", "div", "push", "pop",
               "call", "ret", "jmp", "je", "jne", "jl", "jg",
               "cmp", "nop", "hlt", "int", "eax", "ebx", "ecx", "edx",
               "esp", "ebp", "section", "global", "db", "dw", "dd"]
})
