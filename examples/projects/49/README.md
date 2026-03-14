# Project 49: Mini Compiler

A complete mini compiler written in Versscript: tokenizer → parser → AST → evaluator + bytecode compiler.

## What You'll Learn

- Compiler architecture (front-end to back-end)
- Lexical analysis (tokenization)
- Recursive descent parsing
- Abstract Syntax Tree (AST) construction
- Tree-walking interpretation
- Stack-based bytecode compilation

## How It Works

### Step 1: Tokenizer
Scans source code character by character, producing tokens: `NUMBER`, `STRING`, `IDENT`, `KEYWORD`, `OP`, `EOF`. Handles multi-character operators (`==`, `!=`, `<=`, `>=`).

### Step 2: Parser (Recursive Descent)
Implements operator precedence:
1. Comparison (`==`, `!=`, `<`, `>`)
2. Addition/Subtraction (`+`, `-`)
3. Multiplication/Division (`*`, `/`, `%`)
4. Unary (`-`)
5. Primary (numbers, strings, identifiers, parenthesized expressions)

### Step 3: AST
Produces nodes like `BinaryOp`, `LetStatement`, `PrintStatement`, `WhileStatement`, `Assignment`, forming a tree representation of the program.

### Step 4: Evaluator
Tree-walking interpreter that recursively evaluates AST nodes, maintaining an environment (variable scope).

### Step 5: Bytecode Compiler
Translates AST to stack-based instructions: `PUSH`, `LOAD`, `STORE`, `ADD`, `SUB`, `MUL`, `DIV`, `PRINT`, `HALT`.

## Language Syntax

```
let x = 10;
let y = x * 2 + 5;
print y;

while (x > 0) {
    print x;
    x = x - 1;
}
```

## Commands

| Command | Description |
|---------|-------------|
| `run <code>` | Execute code directly |
| `tokens <code>` | Show tokenizer output |
| `ast <code>` | Show parsed AST (JSON) |
| `compile <code>` | Show stack-based bytecode |
| `env` | Show current variables |
| `demo` | Run demo program with output + bytecode |

## Modules Used

- **string** — Character scanning, string operations
- **math** — Numeric operations
- **json** — AST pretty-printing

## Challenge

- Add function definitions and calls
- Add if/else statements
- Add a bytecode virtual machine to execute compiled code
