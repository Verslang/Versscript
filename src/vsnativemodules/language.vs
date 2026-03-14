// ============================================================================
// Versscript Native Module — language
// Language Definition DSL — define custom programming languages
// Combines lexer, parser, and codegen into a complete compiler pipeline
//
// Usage:
//   import language
//   var myLang = language.define({
//       name: "MyLang",
//       version: "1.0",
//       fileExt: ".ml",
//       lineComment: "//",
//       operators: ["+", "-", "*", "/", "(", ")", ";"],
//       keywords: ["var", "print"],
//       evalFunc: func(ast) { ... }
//   })
//   var result = myLang.compile("1 + 2 * 3", "js")
// ============================================================================

<settings: commentMode=javascript>

var Lexer = require("lexer")
var Parser = require("parser")
var Codegen = require("codegen")

// Define a new programming language
// Returns a language object with compile() method
var define = func(config) {
    var lang = {
        name: config.name,
        version: config.version,
        fileExt: config.fileExt
    }

    // ---- Configure Lexer ----
    var lexer = Lexer.create()

    // Default: whitespace (ignored)
    lexer.addRule("WS", lexer.matchWhile(lexer.isWhitespace), true)

    // Add comment styles
    if (config.lineComment != null) {
        lexer.addRule("COMMENT", lexer.matchLineComment(config.lineComment), true)
    }
    if (config.blockCommentStart != null && config.blockCommentEnd != null) {
        lexer.addRule("BLOCK_COMMENT", lexer.matchBlockComment(config.blockCommentStart, config.blockCommentEnd), true)
    }

    // Add number and string support
    lexer.addRule("NUMBER", lexer.matchNumber())
    if (config.stringQuote != null) {
        lexer.addRule("STRING", lexer.matchQuotedString(config.stringQuote))
    } else {
        lexer.addRule("STRING", lexer.matchQuotedString("\""))
    }

    // Identifiers
    lexer.addRule("IDENT", lexer.matchIdentifier())

    // Add operators
    if (config.operators != null) {
        // Sort by length descending so multi-char ops match first
        var sorted = array.sort(config.operators, func(a, b) {
            return length(b) - length(a)
        })
        foreach (op in sorted) {
            if (length(op) > 1) {
                lexer.addRule("OP", lexer.matchString(op))
            } else {
                lexer.addRule("OP", lexer.matchChar(op))
            }
        }
    }

    // Add keywords
    if (config.keywords != null) {
        foreach (kw in config.keywords) {
            lexer.addKeyword(kw, "KEYWORD")
        }
    }

    // ---- Tokenize ----
    lang.tokenize = func(source) {
        return lexer.tokenize(source)
    }

    // ---- Parse ----
    lang.parse = func(tokens) {
        if (config.parseFunc != null) {
            var p = Parser.create(tokens)
            return config.parseFunc(p)
        }
        // Default: parse as a list of expressions
        var p = Parser.createExpressionParser(tokens)
        var statements = []
        while (!p.isAtEnd()) {
            statements.push(p.parseExpression(0))
            p.consume("OP", ";")
        }
        return { type: "Program", body: statements }
    }

    // ---- Code Generation ----
    lang.generate = func(ast, target) {
        if (target == null) { target = "js" }

        if (config.generateFunc != null) {
            return config.generateFunc(ast, target)
        }

        var gen = null
        if (target == "js") { gen = Codegen.createJSGenerator() }
        else if (target == "c") { gen = Codegen.createCGenerator() }
        else if (target == "asm") { gen = Codegen.createAsmGenerator() }
        else { throw "Unknown target: " + target }

        gen.generate(ast)
        return gen.getOutput()
    }

    // ---- Full Compile Pipeline ----
    lang.compile = func(source, target) {
        var tokens = lang.tokenize(source)
        var ast = lang.parse(tokens)
        var output = lang.generate(ast, target)

        return {
            tokens: tokens,
            ast: ast,
            output: output
        }
    }

    // ---- Interpreter ----
    if (config.evalFunc != null) {
        lang.eval = func(source) {
            var tokens = lang.tokenize(source)
            var ast = lang.parse(tokens)
            return config.evalFunc(ast)
        }
    }

    return lang
}

// ============================================================================
// Preset: Calculator language with interpreter
// ============================================================================
var createCalcLang = func() {
    return define({
        name: "Calc",
        version: "1.0",
        fileExt: ".calc",
        lineComment: "#",
        operators: ["+", "-", "*", "/", "%", "(", ")", "=", ";"],
        keywords: ["print", "var"],
        evalFunc: func(ast) {
            var vars = {}
            var evalNode = func(node) {
                if (node.type == "NumberLiteral") { return node.value }
                if (node.type == "StringLiteral") { return node.value }
                if (node.type == "Identifier") {
                    if (hasProperty(vars, node.name)) { return vars[node.name] }
                    return 0
                }
                if (node.type == "BinaryExpr") {
                    var l = evalNode(node.left)
                    var r = evalNode(node.right)
                    if (node.op == "+") { return l + r }
                    if (node.op == "-") { return l - r }
                    if (node.op == "*") { return l * r }
                    if (node.op == "/") { return l / r }
                    if (node.op == "%") { return l % r }
                    if (node.op == "=") {
                        vars[node.left.name] = r
                        return r
                    }
                }
                if (node.type == "UnaryExpr") {
                    var v = evalNode(node.operand)
                    if (node.op == "-") { return -v }
                }
                return 0
            }

            var result = null
            if (ast.type == "Program") {
                foreach (stmt in ast.body) {
                    result = evalNode(stmt)
                }
            } else {
                result = evalNode(ast)
            }
            return result
        }
    })
}
