// ============================================================================
// Versscript Native Module — lexer
// Generic Lexer/Tokenizer — configurable token rules
// Create your own programming languages with custom tokenization
//
// Usage:
//   import lexer
//   var lex = lexer.create()
//   lex.addRule("NUMBER", lex.matchNumber())
//   var tokens = lex.tokenize("42 + 3")
// ============================================================================

<settings: commentMode=javascript>

// Create a new lexer with configurable rules
var create = func() {
    var rules = []
    var keywords = {}

    var lexer = {}

    // Add a token rule
    // name: token type name (e.g., "NUMBER", "STRING", "IDENT")
    // matchFunc: func(source, pos) -> { value, length } or null
    // ignore: if true, token is skipped (whitespace, comments)
    lexer.addRule = func(name, matchFunc, ignore) {
        if (ignore == null) { ignore = false }
        rules.push({ name: name, match: matchFunc, ignore: ignore })
    }

    // Add a keyword
    lexer.addKeyword = func(word, tokenType) {
        keywords[word] = tokenType
    }

    // Add multiple keywords
    lexer.addKeywords = func(wordList, tokenType) {
        foreach (w in wordList) {
            keywords[w] = tokenType
        }
    }

    // ---- Built-in match functions ----

    // Match a single character
    lexer.matchChar = func(ch) {
        return func(src, pos) {
            if (pos < length(src) && string.charAt(src, pos) == ch) {
                return { value: ch, length: 1 }
            }
            return null
        }
    }

    // Match an exact string
    lexer.matchString = func(str) {
        var len = length(str)
        return func(src, pos) {
            if (pos + len <= length(src) && string.substring(src, pos, pos + len) == str) {
                return { value: str, length: len }
            }
            return null
        }
    }

    // Match while predicate is true
    lexer.matchWhile = func(predicate) {
        return func(src, pos) {
            var start = pos
            while (pos < length(src) && predicate(string.charAt(src, pos))) {
                pos = pos + 1
            }
            if (pos > start) {
                return { value: string.substring(src, start, pos), length: pos - start }
            }
            return null
        }
    }

    // Character class helpers
    lexer.isDigit = func(ch) {
        var c = string.charCodeAt(ch, 0)
        return c >= 48 && c <= 57
    }

    lexer.isAlpha = func(ch) {
        var c = string.charCodeAt(ch, 0)
        return (c >= 65 && c <= 90) || (c >= 97 && c <= 122) || ch == "_"
    }

    lexer.isAlphaNum = func(ch) {
        return lexer.isDigit(ch) || lexer.isAlpha(ch)
    }

    lexer.isWhitespace = func(ch) {
        return ch == " " || ch == "\t" || ch == "\r" || ch == "\n"
    }

    // Match a number (integer or float)
    lexer.matchNumber = func() {
        return func(src, pos) {
            var start = pos
            var hasDot = false
            while (pos < length(src)) {
                var ch = string.charAt(src, pos)
                if (lexer.isDigit(ch)) { pos = pos + 1 }
                else if (ch == "." && !hasDot) { hasDot = true; pos = pos + 1 }
                else { break }
            }
            if (pos > start) {
                return { value: string.substring(src, start, pos), length: pos - start }
            }
            return null
        }
    }

    // Match a quoted string
    lexer.matchQuotedString = func(quote) {
        return func(src, pos) {
            if (pos >= length(src) || string.charAt(src, pos) != quote) { return null }
            var start = pos
            pos = pos + 1
            while (pos < length(src)) {
                var ch = string.charAt(src, pos)
                if (ch == "\\") { pos = pos + 2; continue }
                if (ch == quote) {
                    pos = pos + 1
                    return { value: string.substring(src, start, pos), length: pos - start }
                }
                pos = pos + 1
            }
            return { value: string.substring(src, start, pos), length: pos - start }
        }
    }

    // Match identifier (letter/underscore followed by alphanum)
    lexer.matchIdentifier = func() {
        return func(src, pos) {
            if (pos >= length(src) || !lexer.isAlpha(string.charAt(src, pos))) { return null }
            var start = pos
            while (pos < length(src) && lexer.isAlphaNum(string.charAt(src, pos))) {
                pos = pos + 1
            }
            return { value: string.substring(src, start, pos), length: pos - start }
        }
    }

    // Match single-line comment (e.g., // or #)
    lexer.matchLineComment = func(prefix) {
        return func(src, pos) {
            var plen = length(prefix)
            if (pos + plen > length(src)) { return null }
            if (string.substring(src, pos, pos + plen) != prefix) { return null }
            var start = pos
            while (pos < length(src) && string.charAt(src, pos) != "\n") { pos = pos + 1 }
            return { value: string.substring(src, start, pos), length: pos - start }
        }
    }

    // Match block comment (e.g., /* ... */)
    lexer.matchBlockComment = func(startStr, endStr) {
        return func(src, pos) {
            var slen = length(startStr)
            var elen = length(endStr)
            if (pos + slen > length(src)) { return null }
            if (string.substring(src, pos, pos + slen) != startStr) { return null }
            var start = pos
            pos = pos + slen
            while (pos + elen <= length(src)) {
                if (string.substring(src, pos, pos + elen) == endStr) {
                    pos = pos + elen
                    return { value: string.substring(src, start, pos), length: pos - start }
                }
                pos = pos + 1
            }
            return { value: string.substring(src, start, pos), length: pos - start }
        }
    }

    // ---- Tokenize ----
    lexer.tokenize = func(source) {
        var tokens = []
        var pos = 0
        var line = 1
        var col = 1

        while (pos < length(source)) {
            var matched = false

            for (var r = 0; r < length(rules); r = r + 1) {
                var rule = rules[r]
                var result = rule.match(source, pos)
                if (result != null) {
                    if (!rule.ignore) {
                        var tokenType = rule.name
                        if (tokenType == "IDENT" && hasProperty(keywords, result.value)) {
                            tokenType = keywords[result.value]
                        }
                        tokens.push({
                            type: tokenType,
                            value: result.value,
                            line: line,
                            col: col
                        })
                    }
                    for (var i = 0; i < result.length; i = i + 1) {
                        if (string.charAt(source, pos + i) == "\n") {
                            line = line + 1
                            col = 1
                        } else {
                            col = col + 1
                        }
                    }
                    pos = pos + result.length
                    matched = true
                    break
                }
            }

            if (!matched) {
                tokens.push({
                    type: "ERROR",
                    value: string.charAt(source, pos),
                    line: line,
                    col: col
                })
                pos = pos + 1
                col = col + 1
            }
        }

        tokens.push({ type: "EOF", value: "", line: line, col: col })
        return tokens
    }

    return lexer
}

// ---- Preset: create a C-like lexer ----
var createCLike = func() {
    var lex = create()

    lex.addRule("WS", lex.matchWhile(lex.isWhitespace), true)
    lex.addRule("COMMENT", lex.matchLineComment("//"), true)
    lex.addRule("BLOCK_COMMENT", lex.matchBlockComment("/*", "*/"), true)

    lex.addRule("NUMBER", lex.matchNumber())
    lex.addRule("STRING", lex.matchQuotedString("\""))
    lex.addRule("CHAR", lex.matchQuotedString("'"))

    lex.addRule("IDENT", lex.matchIdentifier())

    var ops = ["==", "!=", "<=", ">=", "&&", "||", "++", "--", "+=", "-=", "*=", "/=", "->", "<<", ">>"]
    foreach (op in ops) {
        lex.addRule("OP", lex.matchString(op))
    }

    var singles = ["+", "-", "*", "/", "%", "=", "<", ">", "!", "&", "|", "^", "~",
                   "(", ")", "{", "}", "[", "]", ";", ",", ".", ":", "?", "#"]
    foreach (ch in singles) {
        lex.addRule("OP", lex.matchChar(ch))
    }

    lex.addKeywords(["if", "else", "while", "for", "do", "return", "break", "continue",
                     "switch", "case", "default", "struct", "enum", "typedef",
                     "int", "float", "double", "char", "void", "const", "static",
                     "extern", "sizeof", "true", "false", "null"], "KEYWORD")

    return lex
}

// ---- Preset: create a simple scripting language lexer ----
var createScripting = func() {
    var lex = create()

    lex.addRule("WS", lex.matchWhile(lex.isWhitespace), true)
    lex.addRule("COMMENT", lex.matchLineComment("#"), true)
    lex.addRule("NUMBER", lex.matchNumber())
    lex.addRule("STRING", lex.matchQuotedString("\""))
    lex.addRule("STRING", lex.matchQuotedString("'"))
    lex.addRule("IDENT", lex.matchIdentifier())

    var ops = ["==", "!=", "<=", ">=", "&&", "||", "+=", "-=", "=>"]
    foreach (op in ops) { lex.addRule("OP", lex.matchString(op)) }

    var singles = ["+", "-", "*", "/", "%", "=", "<", ">", "!", "(", ")", "{", "}", "[", "]", ";", ",", ".", ":"]
    foreach (ch in singles) { lex.addRule("OP", lex.matchChar(ch)) }

    lex.addKeywords(["var", "let", "const", "func", "return", "if", "else", "while",
                     "for", "foreach", "in", "class", "new", "true", "false", "null",
                     "import", "export", "try", "catch", "throw"], "KEYWORD")

    return lex
}
