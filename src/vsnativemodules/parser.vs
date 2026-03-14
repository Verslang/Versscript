// ============================================================================
// Versscript Native Module — parser
// Generic Recursive Descent + Pratt Parser
// Build custom parsers for your own programming languages
//
// Usage:
//   import parser
//   var p = parser.create(tokens)
//   var tok = p.advance()
//
//   // Or use Pratt parser for expressions:
//   var p = parser.createPratt(tokens)
//   p.binary("+", 60)
//   var ast = p.parseExpression()
// ============================================================================

<settings: commentMode=javascript>

// Create a parser from a token stream
var create = func(tokens) {
    var pos = 0
    var parser = {}

    parser.peek = func() {
        if (pos < length(tokens)) { return tokens[pos] }
        return { type: "EOF", value: "", line: 0, col: 0 }
    }

    parser.advance = func() {
        var tok = parser.peek()
        pos = pos + 1
        return tok
    }

    parser.expect = func(type, value) {
        var tok = parser.peek()
        if (tok.type != type) {
            throw "Parse error at line " + tok.line + ":" + tok.col + ": expected " + type + " but got " + tok.type + " '" + tok.value + "'"
        }
        if (value != null && tok.value != value) {
            throw "Parse error at line " + tok.line + ":" + tok.col + ": expected '" + value + "' but got '" + tok.value + "'"
        }
        return parser.advance()
    }

    parser.match = func(type, value) {
        var tok = parser.peek()
        if (tok.type != type) { return false }
        if (value != null && tok.value != value) { return false }
        return true
    }

    parser.consume = func(type, value) {
        if (parser.match(type, value)) { return parser.advance() }
        return null
    }

    parser.isAtEnd = func() {
        return parser.peek().type == "EOF"
    }

    parser.position = func() { return pos }
    parser.setPosition = func(p) { pos = p }

    // AST node constructor
    parser.node = func(type, props) {
        var n = { type: type }
        if (props != null) {
            foreach (key in keys(props)) {
                n[key] = props[key]
            }
        }
        var tok = parser.peek()
        n.line = tok.line
        n.col = tok.col
        return n
    }

    parser.error = func(msg) {
        var tok = parser.peek()
        throw "Parse error at line " + tok.line + ":" + tok.col + ": " + msg
    }

    return parser
}

// ============================================================================
// Pratt Parser — operator precedence parsing framework
// ============================================================================
var createPratt = func(tokens) {
    var parser = create(tokens)
    var prefixParsers = {}
    var infixParsers = {}

    // Register a prefix operator/expression
    parser.prefix = func(tokenValue, parseFn) {
        prefixParsers[tokenValue] = parseFn
    }

    // Register an infix operator
    parser.infix = func(tokenValue, precedence, parseFn) {
        infixParsers[tokenValue] = { precedence: precedence, parse: parseFn }
    }

    // Register a simple binary operator (left-associative)
    parser.binary = func(tokenValue, precedence) {
        parser.infix(tokenValue, precedence, func(left, tok) {
            var right = parser.parseExpression(precedence)
            return parser.node("BinaryExpr", { op: tok.value, left: left, right: right })
        })
    }

    // Register a right-associative binary operator
    parser.binaryRight = func(tokenValue, precedence) {
        parser.infix(tokenValue, precedence, func(left, tok) {
            var right = parser.parseExpression(precedence - 1)
            return parser.node("BinaryExpr", { op: tok.value, left: left, right: right })
        })
    }

    // Register a prefix unary operator
    parser.unary = func(tokenValue, precedence) {
        parser.prefix(tokenValue, func(tok) {
            var operand = parser.parseExpression(precedence)
            return parser.node("UnaryExpr", { op: tok.value, operand: operand })
        })
    }

    // Get precedence of current infix operator
    parser.getPrecedence = func() {
        var tok = parser.peek()
        if (hasProperty(infixParsers, tok.value)) {
            return infixParsers[tok.value].precedence
        }
        return 0
    }

    // Parse an expression with precedence climbing
    parser.parseExpression = func(minPrecedence) {
        if (minPrecedence == null) { minPrecedence = 0 }

        var tok = parser.advance()
        var key = tok.value

        // Also try by type for literals
        if (!hasProperty(prefixParsers, key)) { key = tok.type }
        if (!hasProperty(prefixParsers, key)) {
            throw "Parse error at line " + tok.line + ": unexpected '" + tok.value + "'"
        }

        var left = prefixParsers[key](tok)

        while (parser.getPrecedence() > minPrecedence) {
            tok = parser.advance()
            var infixParser = infixParsers[tok.value]
            left = infixParser.parse(left, tok)
        }

        return left
    }

    return parser
}

// ============================================================================
// Helper: Simple expression parser preset (numbers, strings, basic ops)
// ============================================================================
var createExpressionParser = func(tokens) {
    var p = createPratt(tokens)

    // Literals
    p.prefix("NUMBER", func(tok) {
        return p.node("NumberLiteral", { value: toNumber(tok.value) })
    })
    p.prefix("STRING", func(tok) {
        var s = string.substring(tok.value, 1, length(tok.value) - 1)
        return p.node("StringLiteral", { value: s })
    })
    p.prefix("IDENT", func(tok) {
        return p.node("Identifier", { name: tok.value })
    })

    // Grouping
    p.prefix("(", func(tok) {
        var expr = p.parseExpression(0)
        p.expect("OP", ")")
        return expr
    })

    // Prefix operators
    p.unary("-", 90)
    p.unary("!", 90)

    // Binary operators with precedence
    p.binary("*", 70)
    p.binary("/", 70)
    p.binary("%", 70)
    p.binary("+", 60)
    p.binary("-", 60)
    p.binary("<", 50)
    p.binary(">", 50)
    p.binary("<=", 50)
    p.binary(">=", 50)
    p.binary("==", 40)
    p.binary("!=", 40)
    p.binary("&&", 30)
    p.binary("||", 20)
    p.binaryRight("=", 10)

    return p
}
