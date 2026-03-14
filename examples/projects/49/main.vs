<settings: commentMode=javascript>
// Project 49: Mini Compiler
import string as str
import math

// A mini compiler for a simple expression language
// Supports: numbers, +, -, *, /, parentheses, variables, let, print

// ========== TOKENIZER ==========
func tokenize(source) {
    var tokens = []
    var i = 0

    while (i < length(source)) {
        var ch = str.charAt(source, i)

        // Skip whitespace
        if (ch == " " || ch == "\n" || ch == "\t" || ch == "\r") {
            i = i + 1
            continue
        }

        // Numbers
        if (ch >= "0" && ch <= "9") {
            var num = ""
            while (i < length(source)) {
                ch = str.charAt(source, i)
                if ((ch >= "0" && ch <= "9") || ch == ".") {
                    num = num + ch
                    i = i + 1
                } else { break }
            }
            tokens = tokens.concat([{ type: "NUMBER", value: toNumber(num) }])
            continue
        }

        // Identifiers and keywords
        if ((ch >= "a" && ch <= "z") || (ch >= "A" && ch <= "Z") || ch == "_") {
            var id = ""
            while (i < length(source)) {
                ch = str.charAt(source, i)
                if ((ch >= "a" && ch <= "z") || (ch >= "A" && ch <= "Z") || (ch >= "0" && ch <= "9") || ch == "_") {
                    id = id + ch
                    i = i + 1
                } else { break }
            }
            if (id == "let" || id == "print" || id == "if" || id == "else" || id == "while") {
                tokens = tokens.concat([{ type: "KEYWORD", value: id }])
            } else {
                tokens = tokens.concat([{ type: "IDENT", value: id }])
            }
            continue
        }

        // Operators and punctuation
        if (ch == "+" || ch == "-" || ch == "*" || ch == "/" || ch == "%" ||
            ch == "(" || ch == ")" || ch == "{" || ch == "}" ||
            ch == ";" || ch == ",") {
            tokens = tokens.concat([{ type: "OP", value: ch }])
            i = i + 1
            continue
        }

        // Comparison / Assignment
        if (ch == "=") {
            if (i + 1 < length(source) && str.charAt(source, i + 1) == "=") {
                tokens = tokens.concat([{ type: "OP", value: "==" }])
                i = i + 2
            } else {
                tokens = tokens.concat([{ type: "OP", value: "=" }])
                i = i + 1
            }
            continue
        }
        if (ch == "<" || ch == ">") {
            if (i + 1 < length(source) && str.charAt(source, i + 1) == "=") {
                tokens = tokens.concat([{ type: "OP", value: ch + "=" }])
                i = i + 2
            } else {
                tokens = tokens.concat([{ type: "OP", value: ch }])
                i = i + 1
            }
            continue
        }
        if (ch == "!") {
            if (i + 1 < length(source) && str.charAt(source, i + 1) == "=") {
                tokens = tokens.concat([{ type: "OP", value: "!=" }])
                i = i + 2
            } else {
                tokens = tokens.concat([{ type: "OP", value: "!" }])
                i = i + 1
            }
            continue
        }

        // String literals
        if (ch == "\"") {
            var s = ""
            i = i + 1
            while (i < length(source) && str.charAt(source, i) != "\"") {
                s = s + str.charAt(source, i)
                i = i + 1
            }
            i = i + 1  // skip closing quote
            tokens = tokens.concat([{ type: "STRING", value: s }])
            continue
        }

        i = i + 1
    }

    tokens = tokens.concat([{ type: "EOF", value: null }])
    return tokens
}

// ========== PARSER ==========
var pos = 0
var toks = []

func peek() { return toks[pos] }
func advance() { var t = toks[pos]; pos = pos + 1; return t }
func expect(type, value) {
    var t = advance()
    if (t.type != type || (value != null && t.value != value)) {
        println("  Parse error: expected " + type + " " + toString(value) + ", got " + t.type + " " + toString(t.value))
    }
    return t
}

func parseExpr() { return parseComparison() }

func parseComparison() {
    var left = parseAddSub()
    while (peek().type == "OP" && (peek().value == "==" || peek().value == "!=" || peek().value == "<" || peek().value == ">" || peek().value == "<=" || peek().value == ">=")) {
        var op = advance().value
        var right = parseAddSub()
        left = { type: "BinaryOp", op: op, left: left, right: right }
    }
    return left
}

func parseAddSub() {
    var left = parseMulDiv()
    while (peek().type == "OP" && (peek().value == "+" || peek().value == "-")) {
        var op = advance().value
        var right = parseMulDiv()
        left = { type: "BinaryOp", op: op, left: left, right: right }
    }
    return left
}

func parseMulDiv() {
    var left = parseUnary()
    while (peek().type == "OP" && (peek().value == "*" || peek().value == "/" || peek().value == "%")) {
        var op = advance().value
        var right = parseUnary()
        left = { type: "BinaryOp", op: op, left: left, right: right }
    }
    return left
}

func parseUnary() {
    if (peek().type == "OP" && peek().value == "-") {
        advance()
        var expr = parsePrimary()
        return { type: "UnaryOp", op: "-", expr: expr }
    }
    return parsePrimary()
}

func parsePrimary() {
    var t = peek()

    if (t.type == "NUMBER") {
        advance()
        return { type: "Number", value: t.value }
    }
    if (t.type == "STRING") {
        advance()
        return { type: "String", value: t.value }
    }
    if (t.type == "IDENT") {
        advance()
        return { type: "Identifier", name: t.value }
    }
    if (t.type == "OP" && t.value == "(") {
        advance()
        var expr = parseExpr()
        expect("OP", ")")
        return expr
    }

    println("  Unexpected token: " + t.type + " " + toString(t.value))
    advance()
    return { type: "Number", value: 0 }
}

func parseStatement() {
    var t = peek()

    if (t.type == "KEYWORD" && t.value == "let") {
        advance()
        var name = expect("IDENT", null).value
        expect("OP", "=")
        var value = parseExpr()
        expect("OP", ";")
        return { type: "LetStatement", name: name, value: value }
    }
    if (t.type == "KEYWORD" && t.value == "print") {
        advance()
        var expr = parseExpr()
        expect("OP", ";")
        return { type: "PrintStatement", expr: expr }
    }
    if (t.type == "KEYWORD" && t.value == "while") {
        advance()
        expect("OP", "(")
        var condition = parseExpr()
        expect("OP", ")")
        expect("OP", "{")
        var body = []
        while (!(peek().type == "OP" && peek().value == "}")) {
            body = body.concat([parseStatement()])
        }
        expect("OP", "}")
        return { type: "WhileStatement", condition: condition, body: body }
    }
    if (t.type == "IDENT") {
        var name = advance().value
        expect("OP", "=")
        var value = parseExpr()
        expect("OP", ";")
        return { type: "Assignment", name: name, value: value }
    }

    // Expression statement
    var expr = parseExpr()
    if (peek().type == "OP" && peek().value == ";") { advance() }
    return { type: "ExprStatement", expr: expr }
}

func parseProgram(tokens) {
    toks = tokens
    pos = 0
    var stmts = []
    while (peek().type != "EOF") {
        stmts = stmts.concat([parseStatement()])
    }
    return { type: "Program", body: stmts }
}

// ========== EVALUATOR ==========
func evaluate(node, env) {
    if (node.type == "Number") { return node.value }
    if (node.type == "String") { return node.value }
    if (node.type == "Identifier") {
        if (env[node.name] != null) { return env[node.name] }
        println("  Undefined variable: " + node.name)
        return 0
    }
    if (node.type == "UnaryOp") {
        return -evaluate(node.expr, env)
    }
    if (node.type == "BinaryOp") {
        var l = evaluate(node.left, env)
        var r = evaluate(node.right, env)
        if (node.op == "+") { return l + r }
        if (node.op == "-") { return l - r }
        if (node.op == "*") { return l * r }
        if (node.op == "/") { return r != 0 ? l / r : 0 }
        if (node.op == "%") { return l % r }
        if (node.op == "==") { return l == r ? 1 : 0 }
        if (node.op == "!=") { return l != r ? 1 : 0 }
        if (node.op == "<") { return l < r ? 1 : 0 }
        if (node.op == ">") { return l > r ? 1 : 0 }
        if (node.op == "<=") { return l <= r ? 1 : 0 }
        if (node.op == ">=") { return l >= r ? 1 : 0 }
    }
    return 0
}

func execute(node, env) {
    if (node.type == "Program") {
        foreach (stmt in node.body) {
            execute(stmt, env)
        }
    }
    else if (node.type == "LetStatement") {
        env[node.name] = evaluate(node.value, env)
    }
    else if (node.type == "Assignment") {
        env[node.name] = evaluate(node.value, env)
    }
    else if (node.type == "PrintStatement") {
        println("  → " + toString(evaluate(node.expr, env)))
    }
    else if (node.type == "WhileStatement") {
        var maxIter = 10000
        var iter = 0
        while (evaluate(node.condition, env) != 0 && iter < maxIter) {
            foreach (stmt in node.body) {
                execute(stmt, env)
            }
            iter = iter + 1
        }
    }
    else if (node.type == "ExprStatement") {
        evaluate(node.expr, env)
    }
}

// ========== COMPILER (to stack-based bytecode) ==========
func compile(node) {
    var instructions = []

    func compileNode(n) {
        if (n.type == "Number") {
            instructions = instructions.concat(["PUSH " + toString(n.value)])
        }
        else if (n.type == "String") {
            instructions = instructions.concat(["PUSH_STR \"" + n.value + "\""])
        }
        else if (n.type == "Identifier") {
            instructions = instructions.concat(["LOAD " + n.name])
        }
        else if (n.type == "UnaryOp") {
            compileNode(n.expr)
            instructions = instructions.concat(["NEG"])
        }
        else if (n.type == "BinaryOp") {
            compileNode(n.left)
            compileNode(n.right)
            if (n.op == "+") { instructions = instructions.concat(["ADD"]) }
            else if (n.op == "-") { instructions = instructions.concat(["SUB"]) }
            else if (n.op == "*") { instructions = instructions.concat(["MUL"]) }
            else if (n.op == "/") { instructions = instructions.concat(["DIV"]) }
            else if (n.op == "%") { instructions = instructions.concat(["MOD"]) }
            else if (n.op == "==") { instructions = instructions.concat(["EQ"]) }
            else if (n.op == "<") { instructions = instructions.concat(["LT"]) }
            else if (n.op == ">") { instructions = instructions.concat(["GT"]) }
        }
        else if (n.type == "LetStatement" || n.type == "Assignment") {
            compileNode(n.value)
            instructions = instructions.concat(["STORE " + n.name])
        }
        else if (n.type == "PrintStatement") {
            compileNode(n.expr)
            instructions = instructions.concat(["PRINT"])
        }
        else if (n.type == "Program") {
            foreach (stmt in n.body) { compileNode(stmt) }
        }
    }

    compileNode(node)
    instructions = instructions.concat(["HALT"])
    return instructions
}

// ========== MAIN ==========
println("╔═══════════════════════════════╗")
println("║       Mini Compiler           ║")
println("╚═══════════════════════════════╝")
println("")
println("A compiler for a simple expression language.")
println("Supports: let, print, while, arithmetic, comparisons")
println("")
println("Commands:")
println("  run <code>       Execute code directly")
println("  tokens <code>    Show tokenized output")
println("  ast <code>       Show parsed AST")
println("  compile <code>   Show compiled bytecode")
println("  demo             Run demo program")
println("")

var env = {}

forever {
    var input = prompt("mini> ")
    if (input == "exit") { break }

    var parts = str.split(input, " ")
    var cmd = parts[0]
    var code = str.join(parts.slice(1), " ")

    if (cmd == "run") {
        var tokens = tokenize(code)
        var ast = parseProgram(tokens)
        execute(ast, env)
    }
    else if (cmd == "tokens") {
        var tokens = tokenize(code)
        foreach (t in tokens) {
            println("  " + string.padEnd(t.type, 10) + toString(t.value))
        }
    }
    else if (cmd == "ast") {
        var tokens = tokenize(code)
        var ast = parseProgram(tokens)
        println(json.stringify(ast, 2))
    }
    else if (cmd == "compile") {
        var tokens = tokenize(code)
        var ast = parseProgram(tokens)
        var bytecode = compile(ast)
        println("  Bytecode:")
        for (var i = 0; i < length(bytecode); i++) {
            println("  " + string.padStart(toString(i), 4, "0") + "  " + bytecode[i])
        }
    }
    else if (cmd == "demo") {
        var demo = "let x = 10; let y = 20; let sum = x + y; print sum; print x * y + 5; let i = 0; while (i < 5) { print i; i = i + 1; }"
        println("  Program: " + demo)
        println("  Output:")
        var tokens = tokenize(demo)
        var ast = parseProgram(tokens)
        execute(ast, {})

        println("\n  Bytecode:")
        tokens = tokenize(demo)
        ast = parseProgram(tokens)
        var bytecode = compile(ast)
        for (var i = 0; i < length(bytecode); i++) {
            println("  " + string.padStart(toString(i), 4, "0") + "  " + bytecode[i])
        }
    }
    else if (cmd == "env") {
        var keys = object.keys(env)
        foreach (k in keys) {
            println("  " + string.padEnd(k, 15) + toString(env[k]))
        }
    }
    else if (cmd == "help") {
        println("  run <code>       Execute code")
        println("  tokens <code>    Tokenize")
        println("  ast <code>       Parse to AST")
        println("  compile <code>   Compile to bytecode")
        println("  env              Show variables")
        println("  demo             Run demo program")
    }
}
