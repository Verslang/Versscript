// ============================================================================
// Versscript Native Module — codegen
// Code Generator — AST to target code (string output)
// Supports pluggable code emitters for different targets
//
// Usage:
//   import codegen
//   var gen = codegen.create()
//   gen.on("NumberLiteral", func(node, g) { g.emit("" + node.value) })
//   gen.generate(ast)
//   print(gen.getOutput())
// ============================================================================

<settings: commentMode=javascript>

// Create a code generator
var create = func() {
    var output = []
    var indent = 0
    var indentStr = "  "
    var generators = {}

    var gen = {}

    // Register a generator for an AST node type
    gen.on = func(nodeType, handler) {
        generators[nodeType] = handler
    }

    // Emit a line of output (with indentation)
    gen.emit = func(code) {
        var prefix = ""
        for (var i = 0; i < indent; i = i + 1) { prefix = prefix + indentStr }
        output.push(prefix + code)
    }

    // Emit raw text (no indentation)
    gen.emitRaw = func(code) {
        output.push(code)
    }

    // Emit an empty line
    gen.emitBlank = func() {
        output.push("")
    }

    // Indentation control
    gen.pushIndent = func() { indent = indent + 1 }
    gen.popIndent = func() { if (indent > 0) { indent = indent - 1 } }
    gen.setIndent = func(s) { indentStr = s }

    // Generate code for an AST node
    gen.generate = func(node) {
        if (node == null) { return "" }
        var nodeType = node.type
        if (!hasProperty(generators, nodeType)) {
            throw "CODEGEN: no generator for node type '" + nodeType + "'"
        }
        return generators[nodeType](node, gen)
    }

    // Generate code for an array of AST nodes
    gen.generateAll = func(nodes) {
        foreach (node in nodes) {
            gen.generate(node)
        }
    }

    // Get the output as a single string
    gen.getOutput = func() {
        return array.join(output, "\n")
    }

    // Reset output
    gen.reset = func() {
        output = []
        indent = 0
    }

    // Generate expression as inline string (returns string, doesn't emit)
    gen.expr = func(node) {
        if (node == null) { return "" }
        var nodeType = node.type

        if (nodeType == "NumberLiteral") { return "" + node.value }
        if (nodeType == "StringLiteral") { return "\"" + node.value + "\"" }
        if (nodeType == "Identifier") { return node.name }
        if (nodeType == "BinaryExpr") {
            return "(" + gen.expr(node.left) + " " + node.op + " " + gen.expr(node.right) + ")"
        }
        if (nodeType == "UnaryExpr") {
            return "(" + node.op + gen.expr(node.operand) + ")"
        }
        if (nodeType == "CallExpr") {
            var args = []
            foreach (arg in node.args) { args.push(gen.expr(arg)) }
            return gen.expr(node.callee) + "(" + array.join(args, ", ") + ")"
        }

        // Fall back to generator if exists
        if (hasProperty(generators, nodeType)) {
            var saved = output
            output = []
            generators[nodeType](node, gen)
            var result = array.join(output, "")
            output = saved
            return result
        }

        return "/* unknown: " + nodeType + " */"
    }

    return gen
}

// ============================================================================
// Preset: JavaScript code generator
// ============================================================================
var createJSGenerator = func() {
    var gen = create()

    gen.on("Program", func(node, g) {
        g.generateAll(node.body)
    })

    gen.on("VarDecl", func(node, g) {
        var init = ""
        if (node.init != null) { init = " = " + g.expr(node.init) }
        g.emit(node.kind + " " + node.name + init + ";")
    })

    gen.on("FuncDecl", func(node, g) {
        var params = array.join(node.params, ", ")
        g.emit("function " + node.name + "(" + params + ") {")
        g.pushIndent()
        g.generateAll(node.body)
        g.popIndent()
        g.emit("}")
    })

    gen.on("ReturnStmt", func(node, g) {
        if (node.value != null) { g.emit("return " + g.expr(node.value) + ";") }
        else { g.emit("return;") }
    })

    gen.on("IfStmt", func(node, g) {
        g.emit("if (" + g.expr(node.condition) + ") {")
        g.pushIndent()
        g.generateAll(node.consequent)
        g.popIndent()
        if (node.alternate != null && length(node.alternate) > 0) {
            g.emit("} else {")
            g.pushIndent()
            g.generateAll(node.alternate)
            g.popIndent()
        }
        g.emit("}")
    })

    gen.on("WhileStmt", func(node, g) {
        g.emit("while (" + g.expr(node.condition) + ") {")
        g.pushIndent()
        g.generateAll(node.body)
        g.popIndent()
        g.emit("}")
    })

    gen.on("ExprStmt", func(node, g) {
        g.emit(g.expr(node.expression) + ";")
    })

    gen.on("PrintStmt", func(node, g) {
        g.emit("console.log(" + g.expr(node.value) + ");")
    })

    return gen
}

// ============================================================================
// Preset: C code generator
// ============================================================================
var createCGenerator = func() {
    var gen = create()

    gen.on("Program", func(node, g) {
        g.emit("#include <stdio.h>")
        g.emit("#include <stdlib.h>")
        g.emitBlank()
        g.generateAll(node.body)
    })

    gen.on("FuncDecl", func(node, g) {
        var params = []
        foreach (p in node.params) { params.push("int " + p) }
        g.emit("int " + node.name + "(" + array.join(params, ", ") + ") {")
        g.pushIndent()
        g.generateAll(node.body)
        g.popIndent()
        g.emit("}")
        g.emitBlank()
    })

    gen.on("VarDecl", func(node, g) {
        var init = ""
        if (node.init != null) { init = " = " + g.expr(node.init) }
        g.emit("int " + node.name + init + ";")
    })

    gen.on("ReturnStmt", func(node, g) {
        if (node.value != null) { g.emit("return " + g.expr(node.value) + ";") }
        else { g.emit("return 0;") }
    })

    gen.on("IfStmt", func(node, g) {
        g.emit("if (" + g.expr(node.condition) + ") {")
        g.pushIndent()
        g.generateAll(node.consequent)
        g.popIndent()
        if (node.alternate != null && length(node.alternate) > 0) {
            g.emit("} else {")
            g.pushIndent()
            g.generateAll(node.alternate)
            g.popIndent()
        }
        g.emit("}")
    })

    gen.on("WhileStmt", func(node, g) {
        g.emit("while (" + g.expr(node.condition) + ") {")
        g.pushIndent()
        g.generateAll(node.body)
        g.popIndent()
        g.emit("}")
    })

    gen.on("ExprStmt", func(node, g) {
        g.emit(g.expr(node.expression) + ";")
    })

    gen.on("PrintStmt", func(node, g) {
        g.emit("printf(\"%d\\n\", " + g.expr(node.value) + ");")
    })

    return gen
}

// ============================================================================
// Preset: Assembly-like code generator
// ============================================================================
var createAsmGenerator = func() {
    var gen = create()
    var labelCount = 0

    gen.newLabel = func() {
        labelCount = labelCount + 1
        return "L" + labelCount
    }

    gen.on("Program", func(node, g) {
        g.emit("section .text")
        g.emit("global _start")
        g.emitBlank()
        g.generateAll(node.body)
    })

    gen.on("FuncDecl", func(node, g) {
        g.emit(node.name + ":")
        g.pushIndent()
        g.emit("push ebp")
        g.emit("mov ebp, esp")
        g.generateAll(node.body)
        g.emit("pop ebp")
        g.emit("ret")
        g.popIndent()
        g.emitBlank()
    })

    gen.on("ReturnStmt", func(node, g) {
        if (node.value != null) { g.emit("mov eax, " + g.expr(node.value)) }
        g.emit("pop ebp")
        g.emit("ret")
    })

    gen.on("ExprStmt", func(node, g) {
        g.emit("; expr: " + g.expr(node.expression))
    })

    return gen
}
