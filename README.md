<p align="center">
  <img src="vscode-extension/icon.png" alt="Versscript Logo" width="120" />
</p>

<h1 align="center">Versscript</h1>

<p align="center">
  <strong>A modern, expressive scripting language built in C++20</strong><br/>
  Classes &bull; Modules &bull; Discord Bots &bull; GUI Apps &bull; HTTP Servers &bull; Built-in Debugger
</p>

<p align="center">
  <a href="#installation">Installation</a> &bull;
  <a href="#quick-start">Quick Start</a> &bull;
  <a href="#language-reference">Language Reference</a> &bull;
  <a href="#modules">Modules</a> &bull;
  <a href="#discord-module">Discord</a> &bull;
  <a href="#vs-code-extension">VS Code</a>
</p>

---

## Table of Contents

- [Overview](#overview)
- [Features at a Glance](#features-at-a-glance)
- [Installation](#installation)
  - [Windows](#windows)
  - [macOS](#macos)
  - [Linux](#linux)
  - [Building from Source](#building-from-source)
- [Quick Start](#quick-start)
- [CLI Reference](#cli-reference)
  - [Running Scripts](#running-scripts)
  - [Compiling](#compiling)
  - [Obfuscating](#obfuscating)
  - [REPL](#repl)
  - [Project Management](#project-management)
  - [Global Flags](#global-flags)
- [Language Reference](#language-reference)
  - [Variables & Constants](#variables--constants)
  - [Data Types](#data-types)
  - [Operators](#operators)
  - [Control Flow](#control-flow)
  - [Functions](#functions)
  - [Classes & OOP](#classes--oop)
  - [Modules & Imports](#modules--imports)
  - [Enumerations](#enumerations)
  - [Error Handling](#error-handling)
  - [Comments](#comments)
  - [Settings & Configuration](#settings--configuration)
  - [Permissions System](#permissions-system)
- [Built-in Functions](#built-in-functions)
  - [I/O Functions](#io-functions)
  - [Type Conversion](#type-conversion)
  - [String Functions (Standalone)](#string-functions-standalone)
  - [Utility Functions](#utility-functions)
- [Namespaces & Objects](#namespaces--objects)
  - [math](#math-namespace)
  - [string](#string-namespace)
  - [json](#json-namespace)
  - [array](#array-namespace)
  - [hashmap](#hashmap-namespace)
  - [object](#object-namespace)
  - [date](#date-namespace)
  - [sys](#sys-namespace)
  - [fs](#fs-namespace)
  - [random](#random-namespace)
  - [log](#log-namespace)
  - [ram](#ram-namespace)
  - [regex](#regex-namespace)
  - [encoding](#encoding-namespace)
  - [thread](#thread-namespace)
  - [code](#code-namespace)
- [Modules](#modules)
  - [file](#file-module)
  - [time / datetime / clock](#time-module)
  - [http / client](#http-module)
  - [server](#server-module)
  - [crypto / crypt](#crypto-module)
  - [env](#env-module)
  - [path](#path-module)
  - [os / system](#os-module)
  - [process](#process-module)
  - [regex / re](#regex-module)
  - [db](#db-module)
  - [csv](#csv-module)
  - [html](#html-module)
  - [xml / yaml / toml / markdown](#data-format-modules)
  - [template / tmpl](#template-module)
  - [validate / validator](#validate-module)
  - [uuid](#uuid-module)
  - [base64 / hex / url / color](#encoding-modules)
  - [assert / test](#assert-module)
  - [event / events / emitter](#event-module)
  - [config / cfg / ini](#config-module)
  - [settings](#settings-module)
  - [cache](#cache-module)
  - [semver](#semver-module)
  - [mime](#mime-module)
  - [hash](#hash-module)
  - [jwt](#jwt-module)
  - [router / middleware / cors / session](#web-framework-modules)
  - [Data Structures](#data-structure-modules)
  - [str / text](#str-module)
  - [ansi / chalk / colors](#ansi-module)
  - [table](#table-module)
  - [args / cli](#args-module)
  - [console](#console-module)
  - [convert / cast](#convert-module)
  - [fmt / format](#fmt-module)
  - [shell / exec / cmd](#shell-module)
  - [input / keyboard / io](#input-module)
  - [async / promise](#async-module)
  - [buffer / stream](#buffer-module)
  - [websocket / ws](#websocket-module)
  - [scheduler / timer](#scheduler-module)
  - [signal / pipe / pipeline](#signal-module)
  - [debug / inspect](#debug-module)
  - [perf / performance / benchmark](#perf-module)
  - [progress](#progress-module)
  - [diff](#diff-module)
  - [compress / zip](#compress-module)
  - [cron](#cron-module)
  - [i18n / locale](#i18n-module)
  - [image / audio / notification](#media-modules)
  - [iter / collections / functional / linq](#iter-module)
  - [state / fsm / statemachine](#state-machine-module)
  - [rx / observable / reactive](#reactive-module)
  - [geometry / physics / chemistry / units](#science-modules)
  - [sql](#sql-module)
  - [matrix / linalg / vec](#linear-algebra-modules)
  - [window](#window-module)
- [Discord Module](#discord-module)
  - [Getting Started](#discord-getting-started)
  - [Client](#discord-client)
  - [Events](#discord-events)
  - [Message Object](#discord-message-object)
  - [Interaction Object](#discord-interaction-object)
  - [Slash Commands](#discord-slash-commands)
  - [SlashCommandBuilder](#discord-slashcommandbuilder)
  - [Embeds](#discord-embeds)
  - [REST API Functions](#discord-rest-api)
  - [Constants](#discord-constants)
  - [Utility Functions](#discord-utility-functions)
  - [Webhooks](#discord-webhooks)
  - [Full Bot Example](#discord-full-bot-example)
- [Compiler](#compiler)
- [Obfuscator](#obfuscator)
- [Debugger](#debugger)
- [Memory Manager](#memory-manager)
- [Security & Sandbox](#security--sandbox)
- [Instance Manager](#instance-manager)
- [VS Code Extension](#vs-code-extension)
- [Configuration Files](#configuration-files)
- [Examples](#examples)
- [Project Structure](#project-structure)
- [Building from Source](#building-from-source-1)
- [Contributing](#contributing)
- [License](#license)

---

## Overview

**Versscript** is a dynamically-typed, multi-paradigm scripting language built from scratch in C++20. It supports object-oriented programming with classes and inheritance, functional programming with closures and lambdas, and comes with 60+ built-in modules covering everything from cryptography to Discord bot development.

Versscript compiles to native executables, includes a full DAP-compatible debugger, ships with a VS Code extension for syntax highlighting and IntelliSense, and provides a native Windows installer.

**Created by [Lonidev](https://github.com/Verslang)**

---

## What's new in 2.0

- **Settings are optional.** A script without a `<settings:>` block runs with safe defaults and prints one warning. The comment style is detected automatically (`//`, `#`, `-- `, `§`). Unknown or misspelled settings produce a warning with a suggestion. `-nowarn` silences warnings and `--werror` turns them into errors. Settings can also be written as a multi-line `<settings:> ... </settings:>` block.
- **Debugging**: `--debug` (settings summary, stack traces, timing), `--trace`, `--time`, `--step` (the vsdb step debugger), `--break=file:line`, plus the builtins `debug()`, `stacktrace()` and `breakpoint()`. Errors show the file, line, the source line and a caret.
- **Testing**: `verss test [dir]` runs every script in `tests/smoke` and checks `// expect-output:` / `// expect-exit:` comments. Inside scripts you can use `test(name, fn)`, `assertEqual` and `assertThrows`.
- **Language**: arrow lambdas `(x) => x * 2`, default parameters, `...rest` parameters, compound assignment on members and indexes (`a[i] += 1`, `%=`), `forever { }`, `func init` constructors, method chains across lines, keywords usable as names, and `"${var}"` interpolation.
- **Builtins**: `Math`, `JSON`, `String`, `Regex`, `File` globals. The array helpers `push`, `pop`, `shift`, `unshift`, `reverse`, `sort`, `slice` and `includes`, and `split(s, "")` splits into characters.
- **Mixed `.vtile` files**: `versscript { }` and `verslang { }` blocks in one file. The Verslang part is compiled to a DLL with `verslang`, then the script runs.
- **Faster**: control flow without exceptions, cached literals, opcode-dispatched operators and lazily allocated objects (a typical benchmark went from 1.12 s to 0.27 s).
- **Fixed**: empty patterns in `split`, `replace`, `count` and templates used to loop forever and could use up all memory.
- **Documentation**: a rewritten manual in [`docs/`](docs/index.md) where every example is run by `tools/doctest.ps1` (124 pass). Read it as a local site with `verss module docs:verss` (http://localhost:4412).
- **Modules as commands**: `verss module author:name [args]` runs an installed module's `main`; `verss module list` shows them.
- **Permissions fixed**: dotted names (`allow file.read`) no longer grant the whole parent, and `deny` works, also for a child of an allowed parent. Running programs (`process.exec`), the `http` client (`net.http`) and `cpp.load` (`cpp`) are now gated too.
- **Strict mode**: `--strict` or `strictMode=true` makes assigning to an undeclared variable an error. `functions=immutable` is enforced.

---

## Features at a Glance

| Category | Highlights |
|---|---|
| **Language** | Dynamic typing, classes, inheritance, closures, enums, modules, try/catch |
| **Standard Library** | 500+ built-in functions across 60+ modules |
| **Math** | 58+ functions: trig, linear algebra, statistics, calculus, number theory |
| **Networking** | HTTP client/server, WebSocket, Discord bots |
| **File I/O** | Full filesystem access, CSV, JSON, XML, YAML, TOML, Markdown |
| **Crypto** | SHA-256, MD5, HMAC, AES encrypt/decrypt, UUID |
| **GUI** | Native Win32 windows with HTML/CSS/JS rendering |
| **Database** | Built-in key-value database |
| **CLI** | Run, compile, obfuscate, REPL, debugger, project init |
| **Compiler** | Compile to standalone native executables |
| **Obfuscator** | Variable renaming, string encoding, dead code insertion |
| **Debugger** | DAP protocol, breakpoints, step-through, variable inspection |
| **VS Code** | Syntax highlighting, snippets, integrated debugging, custom icons |
| **Permissions** | Fine-grained permission system for file, network, process access |
| **Security** | Sandbox with resource limits and access restrictions |
| **Cross-platform** | Windows, macOS, Linux |

---

## Installation

### Windows

Download and run the installer:

```
VersscriptSetup.exe
```

Or use the batch script:

```batch
install-windows.bat
```

This adds `verss` to your system PATH.

### macOS

```bash
chmod +x install-mac.sh
./install-mac.sh
```

### Linux

```bash
chmod +x install-linux.sh
./install-linux.sh
```

### Building from Source

Requires a C++20 compiler (MSVC, GCC 10+, Clang 12+).

**Windows (MSVC):**

```powershell
# Using CMake
mkdir build && cd build
cmake ..
cmake --build . --config Release

# Or directly with cl.exe
cl /std:c++20 /EHsc /I src src/main.cpp src/lexer/lexer.cpp ^
   src/parser/parser.cpp src/runtime/runtime.cpp ^
   src/runtime/environment.cpp src/runtime/value.cpp ^
   src/builtins/builtins.cpp src/modules/module_loader.cpp ^
   src/modules/extended_modules.cpp src/memory/memory_manager.cpp ^
   src/permissions/permissions.cpp src/security/sandbox.cpp ^
   src/instances/instance_manager.cpp src/compiler/compiler.cpp ^
   src/debugger/debugger.cpp ^
   /Fe:build/verss.exe ws2_32.lib bcrypt.lib psapi.lib ^
   user32.lib gdi32.lib shell32.lib
```

**Linux / macOS:**

```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

---

## Quick Start

### Hello World

```versscript
// hello.vs
println("Hello, World!")
```

```bash
verss run hello.vs
```

### Variables and Math

```versscript
var name = "Versscript"
var version = 1.0
const AUTHOR = "Lonidev"

var a = 42
var b = 13
println(a + " + " + b + " = " + (a + b))    // 42 + 13 = 55
println(a + " ** 2 = " + (a ** 2))            // 42 ** 2 = 1764
```

### Arrays and Loops

```versscript
var fruits = ["apple", "banana", "cherry", "date"]
println("Fruits: " + fruits.join(", "))

fruits.push("elderberry")

for (var i = 0; i < fruits.length(); i = i + 1) {
    println("  " + (i + 1) + ". " + fruits[i])
}

foreach (fruit in fruits) {
    println("  - " + fruit)
}
```

### Functions

```versscript
func fibonacci(n) {
    if (n <= 1) return n
    return fibonacci(n - 1) + fibonacci(n - 2)
}

func factorial(n) {
    if (n <= 1) return 1
    return n * factorial(n - 1)
}

println("fibonacci(10) = " + fibonacci(10))    // 55
println("factorial(10) = " + factorial(10))     // 3628800
```

### Classes

```versscript
class Animal {
    func constructor(name, sound) {
        this.name = name
        this.sound = sound
    }

    func speak() {
        return this.name + " says " + this.sound + "!"
    }
}

class Dog extends Animal {
    func constructor(name) {
        super.constructor(name, "Woof")
        this.tricks = []
    }

    func learn(trick) {
        this.tricks.push(trick)
    }

    func showTricks() {
        return this.name + " knows: " + this.tricks.join(", ")
    }
}

var dog = new Dog("Rex")
println(dog.speak())             // Rex says Woof!
dog.learn("sit")
dog.learn("shake")
println(dog.showTricks())        // Rex knows: sit, shake
```

### Lambdas and Functional Programming

```versscript
var numbers = [5, 2, 8, 1, 9, 3, 7, 4, 6]

var doubled = numbers.map(func(x) { return x * 2 })
var evens = numbers.filter(func(x) { return x % 2 == 0 })
var sum = numbers.reduce(func(acc, x) { return acc + x }, 0)

println("Doubled: " + doubled.join(", "))   // 10, 4, 16, 2, 18, 6, 14, 8, 12
println("Evens: " + evens.join(", "))       // 2, 8, 4, 6
println("Sum: " + sum)                      // 45
```

### Objects

```versscript
var person = {
    name: "Alice",
    age: 30,
    greet: func() {
        return "Hi, I'm " + this.name
    }
}

println(person.greet())                   // Hi, I'm Alice
println(person["name"])                   // Alice
```

### HashMaps

```versscript
var config = HashMap()
config.set("theme", "dark")
config.set("language", "en")
config.set("fontSize", 14)

println(config.get("theme"))    // dark
println(config.size())          // 3
```

### Error Handling

```versscript
try {
    var result = 10 / 0
} catch (e) {
    println("Caught: " + e)
}

try {
    throw "Custom error message"
} catch (e) {
    println("Error: " + e)
} finally {
    println("Cleanup done")
}
```

### Modules

```versscript
import crypto
import time
import http

var hash = crypto.sha256("Hello!")
println("SHA-256: " + hash)

println("Time: " + time.datetime())

var resp = http.get("https://httpbin.org/ip")
println("Response: " + resp)
```

### HTTP Server

```versscript
import server

var app = server.create(3000)

server.route(app, "GET", "/", func(req) {
    return { status: 200, body: "Welcome to Versscript!" }
})

server.route(app, "GET", "/api/users", func(req) {
    var users = [
        { name: "Alice", age: 30 },
        { name: "Bob", age: 25 }
    ]
    return { status: 200, body: json.stringify(users) }
})

server.listen(app)
println("Server running on http://localhost:3000")
```

### GUI Application

```versscript
import window

var win = window.create({
    title: "Calculator",
    width: 400,
    height: 500,
    mode: "html"
})

var html = "<!DOCTYPE html>
<html>
<head>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body { background: #1a1a2e; font-family: 'Segoe UI', sans-serif; }
        .display {
            width: 100%; padding: 20px; font-size: 36px;
            text-align: right; background: #16213e;
            color: #e94560; height: 80px;
        }
        .buttons { display: grid; grid-template-columns: repeat(4, 1fr); gap: 2px; }
        button {
            padding: 20px; font-size: 20px; border: none;
            background: #0f3460; color: white; cursor: pointer;
        }
        button:hover { background: #533483; }
        .operator { background: #e94560; }
        .operator:hover { background: #c73e54; }
        .equals { background: #533483; grid-column: span 2; }
    </style>
</head>
<body>
    <div class='display' id='display'>0</div>
    <div class='buttons'>
        <button onclick='clear_display()'>C</button>
        <button onclick='appendToDisplay(\"(\")' >(</button>
        <button onclick='appendToDisplay(\")\")' >)</button>
        <button class='operator' onclick='appendToDisplay(\"/\")'>/</button>
        <button onclick='appendToDisplay(\"7\")'>7</button>
        <button onclick='appendToDisplay(\"8\")'>8</button>
        <button onclick='appendToDisplay(\"9\")'>9</button>
        <button class='operator' onclick='appendToDisplay(\"*\")'>*</button>
        <button onclick='appendToDisplay(\"4\")'>4</button>
        <button onclick='appendToDisplay(\"5\")'>5</button>
        <button onclick='appendToDisplay(\"6\")'>6</button>
        <button class='operator' onclick='appendToDisplay(\"-\")'>-</button>
        <button onclick='appendToDisplay(\"1\")'>1</button>
        <button onclick='appendToDisplay(\"2\")'>2</button>
        <button onclick='appendToDisplay(\"3\")'>3</button>
        <button class='operator' onclick='appendToDisplay(\"+\")'>+</button>
        <button onclick='appendToDisplay(\"0\")'>0</button>
        <button onclick='appendToDisplay(\".\")'>.</button>
        <button class='equals' onclick='calculate()'>=</button>
    </div>
    <script>
        var display = document.getElementById('display');
        var currentInput = '0';
        function appendToDisplay(val) {
            if (currentInput === '0' && val !== '.') currentInput = '';
            currentInput += val;
            display.textContent = currentInput;
        }
        function clear_display() {
            currentInput = '0';
            display.textContent = '0';
        }
        function calculate() {
            try { currentInput = String(eval(currentInput)); }
            catch(e) { currentInput = 'Error'; }
            display.textContent = currentInput;
        }
    </script>
</body>
</html>"

window.setContent(win, html)
window.show(win)
```

### Database Operations

```versscript
import db

// Store user data
var users = [
    { name: "Alice", email: "alice@example.com", age: 30 },
    { name: "Bob", email: "bob@example.com", age: 25 },
    { name: "Charlie", email: "charlie@example.com", age: 35 }
]

foreach (user in users) {
    var key = "user:" + user.name
    db.set(key, json.stringify(user))
    println("Stored: " + key)
}

// Retrieve
var alice = json.parse(db.get("user:Alice"))
println(alice.name + " - " + alice.email)    // Alice - alice@example.com

// Check existence
println(db.has("user:Alice"))     // true
println(db.has("user:Unknown"))   // false
```

### Cryptography

```versscript
import crypto

// Hashing
var password = "my_secret_password"
var hash = crypto.sha256(password)
println("SHA-256: " + hash)

var md5Hash = crypto.md5(password)
println("MD5: " + md5Hash)

// HMAC
var signature = crypto.hmac("important data", "secret_key")
println("HMAC: " + signature)

// Encryption / Decryption
var message = "This is classified information"
var key = "encryption-key-123"

var encrypted = crypto.encrypt(message, key)
println("Encrypted: " + encrypted)

var decrypted = crypto.decrypt(encrypted, key)
println("Decrypted: " + decrypted)    // This is classified information

// UUID generation
var id = crypto.uuid()
println("UUID: " + id)

// Random bytes
var bytes = crypto.randomBytes(32)
println("Random bytes: " + bytes)
```

### Discord Bot

```versscript
<settings: commentMode=javascript>
Permissions: allow net

import discord
import env

env.load()
var token = env.get("DISCORD_TOKEN")

var client = discord.Client({
    intents: discord.Intents.Guilds
           + discord.Intents.GuildMessages
           + discord.Intents.MessageContent
})

client.on("ready", func(bot) {
    println("✅ Bot online as " + bot.user.username)
})

client.on("messageCreate", func(msg) {
    if (msg.author.bot) return null

    if (msg.content == "!hello") {
        msg.reply("Hello, " + msg.author.username + "! 👋")
    }
    if (msg.content == "!embed") {
        var embed = discord.Embed()
            .setTitle("Bot Info")
            .setDescription("I'm a Versscript bot!")
            .setColor(0x5865F2)
            .addField("Language", "Versscript", true)
            .addField("Version", "1.0", true)
        msg.channel.send(json.stringify({ embeds: [embed] }))
    }
})

client.login(token)
```

---

## CLI Reference

### Running Scripts

```bash
verss run script.vs              # Execute a script
verss run script.vs --dev        # Developer mode (all permissions)
verss run script                 # Run a project script (from versscript.vconf)
```

### Compiling

```bash
verss compile input.vs -o output         # Compile to executable
verss compile input.vs --independent     # Standalone (bundles runtime)
verss compile input.vs --dependent       # Requires verss in PATH
verss compile input.vs --no-window       # Hide console (GUI apps)
```

### Obfuscating

```bash
verss obfuscate input.vs -o output.vs           # Obfuscate source
verss obfuscate input.vs --no-rename             # Keep variable names
verss obfuscate input.vs --no-strings            # Don't encode strings
verss obfuscate input.vs --no-deadcode           # Don't insert dead code
```

### REPL

```bash
verss repl
```

Interactive commands:
- `exit` / `quit` — Exit the REPL
- `help` — Show help
- `clear` — Clear screen
- `.load <file>` — Load and execute a file

### Project Management

```bash
verss init                         # Initialize a new project
verss install @author:module       # Install a community module
verss check script.vs              # Syntax check
verss fmt script.vs                # Format code
verss version                      # Show version
verss help                         # Show help
```

### Global Flags

| Flag | Description |
|---|---|
| `--dev` | Developer mode — grants all permissions |
| `--debug` | Enable debug output |
| `--comment-mode <mode>` | Set comment style (javascript, python, lua, etc.) |
| `-O0` to `-O3` | Optimization level |
| `-key:value` | Override settings (e.g., `-ram:4096mb`) |

---

## Language Reference

### Variables & Constants

```versscript
var x = 42              // Mutable variable
let y = 3.14            // Alias for var
const MAX = 100         // Constant (cannot be reassigned)
```

### Data Types

| Type | Example | Description |
|---|---|---|
| Integer | `42` | 64-bit signed integer |
| Float | `3.14` | 64-bit double-precision float |
| String | `"hello"` | UTF-8 string |
| Boolean | `true`, `false` | Boolean values |
| Null | `null` | Null/absent value |
| Array | `[1, 2, 3]` | Dynamic array |
| Object | `{ key: "value" }` | Key-value map |
| HashMap | `HashMap()` | Hash map data structure |
| Function | `func(x) { x * 2 }` | First-class function |
| Varcode | `varcode { ... }` | Executable code block |

### Operators

**Arithmetic:**

| Operator | Description | Example |
|---|---|---|
| `+` | Addition | `5 + 3` → `8` |
| `-` | Subtraction | `5 - 3` → `2` |
| `*` | Multiplication | `5 * 3` → `15` |
| `/` | Division | `10 / 3` → `3.333` |
| `%` | Modulo | `10 % 3` → `1` |
| `**` | Power | `2 ** 10` → `1024` |

**Comparison:**

| Operator | Description |
|---|---|
| `==` | Equal |
| `!=` | Not equal |
| `<` | Less than |
| `>` | Greater than |
| `<=` | Less or equal |
| `>=` | Greater or equal |

**Logical:**

| Operator | Description |
|---|---|
| `and` / `&&` | Logical AND |
| `or` / `\|\|` | Logical OR |
| `not` / `!` | Logical NOT |

**Bitwise:**

| Operator | Description |
|---|---|
| `&` | Bitwise AND |
| `\|` | Bitwise OR |
| `^` | Bitwise XOR |
| `~` | Bitwise NOT |
| `<<` | Left shift |
| `>>` | Right shift |

**Assignment:**

| Operator | Description |
|---|---|
| `=` | Assign |
| `+=` | Add and assign |
| `-=` | Subtract and assign |
| `*=` | Multiply and assign |
| `/=` | Divide and assign |

**Other:**

| Operator | Description |
|---|---|
| `..` | Spread |
| `=>` | Arrow function |
| `? :` | Ternary conditional |
| `??` | Null coalescing |

### Control Flow

**if / elseif / else:**

```versscript
if (score >= 90) {
    println("A")
} elseif (score >= 80) {
    println("B")
} elseif (score >= 70) {
    println("C")
} else {
    println("F")
}
```

**while:**

```versscript
var i = 0
while (i < 10) {
    println(i)
    i = i + 1
}
```

**for:**

```versscript
for (var i = 0; i < 10; i = i + 1) {
    println(i)
}
```

**foreach:**

```versscript
var items = ["one", "two", "three"]
foreach (item in items) {
    println(item)
}
```

**forever:**

```versscript
forever {
    var input = readLine()
    if (input == "quit") {
        break
    }
    println("You said: " + input)
}
```

**switch / case / default:**

```versscript
switch (color) {
    case "red":
        println("Stop")
        break
    case "yellow":
        println("Caution")
        break
    case "green":
        println("Go")
        break
    default:
        println("Unknown color")
}
```

**break / continue:**

```versscript
for (var i = 0; i < 100; i = i + 1) {
    if (i % 2 == 0) continue    // Skip even numbers
    if (i > 20) break           // Stop at 20
    println(i)
}
```

### Functions

```versscript
// Standard function declaration
func add(a, b) {
    return a + b
}

// Also supported with "function" keyword
function multiply(a, b) {
    return a * b
}

// Arrow functions
const double = (x) => x * 2

// Lambdas (anonymous functions)
var greet = func(name) {
    return "Hello, " + name + "!"
}

// Functions are first-class values
var operations = [
    func(a, b) { return a + b },
    func(a, b) { return a - b },
    func(a, b) { return a * b }
]

// Closures
func makeCounter() {
    var count = 0
    return func() {
        count = count + 1
        return count
    }
}

var counter = makeCounter()
println(counter())    // 1
println(counter())    // 2
println(counter())    // 3
```

### Classes & OOP

```versscript
class Shape {
    func constructor(type) {
        this.type = type
    }

    func describe() {
        return "I am a " + this.type
    }
}

class Circle extends Shape {
    func constructor(radius) {
        super.constructor("circle")
        this.radius = radius
    }

    func area() {
        return math.PI * this.radius * this.radius
    }

    func circumference() {
        return 2 * math.PI * this.radius
    }
}

class Rectangle extends Shape {
    func constructor(width, height) {
        super.constructor("rectangle")
        this.width = width
        this.height = height
    }

    func area() {
        return this.width * this.height
    }

    func perimeter() {
        return 2 * (this.width + this.height)
    }
}

var circle = new Circle(5)
println(circle.area())              // 78.539...
println(circle.circumference())     // 31.415...

var rect = new Rectangle(4, 6)
println(rect.area())                // 24
println(rect.perimeter())           // 20
```

**Class Features:**
- `constructor()` — automatic initialization
- `this` — reference to current instance
- `extends` — single inheritance
- `super` — access parent class
- Methods and properties
- `public`, `private`, `static` access modifiers

**Advanced OOP Patterns:**

```versscript
// ── Builder Pattern ──
class QueryBuilder {
    func constructor() {
        this.table = ""
        this.conditions = []
        this.columns = "*"
        this.orderColumn = ""
        this.limitCount = 0
    }

    func select(cols) {
        this.columns = cols
        return this
    }

    func from(table) {
        this.table = table
        return this
    }

    func where(condition) {
        this.conditions.push(condition)
        return this
    }

    func orderBy(col) {
        this.orderColumn = col
        return this
    }

    func limit(n) {
        this.limitCount = n
        return this
    }

    func build() {
        var q = "SELECT " + this.columns + " FROM " + this.table
        if (this.conditions.length() > 0) {
            q = q + " WHERE " + this.conditions.join(" AND ")
        }
        if (this.orderColumn != "") {
            q = q + " ORDER BY " + this.orderColumn
        }
        if (this.limitCount > 0) {
            q = q + " LIMIT " + toString(this.limitCount)
        }
        return q
    }
}

var query = new QueryBuilder()
    .select("name, age")
    .from("users")
    .where("age >= 18")
    .where("active = 1")
    .orderBy("name")
    .limit(10)
    .build()

println(query)
// SELECT name, age FROM users WHERE age >= 18 AND active = 1 ORDER BY name LIMIT 10
```

```versscript
// ── Observer Pattern ──
class EventEmitter {
    func constructor() {
        this.listeners = {}
    }

    func on(event, callback) {
        if (!hasKey(this.listeners, event)) {
            this.listeners[event] = []
        }
        this.listeners[event].push(callback)
        return this
    }

    func emit(event, data) {
        if (hasKey(this.listeners, event)) {
            foreach (cb in this.listeners[event]) {
                cb(data)
            }
        }
    }

    func off(event) {
        if (hasKey(this.listeners, event)) {
            this.listeners[event] = []
        }
    }
}

var bus = new EventEmitter()
bus.on("login", func(user) {
    println("User logged in: " + user)
})
bus.on("login", func(user) {
    log.info("Login event: " + user)
})
bus.emit("login", "Alice")
// User logged in: Alice
// [INFO] Login event: Alice
```

```versscript
// ── Linked List ──
class Node {
    func constructor(value) {
        this.value = value
        this.next = null
    }
}

class LinkedList {
    func constructor() {
        this.head = null
        this.size = 0
    }

    func push(value) {
        var node = new Node(value)
        node.next = this.head
        this.head = node
        this.size = this.size + 1
    }

    func pop() {
        if (this.head == null) return null
        var value = this.head.value
        this.head = this.head.next
        this.size = this.size - 1
        return value
    }

    func toArray() {
        var result = []
        var current = this.head
        while (current != null) {
            result.push(current.value)
            current = current.next
        }
        return result
    }

    func toString() {
        return this.toArray().join(" -> ")
    }
}

var list = new LinkedList()
list.push(1)
list.push(2)
list.push(3)
println(list.toString())    // 3 -> 2 -> 1
println(list.pop())         // 3
println(list.size)          // 2
```

```versscript
// ── State Machine with Classes ──
class TrafficLight {
    func constructor() {
        this.state = "red"
        this.transitions = {
            red: "green",
            green: "yellow",
            yellow: "red"
        }
    }

    func next() {
        this.state = this.transitions[this.state]
        return this.state
    }

    func current() {
        return this.state
    }

    func isStop() {
        return this.state == "red" or this.state == "yellow"
    }
}

var light = new TrafficLight()
println(light.current())    // red
println(light.next())       // green
println(light.next())       // yellow
println(light.next())       // red
println(light.isStop())     // true
```

### String Interpolation & Templates

```versscript
// String concatenation
var name = "World"
println("Hello, " + name + "!")

// Template rendering with the template module
import template

var tmpl = "Dear {{name}},\n\nYour order #{{orderId}} has been {{status}}.\n\nTotal: ${{total}}\n\nThank you!"
var result = template.render(tmpl, {
    name: "Alice",
    orderId: "12345",
    status: "shipped",
    total: "49.99"
})
println(result)
```

### Varcode (Self-Modifying Code)

Versscript supports `varcode` blocks — executable code stored as values:

```versscript
// Store code as a value
var myCode = varcode {
    println("This code is stored as a value!")
    var x = 42
    println("x = " + x)
}

// Execute the stored code
exec(myCode)
// Output:
//   This code is stored as a value!
//   x = 42

// Dynamic code generation
func createGreeter(name) {
    return varcode {
        println("Hello from " + name + "!")
    }
}

var greetAlice = createGreeter("Alice")
var greetBob = createGreeter("Bob")
exec(greetAlice)    // Hello from Alice!
exec(greetBob)      // Hello from Bob!
```

### Modules & Imports

```versscript
// Import a built-in module
import crypto
import time

// Import with alias
import moduleName as alias

// Import a .vs file
import module:myModule

// In module files, export values:
module.exports = { myFunc: myFunc, myVar: myVar }
exports.name = value
```

### Enumerations

```versscript
enum Color {
    RED,
    GREEN,
    BLUE
}

var c = Color.RED
```

### Error Handling

```versscript
try {
    // Code that might fail
    var data = fs.readFile("missing.txt")
} catch (e) {
    println("Error: " + e)
} finally {
    println("This always runs")
}

// Throw custom errors
func divide(a, b) {
    if (b == 0) {
        throw "Division by zero"
    }
    return a / b
}
```

### Comments

Versscript supports multiple comment styles, configurable via settings:

```versscript
// JavaScript-style (default)
/* Block comment */

§ Section-sign comment (always available)
```

Available comment modes: `javascript`, `python`, `java`, `c`, `lua`, `lua_block`, `html`, `sql`, `vb`, `ruby`, and more.

```versscript
<settings: commentMode=python>

# Now Python-style comments work
```

### Settings & Configuration

**Inline settings:**

```versscript
<settings:
    ram: 2048mb
    instances: 32
    commentMode: javascript
    strictMode: true
>
```

**Configuration file hierarchy** (loaded in order, later overrides earlier):

1. `~/.versscript/config.vconf` — User global settings
2. `./versscript.vconf` — Project settings
3. `<settings:...>` in script — Script-level settings
4. CLI flags (`-key:value`) — Highest priority

### Permissions System

Control what your scripts can access:

```versscript
// Grant specific permissions
Permissions: allow net
Permissions: allow file.read, file.write

// Or in a block
<Permissions:
    allow file.read, file.write
    allow net.http, net.download
    deny process.spawn
>
```

**Permission categories:**

| Permission | Description |
|---|---|
| `file.read` | Read files |
| `file.write` | Write files |
| `file.delete` | Delete files |
| `file.execute` | Execute files |
| `net.http` | HTTP requests |
| `net.download` | Download files |
| `memory.allocate` | Allocate RAM blocks |
| `process.spawn` | Spawn processes |

Use `--dev` flag to grant all permissions during development:

```bash
verss run script.vs --dev
```

---

## Built-in Functions

### I/O Functions

| Function | Description |
|---|---|
| `print(...args)` | Print without newline |
| `println(...args)` | Print with newline |
| `write(...args)` | Print without spaces or newline |
| `input(prompt?)` | Read line from stdin |
| `readLine()` | Read a line from stdin |
| `readChar()` | Read single character |
| `format(template, ...args)` | Format with `{0}`, `{1}` placeholders |
| `sprintf(format, ...args)` | C-style formatting |
| `error(...args)` | Print to stderr |

```versscript
print("Name: ")
var name = input()
println("Hello, " + name + "!")

var msg = format("Hello {0}, you are {1} years old", "Alice", 30)
println(msg)    // Hello Alice, you are 30 years old
```

### Type Conversion

| Function | Description |
|---|---|
| `toInt(value, base?)` | Convert to integer |
| `toFloat(value)` | Convert to float |
| `toString(value)` | Convert to string |
| `toBool(value)` | Convert to boolean |
| `toArray(value)` | Convert to array |
| `parseNumber(string)` | Parse number from string |
| `parseInt(string, base?)` | Parse integer with optional base |
| `hex(value)` | To hexadecimal string |
| `oct(value)` | To octal string |
| `bin(value)` | To binary string |
| `chr(code)` | Character from code point |
| `ord(char)` | Code point from character |

```versscript
var n = toInt("42")              // 42
var f = toFloat("3.14")          // 3.14
var s = toString(100)            // "100"
var h = hex(255)                 // "0xff"
var b = bin(42)                  // "0b101010"
var c = chr(65)                  // "A"
var code = ord("A")              // 65
```

### String Functions (Standalone)

These are available as both standalone functions and as `string.*` namespace methods:

| Function | Description |
|---|---|
| `substring(str, start, end)` | Extract substring (end position, not length) |
| `split(str, delimiter)` | Split string into array |
| `toLower(str)` | Convert to lowercase |
| `toUpper(str)` | Convert to uppercase |
| `trim(str)` | Remove whitespace from both ends |
| `startsWith(str, prefix)` | Test if string starts with prefix |
| `endsWith(str, suffix)` | Test if string ends with suffix |
| `indexOf(str, search)` | Find first index (-1 if not found) |
| `charAt(str, index)` | Get character at index |
| `replace(str, from, to)` | Replace all occurrences |
| `contains(str, search)` | Test if string contains substring |
| `join(array, delimiter)` | Join array elements with delimiter |

```versscript
var text = "Hello, World!"

println(substring(text, 0, 5))           // Hello
println(split(text, " "))                // ["Hello,", "World!"]
println(toLower(text))                   // hello, world!
println(toUpper(text))                   // HELLO, WORLD!
println(indexOf(text, "World"))          // 7
println(contains(text, "World"))         // true
println(startsWith(text, "Hello"))       // true
println(replace(text, "World", "Verss")) // Hello, Verss!
println(join(["a", "b", "c"], "-"))      // a-b-c
```

### Utility Functions

| Function | Description |
|---|---|
| `typeof(value)` | Get type name as string |
| `instanceof(obj, className)` | Check instance type |
| `hasKey(obj, key)` | Check if object has key |
| `len(value)` | Length of string, array, or object |
| `exec(command)` | Execute shell command and return output |
| `download(url, path)` | Download file from URL |
| `run(filePath)` | Execute file with default handler |
| `open(filePath)` | Open file with default application |
| `assert(condition, msg?)` | Assert condition or throw |
| `sleep(ms)` | Sleep for milliseconds |
| `clock()` | High-resolution clock in seconds |
| `millis()` | Milliseconds since epoch |
| `structuredClone(value)` | Deep copy a value |
| `keys(obj)` | Get object keys |
| `values(obj)` | Get object values |
| `entries(obj)` | Get `[key, value]` pairs |
| `assign(target, ...sources)` | Copy properties |

---

## Namespaces & Objects

### math Namespace

The `math` namespace provides 58+ mathematical functions.

**Basic:**

| Function | Description |
|---|---|
| `math.abs(n)` | Absolute value |
| `math.ceil(n)` | Ceiling |
| `math.floor(n)` | Floor |
| `math.round(n, precision?)` | Round to decimal places |
| `math.max(...values)` | Maximum |
| `math.min(...values)` | Minimum |
| `math.clamp(val, min, max)` | Clamp to range |
| `math.sign(n)` | Sign (-1, 0, 1) |
| `math.truncate(n)` | Truncate to integer |
| `math.frac(n)` | Fractional part |
| `math.random()` | Random float 0..1 |

**Powers & Roots:**

| Function | Description |
|---|---|
| `math.pow(base, exp)` | Power |
| `math.sqrt(n)` | Square root |
| `math.cbrt(n)` | Cube root |
| `math.nthRoot(n, root)` | Nth root |
| `math.exp(n)` | e^n |
| `math.exp2(n)` | 2^n |

**Logarithms:**

| Function | Description |
|---|---|
| `math.log(n)` | Natural logarithm (ln) |
| `math.log2(n)` | Base-2 logarithm |
| `math.log10(n)` | Base-10 logarithm |
| `math.logBase(n, base)` | Custom base logarithm |

**Trigonometry:**

| Function | Description |
|---|---|
| `math.sin(angle)` | Sine (radians) |
| `math.cos(angle)` | Cosine (radians) |
| `math.tan(angle)` | Tangent (radians) |
| `math.asin(value)` | Arc sine |
| `math.acos(value)` | Arc cosine |
| `math.atan(value)` | Arc tangent |
| `math.atan2(y, x)` | Arc tangent of y/x |
| `math.sinh(x)` | Hyperbolic sine |
| `math.cosh(x)` | Hyperbolic cosine |
| `math.tanh(x)` | Hyperbolic tangent |
| `math.asinh(x)` | Inverse hyperbolic sine |
| `math.acosh(x)` | Inverse hyperbolic cosine |
| `math.atanh(x)` | Inverse hyperbolic tangent |
| `math.toRadians(degrees)` | Degrees → radians |
| `math.toDegrees(radians)` | Radians → degrees |

**Number Theory:**

| Function | Description |
|---|---|
| `math.gcd(a, b)` | Greatest common divisor |
| `math.lcm(a, b)` | Least common multiple |
| `math.factorial(n)` | Factorial (n!) |
| `math.fibonacci(n)` | Nth Fibonacci number |
| `math.isPrime(n)` | Primality test |
| `math.primeFactors(n)` | Prime factorization array |
| `math.nCr(n, r)` | Combinations |
| `math.nPr(n, r)` | Permutations |

**Linear Algebra:**

| Function | Description |
|---|---|
| `math.dot(a, b)` | Dot product |
| `math.cross(a, b)` | Cross product (3D) |
| `math.magnitude(v)` | Vector magnitude |
| `math.normalize(v)` | Unit vector |
| `math.matrixMultiply(A, B)` | Matrix multiplication |
| `math.transpose(M)` | Matrix transpose |
| `math.determinant(M)` | Matrix determinant (2×2, 3×3) |
| `math.identity(n)` | n×n identity matrix |

**Statistics:**

| Function | Description |
|---|---|
| `math.mean(arr)` / `math.avg(arr)` | Average |
| `math.median(arr)` | Median |
| `math.mode(arr)` | Mode |
| `math.variance(arr)` | Variance |
| `math.stddev(arr)` | Standard deviation |
| `math.sum(arr)` | Sum |
| `math.product(arr)` | Product |
| `math.range(arr)` | Max − Min |
| `math.percentile(arr, p)` | Percentile |

**Interpolation & Mapping:**

| Function | Description |
|---|---|
| `math.lerp(a, b, t)` | Linear interpolation |
| `math.inverseLerp(a, b, v)` | Inverse lerp |
| `math.smoothstep(e0, e1, x)` | Smooth interpolation |
| `math.map(val, inMin, inMax, outMin, outMax)` | Range mapping |

**Equation Solving:**

| Function | Description |
|---|---|
| `math.solve(equation)` | Solve quadratic equations |
| `math.derivative(expr)` | Symbolic derivative |
| `math.integrate(expr)` | Symbolic integration |

**Utility:**

| Function | Description |
|---|---|
| `math.isNaN(n)` | Test for NaN |
| `math.isFinite(n)` | Test if finite |
| `math.isInf(n)` | Test if infinite |
| `math.hypot(x, y)` | Euclidean distance |
| `math.fmod(a, b)` | Floating-point modulo |
| `math.copysign(mag, sign)` | Copy sign |

**Constants:**

| Constant | Value |
|---|---|
| `math.PI` | 3.14159265358979... |
| `math.E` | 2.71828182845904... |
| `math.TAU` | 6.28318530717958... (2π) |
| `math.PHI` | 1.61803398874989... (golden ratio) |
| `math.SQRT2` | 1.41421356237... |
| `math.LN2` | 0.69314718055... |
| `math.LN10` | 2.30258509299... |
| `math.INF` | Infinity |
| `math.NaN` | Not a Number |

```versscript
import math

println(math.sqrt(144))                      // 12
println(math.PI)                             // 3.14159...
println(math.sin(math.PI / 2))              // 1
println(math.fibonacci(10))                  // 55
println(math.isPrime(17))                    // true
println(math.mean([1, 2, 3, 4, 5]))         // 3
println(math.lerp(0, 100, 0.5))             // 50
println(math.gcd(48, 18))                   // 6
println(math.factorial(10))                  // 3628800
println(math.solve("x^2 - 5x + 6 = 0"))    // [2, 3]
```

### string Namespace

| Function | Description |
|---|---|
| `string.length(s)` | String length |
| `string.upper(s)` / `string.toUpperCase(s)` | Uppercase |
| `string.lower(s)` / `string.toLowerCase(s)` | Lowercase |
| `string.trim(s)` | Trim whitespace |
| `string.trimLeft(s)` | Trim left |
| `string.trimRight(s)` | Trim right |
| `string.split(s, delimiter?)` | Split → array |
| `string.join(array, delimiter?)` | Join → string |
| `string.replace(s, from, to)` | Replace all |
| `string.replaceFirst(s, from, to)` | Replace first |
| `string.contains(s, substring)` | Contains test |
| `string.startsWith(s, prefix)` | Prefix test |
| `string.endsWith(s, suffix)` | Suffix test |
| `string.indexOf(s, substring)` | First index |
| `string.lastIndexOf(s, substring)` | Last index |
| `string.substring(s, start, length?)` | Substring |
| `string.charAt(s, index)` | Char at position |
| `string.repeat(s, count)` | Repeat string |
| `string.reverse(s)` | Reverse |
| `string.padLeft(s, len, char?)` | Left pad |
| `string.padRight(s, len, char?)` | Right pad |
| `string.capitalize(s)` | Capitalize first |
| `string.title(s)` | Title Case |
| `string.isDigit(s)` | All digits? |
| `string.isAlpha(s)` | All letters? |
| `string.isAlphaNumeric(s)` | Alphanumeric? |
| `string.isUpper(s)` | All uppercase? |
| `string.isLower(s)` | All lowercase? |
| `string.isEmpty(s)` | Empty? |
| `string.count(s, substring)` | Count occurrences |
| `string.charCodeAt(s, index?)` | Char code |
| `string.fromCharCode(...codes)` | Create from codes |

```versscript
var s = "hello world"

println(string.upper(s))              // HELLO WORLD
println(string.capitalize(s))         // Hello world
println(string.title(s))              // Hello World
println(string.reverse(s))            // dlrow olleh
println(string.repeat("abc", 3))      // abcabcabc
println(string.padLeft("42", 6, "0")) // 000042
println(string.isDigit("12345"))       // true
println(string.count(s, "l"))          // 3
```

### json Namespace

| Function | Description |
|---|---|
| `json.parse(jsonString)` | Parse JSON string to Versscript value |
| `json.stringify(value, pretty?)` | Convert value to JSON string |

```versscript
var data = json.parse('{"name": "Alice", "age": 30, "scores": [95, 87, 92]}')
println(data.name)                    // Alice
println(data.scores[0])              // 95

var jsonStr = json.stringify(data)
println(jsonStr)
```

### array Namespace

| Function | Description |
|---|---|
| `array.create(size, fill?)` | Create filled array |
| `array.range(end)` / `array.range(start, end, step?)` | Range array |
| `array.length(arr)` | Length |
| `array.push(arr, ...items)` | Append |
| `array.pop(arr)` | Remove last |
| `array.shift(arr)` | Remove first |
| `array.unshift(arr, ...items)` | Insert at start |
| `array.indexOf(arr, item)` | Find index |
| `array.contains(arr, item)` | Contains? |
| `array.reverse(arr)` | Reverse |
| `array.sort(arr)` | Sort |
| `array.concat(a, b, ...)` | Concatenate |
| `array.slice(arr, start, end?)` | Extract slice |
| `array.splice(arr, start, count, ...items)` | Splice |
| `array.flatten(arr)` | Flatten nested |
| `array.unique(arr)` | Remove duplicates |
| `array.zip(a, b)` | Zip together |
| `array.fill(arr, value)` | Fill |
| `array.clear(arr)` | Clear |

```versscript
var arr = array.range(1, 10)            // [1, 2, 3, ..., 9]
var filled = array.create(5, 0)         // [0, 0, 0, 0, 0]
var unique = array.unique([1, 2, 2, 3]) // [1, 2, 3]
var flat = array.flatten([[1, 2], [3, 4]]) // [1, 2, 3, 4]
```

### hashmap Namespace

| Function | Description |
|---|---|
| `HashMap()` | Global constructor |
| `hashmap.create()` | Create empty HashMap |
| `hashmap.set(map, key, value)` | Set entry |
| `hashmap.get(map, key)` | Get value |
| `hashmap.has(map, key)` | Has key? |
| `hashmap.remove(map, key)` | Remove entry |
| `hashmap.keys(map)` | All keys |
| `hashmap.values(map)` | All values |
| `hashmap.entries(map)` | All [key, value] pairs |
| `hashmap.size(map)` | Count |
| `hashmap.clear(map)` | Remove all |
| `hashmap.merge(...maps)` | Merge maps |

### object Namespace

| Function | Description |
|---|---|
| `object.keys(obj)` | Get keys |
| `object.values(obj)` | Get values |
| `object.entries(obj)` | Get [key, value] pairs |
| `object.assign(target, ...sources)` | Copy properties |
| `object.freeze(obj)` | Freeze object |
| `object.clone(obj)` | Shallow clone |
| `object.has(obj, key)` | Has key? |

### date Namespace

| Function | Description |
|---|---|
| `date.now()` | Current timestamp (ms) |
| `date.timestamp()` | Unix timestamp (seconds) |
| `date.format(time?, fmt?)` | Format time |
| `date.year(time?)` | Year |
| `date.month(time?)` | Month (1-12) |
| `date.day(time?)` | Day of month |
| `date.hour(time?)` | Hour |
| `date.minute(time?)` | Minute |
| `date.second(time?)` | Second |
| `date.dayOfWeek(time?)` | Day of week (0-6) |
| `date.dayOfYear(time?)` | Day of year |
| `date.isLeapYear(year)` | Leap year? |
| `date.daysInMonth(year, month)` | Days in month |
| `date.elapsed(time?)` | Time elapsed |

### sys Namespace

| Function | Description |
|---|---|
| `sys.platform()` | `"windows"`, `"macos"`, `"linux"` |
| `sys.arch()` | `"x64"`, `"arm64"`, `"x86"` |
| `sys.cpuCount()` | Number of CPUs |
| `sys.argv()` | Command-line arguments |
| `sys.env(name)` | Get environment variable |
| `sys.setEnv(key, value)` | Set environment variable |
| `sys.cwd()` | Current working directory |
| `sys.exit(code?)` | Exit program |
| `sys.version()` | Versscript version |
| `sys.uptime()` | Uptime in seconds |

### fs Namespace

| Function | Description |
|---|---|
| `fs.readFile(path)` | Read file contents |
| `fs.writeFile(path, content)` | Write file |
| `fs.appendFile(path, content)` | Append to file |
| `fs.exists(path)` | File/directory exists? |
| `fs.isFile(path)` | Is regular file? |
| `fs.isDir(path)` | Is directory? |
| `fs.mkdir(path)` | Create directory |
| `fs.remove(path)` | Delete file or empty dir |
| `fs.removeAll(path)` | Delete recursively |
| `fs.rename(old, new)` | Rename/move |
| `fs.copy(src, dst)` | Copy file |
| `fs.listDir(path)` | List directory |
| `fs.listDirRecursive(path)` | List recursively |
| `fs.fileSize(path)` | File size in bytes |
| `fs.absolutePath(path)` | Absolute path |
| `fs.extension(path)` | File extension |
| `fs.filename(path)` | Filename |
| `fs.dirname(path)` | Directory name |
| `fs.stem(path)` | Filename without extension |
| `fs.tempDir()` | System temp directory |

```versscript
Permissions: allow file.read, file.write

var content = fs.readFile("data.txt")
fs.writeFile("output.txt", "Hello!")
fs.appendFile("log.txt", "New entry\n")

var files = fs.listDir("./src")
foreach (f in files) {
    println(f)
}

println(fs.fileSize("data.txt"))        // bytes
println(fs.extension("photo.jpg"))      // .jpg
```

### random Namespace

| Function | Description |
|---|---|
| `random.int(min?, max?)` | Random integer |
| `random.float(min?, max?)` | Random float |
| `random.bool()` | Random boolean |
| `random.choice(array)` | Pick random element |
| `random.shuffle(array)` | Shuffle array |
| `random.sample(array, count)` | Sample elements |
| `random.uuid()` | Generate UUID v4 |
| `random.seed(value)` | Set random seed |
| `random.gaussian(mean?, stddev?)` | Normal distribution |

```versscript
println(random.int(1, 100))           // e.g., 42
println(random.uuid())                 // e.g., a1b2c3d4-...
println(random.choice(["a", "b", "c"])) // e.g., "b"

var deck = array.range(1, 53)
random.shuffle(deck)
```

### log Namespace

| Function | Description |
|---|---|
| `log.info(...args)` | Info message |
| `log.warn(...args)` | Warning |
| `log.error(...args)` | Error |
| `log.debug(...args)` | Debug |
| `log.trace(...args)` | Trace |
| `log.fatal(...args)` | Fatal (+ exit) |
| `log.time(prefix?)` | Log with timestamp |

```versscript
log.info("Server started on port 8080")
log.warn("Config file not found, using defaults")
log.error("Failed to connect to database")
log.debug("Processing request #42")
```

### ram Namespace

| Function | Description |
|---|---|
| `ram.allocate(name, size?)` | Allocate named block |
| `ram.store(block, key, value)` | Store value |
| `ram.get(block, key)` | Retrieve value |
| `ram.remove(block, key)` | Remove key |
| `ram.free(block)` | Free block |
| `ram.size(block)` | Block size |
| `ram.used(block)` | Used space |
| `ram.keys(block)` | All keys |
| `ram.clear(block)` | Clear block |
| `ram.exists(block)` | Block exists? |
| `ram.blocks()` | List all blocks |
| `ram.stats()` | Memory statistics |

```versscript
Permissions: allow memory.allocate

var block = ram.allocate("cache", 1024)
ram.store(block, "user", "Alice")
println(ram.get(block, "user"))         // Alice
println(ram.stats())
ram.free(block)
```

### regex Namespace

| Function | Description |
|---|---|
| `regex.match(string, pattern)` | Match test |
| `regex.matchAll(string, pattern)` | All matches → array |
| `regex.test(string, pattern)` | Boolean test |
| `regex.replace(string, pattern, repl)` | Replace matched |
| `regex.split(string, pattern)` | Split by pattern |

```versscript
var email = "user@example.com"
println(regex.test(email, "^[\\w.-]+@[\\w.-]+\\.[a-z]{2,}$"))    // true

var matches = regex.matchAll("abc123def456", "[0-9]+")
println(matches)    // ["123", "456"]
```

### encoding Namespace

| Function | Description |
|---|---|
| `encoding.base64Encode(s)` | Base64 encode |
| `encoding.base64Decode(s)` | Base64 decode |
| `encoding.urlEncode(s)` | URL encode |
| `encoding.urlDecode(s)` | URL decode |
| `encoding.hexEncode(s)` | Hex encode |
| `encoding.hexDecode(s)` | Hex decode |

### thread Namespace

| Function | Description |
|---|---|
| `thread.sleep(ms)` | Sleep |
| `thread.id()` | Current thread ID |
| `thread.yield()` | Yield |
| `thread.cpuCount()` | CPU count |

### code Namespace

| Function | Description |
|---|---|
| `code.split(name, targetFile)` | Split class/function to separate file |

---

## Modules

Versscript ships with 60+ importable modules. Below is a complete reference.

### file Module

```versscript
import file

file.read("input.txt")
file.write("output.txt", "Hello!")
file.append("log.txt", "New line\n")
file.exists("config.json")
file.delete("temp.txt")
file.copy("src.txt", "dst.txt")
file.move("old.txt", "new.txt")
file.size("data.bin")
file.readLines("input.txt")
```

### time Module

```versscript
import time

println(time.now())          // Timestamp in ms
println(time.unix())         // Unix timestamp
println(time.date())         // "2026-03-14"
println(time.time())         // "14:30:00"
println(time.datetime())     // "2026-03-14 14:30:00"
println(time.format("%Y-%m-%d"))
println(time.year())         // 2026
println(time.month())        // 3
println(time.day())          // 14
println(time.weekday())      // "Friday"
println(time.elapsed())      // Time since start
```

### http Module

```versscript
import http

Permissions: allow net

var resp = http.get("https://api.github.com/repos/Verslang/Versscript")
println(resp)

var body = '{"name": "test"}'
var resp2 = http.post("https://httpbin.org/post", body)

var resp3 = http.fetch("https://example.com", {
    method: "GET",
    headers: { "Accept": "application/json" }
})
```

### server Module

```versscript
import server

var app = server.create(8080)

server.route(app, "GET", "/", func(req) {
    return { status: 200, body: "Hello from Versscript!" }
})

server.route(app, "GET", "/api/time", func(req) {
    return { status: 200, body: '{"time": "' + time.now() + '"}' }
})

server.static(app, "/public", "./static")
server.listen(app)
```

### crypto Module

```versscript
import crypto

println(crypto.sha256("Hello!"))          // SHA-256 hash
println(crypto.md5("Hello!"))             // MD5 hash
println(crypto.uuid())                     // UUID v4
println(crypto.hmac("data", "secret"))    // HMAC-SHA256

var encrypted = crypto.encrypt("secret data", "my-key")
var decrypted = crypto.decrypt(encrypted, "my-key")
println(decrypted)    // secret data

var bytes = crypto.randomBytes(16)
```

### env Module

```versscript
import env

env.load()                    // Load .env file from current directory
env.load("config.env")        // Load specific file

var token = env.get("API_KEY")
var port = env.get("PORT", "3000")    // With default value

env.set("DEBUG", "true")
println(env.has("API_KEY"))           // true
```

### path Module

```versscript
import path

println(path.join("src", "modules", "main.vs"))     // src/modules/main.vs
println(path.dirname("/home/user/file.vs"))          // /home/user
println(path.basename("/home/user/file.vs"))         // file.vs
println(path.ext("photo.jpg"))                       // .jpg
println(path.stem("photo.jpg"))                      // photo
println(path.resolve("./src"))                       // absolute path
println(path.isAbsolute("/home"))                    // true
println(path.relative("/home/a", "/home/b"))         // ../b
```

### os Module

```versscript
import os

println(os.platform())      // "windows"
println(os.arch())           // "x64"
println(os.home())           // Home directory
println(os.temp())           // Temp directory
println(os.cpus())           // CPU count
println(os.pid())            // Process ID
println(os.cwd())            // Current directory

var output = os.exec("echo Hello")
println(output)
```

### process Module

```versscript
import process

var output = process.run("dir")
println(output)

var args = process.argv()
println(args)
```

### regex Module

```versscript
import regex

println(regex.test("hello123", "[0-9]+"))         // true
println(regex.match("hello123", "[0-9]+"))        // "123"
println(regex.find("a1b2c3", "[0-9]"))            // ["1", "2", "3"]
println(regex.replace("hello world", "world", "Versscript"))
println(regex.split("a,b,,c", ","))               // ["a", "b", "", "c"]
```

### db Module

```versscript
import db

db.set("user:1", '{"name": "Alice", "age": 30}')
db.set("user:2", '{"name": "Bob", "age": 25}')

println(db.get("user:1"))          // {"name": "Alice", "age": 30}
println(db.has("user:1"))          // true
println(db.has("user:99"))         // false

db.delete("user:2")
```

### csv Module

```versscript
import csv

var data = csv.parse("name,age\nAlice,30\nBob,25")
println(data)    // [["name","age"], ["Alice","30"], ["Bob","25"]]

var csvStr = csv.stringify([["a", "b"], ["1", "2"]])
println(csvStr)

var fileData = csv.readFile("data.csv")
```

### html Module

```versscript
import html

println(html.escape("<script>alert('xss')</script>"))
// &lt;script&gt;alert(&#39;xss&#39;)&lt;/script&gt;

println(html.tag("h1", "Hello", { class: "title" }))
// <h1 class="title">Hello</h1>

println(html.link("https://example.com", "Click here"))
// <a href="https://example.com">Click here</a>

var page = html.page("My Page", "<p>Hello!</p>", "body { font-family: sans-serif; }")
println(html.table([["Name", "Age"], ["Alice", "30"]]))
println(html.list(["Item 1", "Item 2", "Item 3"]))
println(html.form("/submit", "POST"))
println(html.input("text", "username", "Enter name"))
```

### Data Format Modules

```versscript
// XML
import xml
var parsed = xml.parse("<root><item>Hello</item></root>")
var xmlStr = xml.stringify(parsed)

// YAML
import yaml
var data = yaml.parse("name: Alice\nage: 30")
var yamlStr = yaml.stringify(data)

// TOML
import toml
var config = toml.parse("[server]\nport = 8080")

// Markdown
import md
println(md.heading("Title", 1))          // # Title
println(md.bold("important"))            // **important**
println(md.italic("emphasis"))           // *emphasis*
println(md.link("https://example.com"))
println(md.code("println('hi')", "versscript"))
println(md.list(["Item 1", "Item 2"]))
println(md.table([["Col1", "Col2"], ["a", "b"]]))
```

### template Module

```versscript
import template

var tmpl = "Hello, {{name}}! You are {{age}} years old."
var result = template.render(tmpl, { name: "Alice", age: 30 })
println(result)    // Hello, Alice! You are 30 years old.

var fromFile = template.renderFile("template.txt", { title: "My Page" })
```

### validate Module

```versscript
import validate

println(validate.email("user@example.com"))     // true
println(validate.url("https://example.com"))    // true
println(validate.ip("192.168.1.1"))             // true
println(validate.number("42.5"))                // true
println(validate.notEmpty("hello"))             // true
println(validate.minLength("hello", 3))         // true
println(validate.maxLength("hi", 10))           // true
println(validate.range(5, 1, 10))               // true
println(validate.pattern("abc123", "[a-z]+[0-9]+"))  // true
```

### uuid Module

```versscript
import uuid

var id = uuid.v4()
println(id)    // e.g., "550e8400-e29b-41d4-a716-446655440000"
```

### Encoding Modules

```versscript
// Base64
import base64
var encoded = base64.encode("Hello, World!")
var decoded = base64.decode(encoded)

// Hex
import hex
var hexStr = hex.encode("ABC")
var original = hex.decode(hexStr)

// URL
import url
var urlEncoded = url.encode("hello world & more")
var urlDecoded = url.decode(urlEncoded)
var parsed = url.parse("https://example.com:8080/path?q=test")
println(parsed.host)    // example.com
println(parsed.port)    // 8080
println(parsed.path)    // /path

// Color
import color
println(color.rgb(255, 128, 0))     // "#ff8000"
var rgb = color.hex("#ff8000")       // { r: 255, g: 128, b: 0 }
println(color.random())              // Random hex color
```

### assert Module

```versscript
import assert

assert.equal(1 + 1, 2)
assert.notEqual(1, 2)
assert.isTrue(10 > 5)
assert.isFalse(10 < 5)
assert.isNull(null)
assert.type("hello", "string")
assert.throws(func() { throw "error" })
```

### event Module

```versscript
import event

event.on("data", func(payload) {
    println("Received: " + payload)
})

event.once("startup", func() {
    println("App started!")
})

event.emit("data", "Hello!")
event.emit("startup")

println(event.listeners("data"))    // listener count
event.off("data")
```

### config Module

```versscript
import config

config.load("app.ini")

var dbHost = config.get("database.host", "localhost")
var dbPort = config.get("database.port", "5432")

config.set("app.name", "MyApp")
config.save("app.ini")

println(config.has("app.name"))    // true
println(config.keys())
```

### settings Module

```versscript
import settings

settings.load("project.vconf")

var theme = settings.get("theme", "dark")
settings.set("fontSize", 14)

println(settings.all())
println(settings.keys())
println(settings.has("theme"))

settings.profile("production")
settings.remove("debug")
settings.reload()
```

### cache Module

```versscript
import cache

cache.set("user:1", "Alice", 60000)    // TTL: 60 seconds
cache.set("counter", 0)

println(cache.get("user:1"))            // Alice
println(cache.has("user:1"))            // true
println(cache.size())                   // 2

cache.remove("counter")
cache.clear()
```

### semver Module

```versscript
import semver

var v = semver.parse("1.2.3")
println(v.major)    // 1
println(v.minor)    // 2
println(v.patch)    // 3

println(semver.compare("1.2.3", "1.3.0"))    // -1 (less than)
```

### mime Module

```versscript
import mime

println(mime.lookup(".json"))    // application/json
println(mime.lookup(".html"))    // text/html
println(mime.lookup(".png"))     // image/png
```

### hash Module

```versscript
import hash

println(hash.djb2("hello"))     // DJB2 hash
println(hash.fnv1a("hello"))    // FNV-1a hash
println(hash.crc32("hello"))    // CRC32 checksum
```

### jwt Module

```versscript
import jwt

var token = jwt.encode({ userId: 42, role: "admin" }, "my-secret-key")
println(token)

var payload = jwt.decode(token)
println(payload.userId)    // 42
println(payload.role)      // admin
```

### Web Framework Modules

```versscript
// Router
import router
var r = router.create()
router.get(r, "/hello", func(req) { return "Hello!" })
router.post(r, "/data", func(req) { return "Received" })

// Middleware
import middleware
var chain = middleware.create()
middleware.use(chain, func(req, next) {
    println("Request: " + req.path)
    return next(req)
})

// CORS
import cors
var headers = cors.headers("*")

// Session
import session
var sid = session.create()
session.set(sid, "user", "Alice")
println(session.get(sid, "user"))    // Alice
session.destroy(sid)
```

### Data Structure Modules

```versscript
// Stack
import stack
var s = stack.create()
stack.push(s, "first")
stack.push(s, "second")
println(stack.peek(s))    // second
println(stack.pop(s))     // second
println(stack.size(s))    // 1

// Queue
import queue
var q = queue.create()
queue.enqueue(q, "first")
queue.enqueue(q, "second")
println(queue.front(q))      // first
println(queue.dequeue(q))    // first

// Set
import set
var mySet = set.create()
set.add(mySet, "apple")
set.add(mySet, "banana")
set.add(mySet, "apple")      // duplicate ignored
println(set.size(mySet))      // 2
println(set.has(mySet, "apple"))  // true
println(set.toArray(mySet))

// Graph
import graph
var g = graph.create()
graph.addNode(g, "A")
graph.addNode(g, "B")
graph.addEdge(g, "A", "B")

// Tree
import tree
var t = tree.create()
tree.addChild(t, "root")

// Heap / Priority Queue
import heap
var h = heap.create()
heap.push(h, 5)
heap.push(h, 1)
heap.push(h, 3)
println(heap.pop(h))    // 1 (min-heap)
```

### str Module

Extended string processing:

```versscript
import str

println(str.camelCase("hello world"))       // helloWorld
println(str.snakeCase("helloWorld"))         // hello_world
println(str.kebabCase("helloWorld"))         // hello-world
println(str.capitalize("hello"))            // Hello
println(str.truncate("Hello, World!", 8))   // Hello...
println(str.words("hello world test"))      // ["hello", "world", "test"]
println(str.lines("line1\nline2\nline3"))   // ["line1", "line2", "line3"]
println(str.isNumeric("12345"))             // true
println(str.template("Hello {{name}}", { name: "World" }))
```

### ansi Module

Terminal colors and formatting:

```versscript
import ansi

println(ansi.red("Error!"))
println(ansi.green("Success!"))
println(ansi.blue("Info"))
println(ansi.yellow("Warning"))
println(ansi.bold("Bold text"))
println(ansi.underline("Underlined"))

println(ansi.bgRed("Red background"))
println(ansi.bgGreen("Green background"))

// Combine
println(ansi.bold(ansi.red("Bold red error!")))
```

### table Module

```versscript
import table

table.print([
    ["Name", "Age", "City"],
    ["Alice", "30", "NYC"],
    ["Bob", "25", "London"],
    ["Charlie", "35", "Tokyo"]
])
// ┌─────────┬─────┬────────┐
// │ Name    │ Age │ City   │
// ├─────────┼─────┼────────┤
// │ Alice   │ 30  │ NYC    │
// │ Bob     │ 25  │ London │
// │ Charlie │ 35  │ Tokyo  │
// └─────────┴─────┴────────┘
```

### args Module

```versscript
import args

var parsed = args.parse(sys.argv())
// verss run app.vs --port 8080 --debug -v
// parsed.port = "8080"
// parsed.debug = true
// parsed.v = true
```

### console Module

```versscript
import console

console.log("Hello!")
console.error("Something went wrong")
console.warn("Be careful")
console.clear()

var name = console.input("Enter name: ")
```

### convert Module

```versscript
import convert

println(convert.toInt("42"))         // 42
println(convert.toFloat("3.14"))     // 3.14
println(convert.toString(100))       // "100"
println(convert.toBool("true"))      // true
println(convert.toHex(255))          // "ff"
println(convert.toBin(42))           // "101010"
println(convert.toOct(8))            // "10"
println(convert.toJson({ a: 1 }))    // '{"a":1}'
```

### fmt Module

```versscript
import fmt

println(fmt.number(1234567.89, 2))           // 1,234,567.89
println(fmt.percent(0.85, 1))                // 85.0%
println(fmt.currency(42.5, "$"))             // $42.50
println(fmt.bytes(1073741824))               // 1.00 GB
println(fmt.duration(90061000))              // 1d 1h 1m 1s
println(fmt.sprintf("Hello %s, you are %d", "Alice", 30))
```

### shell Module

```versscript
import shell

Permissions: allow process.spawn

var output = shell.exec("echo Hello from shell")
println(output)

shell.run("notepad.exe")
```

### input Module

```versscript
import input

var name = input.read("Enter name: ")
var age = input.readInt("Enter age: ")
var price = input.readFloat("Enter price: ")
var confirm = input.confirm("Continue?")

var choice = input.menu(["Option A", "Option B", "Option C"])
println("You chose: " + choice)
```

### async Module

```versscript
import async

var result = async.resolve(42)
println(result)    // 42

var delayed = async.delay(1000, "Done!")
println(delayed)

var all = async.all([
    async.resolve(1),
    async.resolve(2),
    async.resolve(3)
])
println(all)    // [1, 2, 3]
```

### buffer Module

```versscript
import buffer

var buf = buffer.create(1024)
var fromStr = buffer.from("Hello")
println(buffer.toString(fromStr))    // Hello
var combined = buffer.concat(buf, fromStr)
```

### websocket Module

```versscript
import websocket

Permissions: allow net

var ws = websocket.create("wss://echo.websocket.org")
websocket.send(ws, "Hello!")
websocket.close(ws)
```

### scheduler Module

```versscript
import scheduler

scheduler.after(2000, func() {
    println("Executed after 2 seconds")
})

scheduler.interval(1000, func() {
    println("Every second")
})
```

### signal Module

```versscript
import signal

var sig = signal.create("dataReady")
signal.connect(sig, func() {
    println("Data is ready!")
})

// Pipeline
import pipe
var p = pipe.create()
pipe.then(p, func(x) { return x * 2 })
pipe.then(p, func(x) { return x + 1 })
```

### debug Module

```versscript
import debug

debug.inspect({ name: "Alice", age: 30 })
println(debug.type(42))              // integer
println(debug.stackTrace())
println(debug.memoryUsage())
```

### perf Module

```versscript
import perf

var mark = perf.mark()

// Do some work
for (var i = 0; i < 1000000; i = i + 1) {}

var elapsed = perf.measure(mark)
println("Elapsed: " + elapsed + "ms")
```

### progress Module

```versscript
import progress

for (var i = 0; i <= 100; i = i + 5) {
    print("\r" + progress.bar(i, 100, 40))
    sleep(50)
}
println("")
// [████████████████████████████████████████] 100%
```

### diff Module

```versscript
import diff

var d = diff.lines("line1\nline2\nline3", "line1\nmodified\nline3")
println(d)
```

### compress Module

```versscript
import compress

var compressed = compress.rle("AAABBBCCCC")
println(compressed)    // 3A3B4C

var original = compress.unrle(compressed)
println(original)      // AAABBBCCCC
```

### cron Module

```versscript
import cron

var parsed = cron.parse("*/5 * * * *")
println(parsed)    // Every 5 minutes
```

### i18n Module

```versscript
import i18n

i18n.add("en", "greeting", "Hello!")
i18n.add("de", "greeting", "Hallo!")
i18n.add("fr", "greeting", "Bonjour!")

println(i18n.t("en", "greeting"))    // Hello!
println(i18n.t("de", "greeting"))    // Hallo!
println(i18n.t("fr", "greeting"))    // Bonjour!
println(i18n.t("es", "greeting", "Hi!"))  // Hi! (fallback)
```

### Media Modules

```versscript
// Image
import image
var img = image.create(800, 600)
var info = image.info("photo.png")
println(info)    // { width: 800, height: 600, ... }

// Audio
import audio
audio.play("notification.wav")
audio.beep(440, 500)    // 440 Hz for 500ms

// Notification
import notification
notification.show("Alert", "Task completed!")
notification.toast("Info", "Update available")
```

### iter Module

Advanced iteration and functional programming:

```versscript
import iter

var range = iter.range(1, 10)                    // [1..9]
var zipped = iter.zip(["a", "b"], [1, 2])        // [["a",1], ["b",2]]
var enumerated = iter.enumerate(["x", "y", "z"]) // [[0,"x"], [1,"y"], [2,"z"]]
var flat = iter.flatten([[1, 2], [3, [4, 5]]])
var chunks = iter.chunk([1, 2, 3, 4, 5], 2)      // [[1,2], [3,4], [5]]
var unique = iter.unique([1, 2, 2, 3, 3, 3])     // [1, 2, 3]

var items = [
    { name: "Alice", group: "A" },
    { name: "Bob", group: "B" },
    { name: "Charlie", group: "A" }
]
var grouped = iter.groupBy(items, "group")
var sorted = iter.sortBy(items, "name")
```

### State Machine Module

```versscript
import state

var sm = state.create("idle")
state.addTransition(sm, "idle", "start", "running")
state.addTransition(sm, "running", "pause", "paused")
state.addTransition(sm, "paused", "resume", "running")
state.addTransition(sm, "running", "stop", "idle")

println(state.current(sm))    // idle
state.send(sm, "start")
println(state.current(sm))    // running
state.send(sm, "pause")
println(state.current(sm))    // paused
```

### Reactive Module

```versscript
import rx

var counter = rx.create(0)
rx.subscribe(counter, func(value) {
    println("Counter changed to: " + value)
})
```

### Science Modules

```versscript
// Geometry
import geo
var p = geo.point(3, 4)
var rect = geo.rect(0, 0, 10, 5)
var circ = geo.circle(0, 0, 7)
println(geo.area(rect))           // 50
println(geo.perimeter(rect))      // 30
println(geo.area(circ))           // ~153.93

// Physics
import physics
println(physics.velocity(100, 10))         // 10 (v = d/t)
println(physics.force(5, 9.8))             // 49 (F = ma)
println(physics.kinetic(2, 10))            // 100 (½mv²)
println(physics.potential(2, 10, 9.8))     // 196

// Chemistry
import chem
var hydrogen = chem.element("H")
println(hydrogen)    // { symbol: "H", name: "Hydrogen", ... }

// Units
import units
println(units.convert(100, "C", "F"))        // 212
println(units.convert(1, "km", "mi"))        // 0.621...
println(units.convert(1, "kg", "lb"))        // 2.204...
println(units.convert(1, "GB", "MB"))        // 1024
```

### sql Module

```versscript
import sql

var query = sql.select("name, age")
query = sql.from(query, "users")
query = sql.where(query, "age > 18")

println(sql.build(query))    // SELECT name, age FROM users WHERE age > 18
```

### Linear Algebra Modules

```versscript
// Matrix
import matrix
var m = matrix.create(3, 3, 0)
var id = matrix.identity(3)
var product = matrix.multiply(m, id)
var t = matrix.transpose(m)

// Vector
import vec
var v1 = vec.create(1, 2, 3)
var v2 = vec.create(4, 5, 6)

println(vec.add(v1, v2))          // {x: 5, y: 7, z: 9}
println(vec.dot(v1, v2))          // 32
println(vec.cross(v1, v2))        // {x: -3, y: 6, z: -3}
println(vec.magnitude(v1))        // 3.741...
println(vec.normalize(v1))        // unit vector
println(vec.scale(v1, 2))         // {x: 2, y: 4, z: 6}
```

### window Module

Create native GUI windows with HTML/CSS/JS rendering:

```versscript
import window

var win = window.create({
    title: "My App",
    width: 800,
    height: 600,
    mode: "html"
})

var htmlContent = "<!DOCTYPE html>
<html>
<head>
    <style>
        body { background: #1a1a2e; color: white; font-family: sans-serif; }
        h1 { text-align: center; color: #e94560; }
    </style>
</head>
<body>
    <h1>Hello from Versscript!</h1>
    <p>This is a native GUI window.</p>
</body>
</html>"

window.setContent(win, htmlContent)
window.show(win)
```

---

## Discord Module

The Discord module is a complete bot framework written entirely in Versscript. It supports message commands, slash commands, embeds, reactions, webhooks, and the full Discord REST API.

<a id="discord-getting-started"></a>
### Getting Started

1. Go to [Discord Developer Portal](https://discord.com/developers/applications)
2. Create a **New Application**
3. Copy the **Application ID** from General Information
4. Go to **Bot** tab → **Reset Token** → copy the token
5. Enable **Privileged Gateway Intents**:
   - MESSAGE CONTENT INTENT
   - SERVER MEMBERS INTENT (optional)
6. Go to **OAuth2 → URL Generator**:
   - Scopes: `bot`, `applications.commands`
   - Permissions: Send Messages, Read Message History, Add Reactions
7. Invite the bot to your server

Create a `.env` file:

```env
DISCORD_TOKEN=your_bot_token_here
APPLICATION_ID=your_application_id_here
```

Minimal bot:

```versscript
<settings: commentMode=javascript>
Permissions: allow net

import discord
import env

env.load()
var token = env.get("DISCORD_TOKEN")

var client = discord.Client({
    intents: discord.Intents.Guilds + discord.Intents.GuildMessages + discord.Intents.MessageContent
})

client.on("ready", func(bot) {
    println("Bot online as " + bot.user.username)
})

client.on("messageCreate", func(msg) {
    if (msg.author.bot) return null
    if (msg.content == "!hello") {
        msg.reply("Hello! 👋")
    }
})

client.login(token)
```

```bash
verss run bot.vs --dev
```

<a id="discord-client"></a>
### Client

```versscript
// Create a client with intents
var client = discord.Client({
    intents: discord.Intents.Guilds
           + discord.Intents.GuildMessages
           + discord.Intents.MessageContent
           + discord.Intents.GuildMembers
})

// Or pass intents as a number
var client = discord.Client(32767)

// Register event handlers
client.on("ready", handler)
client.on("messageCreate", handler)
client.on("interactionCreate", handler)
client.on("error", handler)

// Connect to Discord
client.login(token)

// Access bot user (after ready)
println(client.user.username)
println(client.user.id)

// Disconnect
client.destroy()
```

<a id="discord-events"></a>
### Events

| Event Name | Handler Argument | Description |
|---|---|---|
| `ready` | `client` | Bot connected and ready |
| `messageCreate` / `message` | `message` | New message received |
| `messageUpdate` | `message` | Message edited |
| `messageDelete` | `data` | Message deleted |
| `interactionCreate` | `interaction` | Slash command / button / modal |
| `guildCreate` | `data` | Bot joined a server |
| `guildDelete` | `data` | Bot left a server |
| `guildMemberAdd` | `data` | Member joined |
| `guildMemberRemove` | `data` | Member left |
| `channelCreate` | `data` | Channel created |
| `channelDelete` | `data` | Channel deleted |
| `messageReactionAdd` | `data` | Reaction added |
| `messageReactionRemove` | `data` | Reaction removed |
| `typingStart` | `data` | User started typing |
| `presenceUpdate` | `data` | User presence changed |
| `voiceStateUpdate` | `data` | Voice state changed |
| `error` | `errorString` | Gateway error |

<a id="discord-message-object"></a>
### Message Object

Message objects are created automatically for `messageCreate` and `messageUpdate` events.

**Properties:**

| Property | Type | Description |
|---|---|---|
| `msg.id` | string | Message ID |
| `msg.content` | string | Message text |
| `msg.channel_id` | string | Channel ID |
| `msg.guild_id` | string | Guild (server) ID |
| `msg.timestamp` | string | ISO timestamp |
| `msg.author.id` | string | Author's user ID |
| `msg.author.username` | string | Author's username |
| `msg.author.discriminator` | string | Author's discriminator |
| `msg.author.bot` | boolean | Is bot? |
| `msg.author.avatar` | string | Avatar hash |

**Methods:**

| Method | Description |
|---|---|
| `msg.reply(text)` | Reply to this message (with reference) |
| `msg.react(emoji)` | Add reaction emoji |
| `msg.delete()` | Delete this message |
| `msg.edit(newText)` | Edit this message |
| `msg.channel.send(text)` | Send to same channel |

```versscript
client.on("messageCreate", func(msg) {
    if (msg.author.bot) return null

    if (msg.content == "!hello") {
        msg.reply("Hello, " + msg.author.username + "! 👋")
    }

    if (msg.content == "!react") {
        msg.react("👍")
    }

    if (msg.content == "!announce") {
        msg.channel.send("📢 This is an announcement!")
        msg.delete()
    }
})
```

<a id="discord-interaction-object"></a>
### Interaction Object

Interaction objects are created for `interactionCreate` events (slash commands, buttons, modals).

**Properties:**

| Property | Type | Description |
|---|---|---|
| `interaction.id` | string | Interaction ID |
| `interaction.type` | int | Interaction type (see constants) |
| `interaction.token` | string | Interaction token |
| `interaction.guildId` | string | Guild ID |
| `interaction.channelId` | string | Channel ID |
| `interaction.applicationId` | string | Application ID |
| `interaction.commandName` | string | Slash command name |
| `interaction.commandId` | string | Command ID |
| `interaction.options` | array | Command options |
| `interaction.user.id` | string | User ID |
| `interaction.user.username` | string | Username |
| `interaction.member` | object | Guild member data |

**Methods:**

| Method | Description |
|---|---|
| `interaction.reply(content, options?)` | Respond to the interaction |
| `interaction.deferReply(options?)` | Acknowledge, reply later |
| `interaction.editReply(content, options?)` | Edit the original response |
| `interaction.followUp(content, options?)` | Send a follow-up message |
| `interaction.isCommand()` | Is this a slash command? |
| `interaction.isChatInputCommand()` | Is this a chat input command? |
| `interaction.getOption(name)` | Get option value by name |
| `interaction.channel.send(text)` | Send to interaction channel |

```versscript
client.on("interactionCreate", func(interaction) {
    if (!interaction.isCommand()) return null

    if (interaction.commandName == "ping") {
        interaction.reply("🏓 Pong!", null)
    }

    if (interaction.commandName == "greet") {
        var name = interaction.getOption("name")
        interaction.reply("Hello, " + name + "! 👋", null)
    }

    if (interaction.commandName == "secret") {
        // Ephemeral reply (only visible to the user)
        interaction.reply("This is a secret! 🤫", { ephemeral: true })
    }

    if (interaction.commandName == "process") {
        // Deferred reply for long operations
        interaction.deferReply(null)
        // ... do work ...
        interaction.editReply("Done! ✅", null)
    }
})
```

<a id="discord-slash-commands"></a>
### Slash Commands

**Registration functions:**

| Function | Description |
|---|---|
| `discord.registerCommand(token, appId, command)` | Register a global slash command |
| `discord.registerGuildCommand(token, appId, guildId, command)` | Register a guild command |
| `discord.registerCommands(token, appId, commands)` | Bulk overwrite all global commands |
| `discord.registerGuildCommands(token, appId, guildId, commands)` | Bulk overwrite all guild commands |
| `discord.getCommands(token, appId)` | List all global commands |
| `discord.getGuildCommands(token, appId, guildId)` | List all guild commands |
| `discord.editCommand(token, appId, cmdId, command)` | Edit a global command |
| `discord.editGuildCommand(token, appId, guildId, cmdId, command)` | Edit a guild command |
| `discord.deleteCommand(token, appId, commandId)` | Delete a global command |
| `discord.deleteGuildCommand(token, appId, guildId, commandId)` | Delete a guild command |
| `discord.deleteAllCommands(token, appId)` | Delete all global commands |
| `discord.deleteAllGuildCommands(token, appId, guildId)` | Delete all guild commands |

> **Note:** Global commands can take up to 1 hour to propagate. Guild commands update instantly — use them for testing.

```versscript
// Register a single command
discord.registerCommand(token, appId, {
    name: "ping",
    description: "Check if the bot is alive",
    type: 1
})

// Bulk register (overwrites all existing commands)
discord.registerCommands(token, appId, [
    { name: "ping", description: "Check bot", type: 1 },
    { name: "info", description: "Bot info", type: 1 }
])

// Delete all commands
discord.deleteAllCommands(token, appId)
```

<a id="discord-slashcommandbuilder"></a>
### SlashCommandBuilder

A fluent builder for creating slash commands (discord.js-style):

```versscript
var cmd = discord.SlashCommandBuilder()
    .setName("greet")
    .setDescription("Greet someone")
    .addStringOption("name", "Who to greet", true, null)
    .addBooleanOption("private", "Send as ephemeral?", false, null)
```

**Builder methods:**

| Method | Description |
|---|---|
| `.setName(name)` | Set command name |
| `.setDescription(desc)` | Set command description |
| `.setDMPermission(allowed)` | Allow in DMs? |
| `.setNSFW(nsfw)` | Mark as NSFW |
| `.setDefaultMemberPermissions(perms)` | Required permissions |
| `.addStringOption(name, desc, required?, extra?)` | String option |
| `.addIntegerOption(name, desc, required?, extra?)` | Integer option |
| `.addBooleanOption(name, desc, required?, extra?)` | Boolean option |
| `.addUserOption(name, desc, required?, extra?)` | User option |
| `.addChannelOption(name, desc, required?, extra?)` | Channel option |
| `.addRoleOption(name, desc, required?, extra?)` | Role option |
| `.addMentionableOption(name, desc, required?, extra?)` | Mentionable option |
| `.addNumberOption(name, desc, required?, extra?)` | Number option |
| `.addAttachmentOption(name, desc, required?, extra?)` | Attachment option |
| `.addSubcommand(name, desc, optionsFn?)` | Subcommand |
| `.addSubcommandGroup(name, desc, groupFn?)` | Subcommand group |
| `.toJSON()` | Export clean object (strips methods) |

**Extra option properties:**

The `extra` parameter is an object that can contain:

| Property | Applies To | Description |
|---|---|---|
| `choices` | String, Integer, Number | Array of `{ name, value }` |
| `min_value` | Integer, Number | Minimum value |
| `max_value` | Integer, Number | Maximum value |
| `min_length` | String | Minimum length |
| `max_length` | String | Maximum length |
| `autocomplete` | String, Integer, Number | Enable autocomplete |
| `channel_types` | Channel | Allowed channel types |

**Examples:**

```versscript
// Simple command
var ping = discord.SlashCommandBuilder()
    .setName("ping")
    .setDescription("Check if the bot is alive")

// Command with options
var roll = discord.SlashCommandBuilder()
    .setName("roll")
    .setDescription("Roll a dice")
    .addIntegerOption("sides", "Number of sides", false, {
        min_value: 2,
        max_value: 100
    })

// Command with choices
var color = discord.SlashCommandBuilder()
    .setName("color")
    .setDescription("Pick a color")
    .addStringOption("color", "Your favorite color", true, {
        choices: [
            { name: "Red", value: "red" },
            { name: "Green", value: "green" },
            { name: "Blue", value: "blue" }
        ]
    })

// Command with subcommands
var settings = discord.SlashCommandBuilder()
    .setName("settings")
    .setDescription("Manage settings")
    .addSubcommand("view", "View current settings", null)
    .addSubcommand("set", "Change a setting", func(sub) {
        sub.addStringOption("key", "Setting name", true, null)
        sub.addStringOption("value", "Setting value", true, null)
    })

// Admin-only command
var ban = discord.SlashCommandBuilder()
    .setName("ban")
    .setDescription("Ban a user")
    .setDefaultMemberPermissions(discord.PermissionFlags.BanMembers)
    .addUserOption("user", "User to ban", true, null)
    .addStringOption("reason", "Ban reason", false, null)

// Bulk register all commands
discord.registerCommands(token, appId, [ping, roll, color, settings, ban])
```

<a id="discord-embeds"></a>
### Embeds

```versscript
// Create an embed with Embed builder
var embed = discord.Embed()
    .setTitle("Server Info")
    .setDescription("Welcome to our server!")
    .setColor(0x5865F2)    // Discord blurple
    .setThumbnail("https://example.com/icon.png")
    .setImage("https://example.com/banner.png")
    .addField("Members", "1,234", true)
    .addField("Online", "567", true)
    .addField("Channels", "42", true)
    .setFooter("Powered by Versscript", "https://example.com/icon.png")
    .setAuthor("Bot Name", "https://example.com/avatar.png")
    .setTimestamp("2026-03-14T00:00:00Z")

// Send embed with a message
var body = discord._buildMessageBody("Here's the info:", embed, null)
discord._apiRequest("POST", "/channels/" + channelId + "/messages", token, body)

// Use in interaction reply
interaction.reply("Here's the info:", { embeds: [embed] })
```

**Embed builder methods (all chainable):**

| Method | Description |
|---|---|
| `.setTitle(text)` | Set title |
| `.setDescription(text)` | Set description |
| `.setColor(hexInt)` | Set sidebar color |
| `.setURL(url)` | Set title URL |
| `.setTimestamp(iso)` | Set timestamp |
| `.setFooter(text, iconUrl?)` | Set footer |
| `.setImage(url)` | Set main image |
| `.setThumbnail(url)` | Set thumbnail |
| `.setAuthor(name, iconUrl?, url?)` | Set author |
| `.addField(name, value, inline?)` | Add field |

<a id="discord-rest-api"></a>
### REST API Functions

**Channel Operations:**

| Function | Description |
|---|---|
| `discord.send(token, channelId, content)` | Send message |
| `discord.reply(token, channelId, msgId, content)` | Reply to message |
| `discord.editMessage(token, channelId, msgId, content)` | Edit message |
| `discord.deleteMessage(token, channelId, msgId)` | Delete message |
| `discord.getMessages(token, channelId, limit?)` | Get messages (default 50) |
| `discord.getMessage(token, channelId, msgId)` | Get single message |

**Guild Operations:**

| Function | Description |
|---|---|
| `discord.getGuild(token, guildId)` | Get guild info |
| `discord.getGuilds(token)` | Get bot's guilds |
| `discord.getChannels(token, guildId)` | Get guild channels |
| `discord.getChannel(token, channelId)` | Get channel info |
| `discord.createChannel(token, guildId, options)` | Create channel |
| `discord.deleteChannel(token, channelId)` | Delete channel |

**Member Operations:**

| Function | Description |
|---|---|
| `discord.getMembers(token, guildId, limit?)` | Get members |
| `discord.getMember(token, guildId, userId)` | Get single member |
| `discord.kickMember(token, guildId, userId)` | Kick member |
| `discord.banMember(token, guildId, userId, deleteSeconds?)` | Ban member |
| `discord.unbanMember(token, guildId, userId)` | Unban member |

**Role Operations:**

| Function | Description |
|---|---|
| `discord.getRoles(token, guildId)` | Get all roles |
| `discord.createRole(token, guildId, options)` | Create role |
| `discord.addRole(token, guildId, userId, roleId)` | Add role to member |
| `discord.removeRole(token, guildId, userId, roleId)` | Remove role |

**Reaction Operations:**

| Function | Description |
|---|---|
| `discord.addReaction(token, channelId, msgId, emoji)` | Add reaction |
| `discord.removeReaction(token, channelId, msgId, emoji)` | Remove reaction |

**User Operations:**

| Function | Description |
|---|---|
| `discord.getUser(token, userId)` | Get user info |
| `discord.getBotUser(token)` | Get bot's own user |

<a id="discord-constants"></a>
### Constants

**Intents:**

| Constant | Value |
|---|---|
| `discord.Intents.Guilds` | 1 |
| `discord.Intents.GuildMembers` | 2 |
| `discord.Intents.GuildModeration` | 4 |
| `discord.Intents.GuildEmojisAndStickers` | 8 |
| `discord.Intents.GuildIntegrations` | 16 |
| `discord.Intents.GuildWebhooks` | 32 |
| `discord.Intents.GuildInvites` | 64 |
| `discord.Intents.GuildVoiceStates` | 128 |
| `discord.Intents.GuildPresences` | 256 |
| `discord.Intents.GuildMessages` | 512 |
| `discord.Intents.GuildMessageReactions` | 1024 |
| `discord.Intents.GuildMessageTyping` | 2048 |
| `discord.Intents.DirectMessages` | 4096 |
| `discord.Intents.DirectMessageReactions` | 8192 |
| `discord.Intents.DirectMessageTyping` | 16384 |
| `discord.Intents.MessageContent` | 32768 |
| `discord.Intents.GuildScheduledEvents` | 65536 |
| `discord.Intents.AutoModerationConfiguration` | 1048576 |
| `discord.Intents.AutoModerationExecution` | 2097152 |
| `discord.Intents.All` | 4194303 |

**Channel Types:**

| Constant | Value |
|---|---|
| `discord.ChannelType.GuildText` | 0 |
| `discord.ChannelType.DM` | 1 |
| `discord.ChannelType.GuildVoice` | 2 |
| `discord.ChannelType.GroupDM` | 3 |
| `discord.ChannelType.GuildCategory` | 4 |
| `discord.ChannelType.GuildAnnouncement` | 5 |
| `discord.ChannelType.GuildStageVoice` | 13 |
| `discord.ChannelType.GuildForum` | 15 |

**Interaction Types:**

| Constant | Value |
|---|---|
| `discord.InteractionType.Ping` | 1 |
| `discord.InteractionType.ApplicationCommand` | 2 |
| `discord.InteractionType.MessageComponent` | 3 |
| `discord.InteractionType.ApplicationCommandAutocomplete` | 4 |
| `discord.InteractionType.ModalSubmit` | 5 |

**Interaction Response Types:**

| Constant | Value |
|---|---|
| `discord.InteractionResponseType.Pong` | 1 |
| `discord.InteractionResponseType.ChannelMessageWithSource` | 4 |
| `discord.InteractionResponseType.DeferredChannelMessageWithSource` | 5 |
| `discord.InteractionResponseType.DeferredUpdateMessage` | 6 |
| `discord.InteractionResponseType.UpdateMessage` | 7 |
| `discord.InteractionResponseType.ApplicationCommandAutocompleteResult` | 8 |
| `discord.InteractionResponseType.Modal` | 9 |

**Application Command Types:**

| Constant | Value |
|---|---|
| `discord.ApplicationCommandType.ChatInput` | 1 |
| `discord.ApplicationCommandType.User` | 2 |
| `discord.ApplicationCommandType.Message` | 3 |

**Application Command Option Types:**

| Constant | Value |
|---|---|
| `discord.ApplicationCommandOptionType.SubCommand` | 1 |
| `discord.ApplicationCommandOptionType.SubCommandGroup` | 2 |
| `discord.ApplicationCommandOptionType.String` | 3 |
| `discord.ApplicationCommandOptionType.Integer` | 4 |
| `discord.ApplicationCommandOptionType.Boolean` | 5 |
| `discord.ApplicationCommandOptionType.User` | 6 |
| `discord.ApplicationCommandOptionType.Channel` | 7 |
| `discord.ApplicationCommandOptionType.Role` | 8 |
| `discord.ApplicationCommandOptionType.Mentionable` | 9 |
| `discord.ApplicationCommandOptionType.Number` | 10 |
| `discord.ApplicationCommandOptionType.Attachment` | 11 |

**Permission Flags:**

| Flag | Value |
|---|---|
| `discord.PermissionFlags.CreateInstantInvite` | 1 |
| `discord.PermissionFlags.KickMembers` | 2 |
| `discord.PermissionFlags.BanMembers` | 4 |
| `discord.PermissionFlags.Administrator` | 8 |
| `discord.PermissionFlags.ManageChannels` | 16 |
| `discord.PermissionFlags.ManageGuild` | 32 |
| `discord.PermissionFlags.AddReactions` | 64 |
| `discord.PermissionFlags.ViewAuditLog` | 128 |
| `discord.PermissionFlags.SendMessages` | 2048 |
| `discord.PermissionFlags.SendTTSMessages` | 4096 |
| `discord.PermissionFlags.ManageMessages` | 8192 |
| `discord.PermissionFlags.EmbedLinks` | 16384 |
| `discord.PermissionFlags.AttachFiles` | 32768 |
| `discord.PermissionFlags.ReadMessageHistory` | 65536 |
| `discord.PermissionFlags.MentionEveryone` | 131072 |
| `discord.PermissionFlags.UseExternalEmojis` | 262144 |
| `discord.PermissionFlags.Connect` | 1048576 |
| `discord.PermissionFlags.Speak` | 2097152 |
| `discord.PermissionFlags.MuteMembers` | 4194304 |
| `discord.PermissionFlags.DeafenMembers` | 8388608 |
| `discord.PermissionFlags.MoveMembers` | 16777216 |
| `discord.PermissionFlags.ManageRoles` | 268435456 |
| `discord.PermissionFlags.ManageWebhooks` | 536870912 |

**Activity Types:**

| Constant | Value |
|---|---|
| `discord.ActivityType.Playing` | 0 |
| `discord.ActivityType.Streaming` | 1 |
| `discord.ActivityType.Listening` | 2 |
| `discord.ActivityType.Watching` | 3 |
| `discord.ActivityType.Custom` | 4 |
| `discord.ActivityType.Competing` | 5 |

<a id="discord-utility-functions"></a>
### Utility Functions

| Function | Description |
|---|---|
| `discord.snowflakeToDate(id)` | Convert snowflake ID to timestamp |
| `discord.formatEmoji(name, id, animated)` | Format custom emoji string |
| `discord.mentionUser(userId)` | `<@userId>` |
| `discord.mentionChannel(channelId)` | `<#channelId>` |
| `discord.mentionRole(roleId)` | `<@&roleId>` |
| `discord.timestamp(unixSec, style?)` | Discord timestamp format |
| `discord.codeBlock(text, lang?)` | Wrap in code block |
| `discord.inlineCode(text)` | Wrap in inline code |

```versscript
println(discord.mentionUser("123456789"))     // <@123456789>
println(discord.mentionChannel("987654321"))  // <#987654321>
println(discord.codeBlock("var x = 42", "versscript"))
// ```versscript
// var x = 42
// ```
println(discord.timestamp(1710374400, "R"))   // <t:1710374400:R> (relative)
```

**Timestamp styles:** `t` (short time), `T` (long time), `d` (short date), `D` (long date), `f` (short datetime), `F` (long datetime), `R` (relative)

<a id="discord-webhooks"></a>
### Webhooks

```versscript
discord.executeWebhook(
    "https://discord.com/api/webhooks/ID/TOKEN",
    "Hello from webhook!",
    { username: "Custom Bot", avatar_url: "https://example.com/avatar.png" }
)
```

<a id="discord-full-bot-example"></a>
### Full Bot Example

```versscript
// Complete Discord Bot with prefix commands and slash commands
<settings: commentMode=javascript>
Permissions: allow net

import discord
import math
import time
import env

env.load()
var token = env.get("DISCORD_TOKEN")
var appId = env.get("APPLICATION_ID")
var PREFIX = "!"
var startTime = time.now()

var client = discord.Client({
    intents: discord.Intents.Guilds
           + discord.Intents.GuildMessages
           + discord.Intents.MessageContent
})

// ── Ready: register slash commands ──
client.on("ready", func(bot) {
    println("Online as " + bot.user.username)

    if (appId != null && appId != "") {
        var ping = discord.SlashCommandBuilder()
            .setName("ping")
            .setDescription("Check if bot is alive")

        var say = discord.SlashCommandBuilder()
            .setName("say")
            .setDescription("Make the bot say something")
            .addStringOption("text", "The message", true, null)

        var roll = discord.SlashCommandBuilder()
            .setName("roll")
            .setDescription("Roll a die")
            .addIntegerOption("sides", "Number of sides", false, {
                min_value: 2, max_value: 1000
            })

        discord.registerCommands(token, appId, [ping, say, roll])
        println("Slash commands registered!")
    }
})

// ── Prefix commands ──
client.on("messageCreate", func(msg) {
    if (msg.author.bot) return null
    if (len(msg.content) < 1) return null
    if (substring(msg.content, 0, 1) != PREFIX) return null

    var parts = split(substring(msg.content, 1, len(msg.content)), " ")
    var cmd = toLower(parts[0])

    if (cmd == "ping") {
        msg.reply("🏓 Pong!")
    }
    if (cmd == "roll") {
        var n = math.floor(math.random() * 100) + 1
        msg.reply("🎲 You rolled **" + toString(n) + "**!")
    }
    if (cmd == "uptime") {
        var sec = (time.now() - startTime) / 1000
        msg.reply("⏱ " + toString(math.floor(sec)) + " seconds")
    }
})

// ── Slash commands ──
client.on("interactionCreate", func(interaction) {
    if (!interaction.isCommand()) return null

    if (interaction.commandName == "ping") {
        interaction.reply("🏓 Pong!", null)
    }
    if (interaction.commandName == "say") {
        var text = interaction.getOption("text")
        interaction.reply(text, null)
    }
    if (interaction.commandName == "roll") {
        var sides = interaction.getOption("sides")
        if (sides == null) sides = 100
        var n = math.floor(math.random() * sides) + 1
        interaction.reply("🎲 **" + toString(n) + "** (1-" + toString(sides) + ")", null)
    }
})

client.on("error", func(err) {
    println("[ERROR] " + err)
})

client.login(token)
```

---

## Compiler

Compile Versscript files to standalone executables:

```bash
# Basic compilation
verss compile app.vs -o app

# Standalone executable (bundles runtime)
verss compile app.vs -o app --independent

# Smaller exe (requires verss in PATH)
verss compile app.vs -o app --dependent

# GUI application (hide console window)
verss compile app.vs -o app --no-window

# With optimization
verss compile app.vs -o app -O2
```

**Optimization levels:**

| Level | Description |
|---|---|
| `-O0` | No optimization (fastest compile) |
| `-O1` | Basic optimization |
| `-O2` | Standard optimization |
| `-O3` | Aggressive optimization |

---

## Obfuscator

Protect your source code with Versscript's built-in obfuscator:

```bash
verss obfuscate app.vs -o app_protected.vs
```

**Obfuscation features:**
- **Variable renaming** — replaces meaningful names with random identifiers
- **String encoding** — encodes string literals to hide secrets
- **Dead code insertion** — adds non-functional code to confuse reverse engineering

**Options:**

| Flag | Description |
|---|---|
| `--no-rename` | Keep original variable names |
| `--no-strings` | Don't encode string literals |
| `--no-deadcode` | Don't insert dead code |

```bash
# Full obfuscation
verss obfuscate bot.vs -o bot_obf.vs

# Only rename variables, don't touch strings
verss obfuscate bot.vs -o bot_obf.vs --no-strings --no-deadcode
```

---

## Debugger

Versscript includes a Debug Adapter Protocol (DAP) compatible debugger that integrates with VS Code.

**Features:**
- Breakpoints (line-based)
- Step over / Step into / Step out
- Variable inspection
- Call stack navigation
- Watch expressions
- Integrated with VS Code via the Versscript extension

**Usage in VS Code:**
1. Install the Versscript VS Code extension
2. Open a `.vs` file
3. Set breakpoints by clicking in the gutter
4. Press **F5** or use **Run → Start Debugging**

**CLI debugger:**

```bash
verss debug script.vs
```

---

## Memory Manager

Versscript provides a built-in memory management system for creating named memory blocks:

```versscript
<settings: ram: 4096mb>
Permissions: allow memory.allocate

// Allocate a named block
var cache = ram.allocate("cache", 2048)

// Store and retrieve values
ram.store(cache, "user:1", "Alice")
ram.store(cache, "user:2", "Bob")

println(ram.get(cache, "user:1"))    // Alice
println(ram.keys(cache))            // ["user:1", "user:2"]
println(ram.used(cache))            // usage info
println(ram.stats())                // global memory stats

// Cleanup
ram.clear(cache)
ram.free(cache)
```

---

## Security & Sandbox

Scripts must ask before they touch files, sockets or input devices, and runaway loops and recursion stop with an error (`maxIterations`, `maxCallDepth`):

```versscript
Permissions {
    allow file          // file.read, file.write, file.delete, ...
    deny file.delete    // the most specific rule wins
    allow net.http
}
```

Running programs (`shell`, `exec`, `system`, `process`) needs `allow process.exec`, and loading a DLL with `cpp.load` needs `allow cpp`. The full list of names is in [docs/permissions.md](docs/permissions.md).

Use `--dev` to bypass all restrictions during development.

---

## Instance Manager

Create isolated execution instances:

```versscript
<settings: instances: 32>

instance worker {
    // Code runs in its own scope
    var result = heavyComputation()
    println("Worker done: " + result)
}
```

Features:
- Named instances
- Thread-safe operations
- Isolated environments
- Instance lifecycle management

---

## VS Code Extension

The Versscript VS Code extension provides a full development experience.

**Install:**
1. Open VS Code
2. Go to Extensions
3. Install from the provided `.vsix` file:
   ```
   code --install-extension versscript-1.4.0.vsix
   ```

**Features:**
- **Syntax highlighting** for `.vs` and `.verss` files
- **IntelliSense** — autocomplete for all 500+ built-in functions
- **Code snippets** — quick templates for common patterns
- **Debugging** — set breakpoints, step through, inspect variables
- **Custom file icons** — distinct icons for Versscript files
- **Language configuration** — bracket matching, auto-closing pairs, commenting

**Snippets include:**
- `func` — function template
- `class` — class template
- `for` — for loop
- `foreach` — foreach loop
- `while` — while loop
- `if` — if/else template
- `try` — try/catch template
- `import` — import statement
- `println` — print line
- And many more...

---

## Configuration Files

> **Full documentation:** See [`docs/SETTINGS.md`](docs/SETTINGS.md) for the complete settings reference, including all available keys, profiles, permission blocks, and configuration file format.

### versscript.vconf

Project-level configuration:

```ini
[project]
name = MyApp
version = 1.0.0
entry = src/main.vs

[settings]
ram = 2048mb
instances = 16
commentMode = javascript
strictMode = true

[permissions]
allow = file.read, file.write, net.http
deny = process.spawn

[scripts]
start = src/main.vs
test = tests/run.vs
build = scripts/build.vs
```

### .env

Environment variables (loaded with `env.load()`):

```env
DISCORD_TOKEN=your_token_here
APPLICATION_ID=your_app_id_here
API_KEY=secret_key
PORT=8080
DEBUG=false
```

---

## Examples

The `examples/` directory contains working examples:

| File | Description |
|---|---|
| `hello.vs` | Hello World + language tour |
| `classes.vs` | OOP: classes, inheritance, methods |
| `calculator.vs` | CLI calculator |
| `calculator_gui.vs` | GUI calculator with HTML/CSS |
| `server.vs` | HTTP server with routing |
| `crypto.vs` | Cryptography (SHA-256, MD5, AES) |
| `database.vs` | Key-value database |
| `instances.vs` | Instance manager |
| `discord_bot/main.vs` | Full Discord bot with prefix + slash commands |
| `sample_all_modules.vs` | Comprehensive module demo |

Run any example:

```bash
cd examples
verss run hello.vs
verss run calculator_gui.vs --dev
verss run discord_bot/main.vs --dev
```

### 50 Project Examples

The `examples/projects/` directory contains **50 complete project tutorials** organized by difficulty, each with working source code and a step-by-step README guide.

**Beginner (1–10):** Hello World, Number Guessing Game, Todo List CLI, Calculator, Web Server, REST API, Static Site Generator, Chat Server, File Manager CLI, Password Generator

**Intermediate (11–25):** Markdown Parser, JSON Database, Discord Bot, URL Shortener, Port Scanner, Encryption Tool, Log Analyzer, CSV Processor, Countdown Timer, Unit Converter, Quiz App GUI, Contact Book, Weather Dashboard, Blog Engine, Task Scheduler

**Advanced (26–40):** Text Adventure Game, Morse Code Translator, Matrix Rain Effect, Hash Cracker (Educational), Web Scraper, Form Builder, Color Palette Generator, Mini Shell, Config Manager, File Watcher, Fibonacci Art, Student Grade System, Inventory System, Regex Tester (Web), Binary/Hex Converter

**Expert (41–50):** RPG Battle System, API Gateway, Template Engine, Rate Limiter, Event System, Plugin Loader, GUI Notepad, Crypto Wallet Simulator, Mini Compiler, Full-Stack App

Browse all projects: [`examples/projects/README.md`](examples/projects/README.md)

---

## Project Structure

```
Versscript/
├── src/                        # Source code
│   ├── main.cpp                # CLI entry point
│   ├── lexer/                  # Tokenizer
│   │   └── lexer.cpp
│   ├── parser/                 # AST generator
│   │   └── parser.cpp
│   ├── runtime/                # Execution engine
│   │   ├── runtime.cpp
│   │   ├── environment.cpp
│   │   └── value.cpp
│   ├── builtins/               # Built-in functions (500+)
│   │   └── builtins.cpp
│   ├── modules/                # Module system
│   │   ├── module_loader.cpp
│   │   └── extended_modules.cpp
│   ├── memory/                 # Memory management
│   │   └── memory_manager.cpp
│   ├── permissions/            # Permission system
│   │   └── permissions.cpp
│   ├── security/               # Sandbox
│   │   └── sandbox.cpp
│   ├── instances/              # Instance manager
│   │   └── instance_manager.cpp
│   ├── compiler/               # Compiler
│   │   └── compiler.cpp
│   ├── debugger/               # DAP debugger
│   │   └── debugger.cpp
│   └── vsnativemodules/        # Native .vs modules
│       └── discord.vs
├── build/                      # Build output
│   ├── verss.exe
│   └── vsnativemodules/
├── examples/                   # Example scripts
├── docs/                       # Documentation
├── docs-site/                  # Documentation website
├── vscode-extension/           # VS Code extension
├── installer/                  # Installer scripts & exe
├── CMakeLists.txt              # CMake build config
└── .gitignore
```

---

## Advanced Tutorials

### Tutorial 1: Building a REST API

Create a full REST API with routing, JSON responses, and error handling:

```versscript
// api_server.vs — REST API Server
<settings: commentMode=javascript>
Permissions: allow net

import server
import json
import time
import crypto

// ── In-memory data store ──
var users = []
var nextId = 1

func findUser(id) {
    foreach (user in users) {
        if (user.id == id) return user
    }
    return null
}

func findUserIndex(id) {
    for (var i = 0; i < users.length(); i = i + 1) {
        if (users[i].id == id) return i
    }
    return -1
}

// ── Create server ──
var app = server.create(3000)

// ── GET /api/users — List all users ──
server.route(app, "GET", "/api/users", func(req) {
    return {
        status: 200,
        body: json.stringify({
            count: users.length(),
            data: users
        })
    }
})

// ── GET /api/users/:id — Get single user ──
server.route(app, "GET", "/api/users/:id", func(req) {
    var user = findUser(toInt(req.params.id))
    if (user == null) {
        return {
            status: 404,
            body: json.stringify({ error: "User not found" })
        }
    }
    return { status: 200, body: json.stringify(user) }
})

// ── POST /api/users — Create user ──
server.route(app, "POST", "/api/users", func(req) {
    var data = json.parse(req.body)
    var user = {
        id: nextId,
        name: data.name,
        email: data.email,
        createdAt: time.datetime()
    }
    nextId = nextId + 1
    users.push(user)
    return {
        status: 201,
        body: json.stringify(user)
    }
})

// ── PUT /api/users/:id — Update user ──
server.route(app, "PUT", "/api/users/:id", func(req) {
    var idx = findUserIndex(toInt(req.params.id))
    if (idx == -1) {
        return {
            status: 404,
            body: json.stringify({ error: "User not found" })
        }
    }
    var data = json.parse(req.body)
    if (data.name != null) users[idx].name = data.name
    if (data.email != null) users[idx].email = data.email
    users[idx].updatedAt = time.datetime()
    return { status: 200, body: json.stringify(users[idx]) }
})

// ── DELETE /api/users/:id — Delete user ──
server.route(app, "DELETE", "/api/users/:id", func(req) {
    var idx = findUserIndex(toInt(req.params.id))
    if (idx == -1) {
        return {
            status: 404,
            body: json.stringify({ error: "User not found" })
        }
    }
    var deleted = users[idx]
    users.splice(idx, 1)
    return {
        status: 200,
        body: json.stringify({ message: "Deleted", user: deleted })
    }
})

// ── GET /api/health — Health check ──
server.route(app, "GET", "/api/health", func(req) {
    return {
        status: 200,
        body: json.stringify({
            status: "healthy",
            uptime: time.elapsed(),
            users: users.length()
        })
    }
})

println("API Server running on http://localhost:3000")
server.listen(app)
```

### Tutorial 2: Building a CLI Tool

```versscript
// todo_cli.vs — Command-line Todo Manager
Permissions: allow file.read, file.write

import json
import time
import ansi
import table
import args

var TODO_FILE = "todos.json"

// ── Load/Save ──
func loadTodos() {
    if (fs.exists(TODO_FILE)) {
        return json.parse(fs.readFile(TODO_FILE))
    }
    return []
}

func saveTodos(todos) {
    fs.writeFile(TODO_FILE, json.stringify(todos))
}

// ── Commands ──
func addTodo(text) {
    var todos = loadTodos()
    todos.push({
        id: todos.length() + 1,
        text: text,
        done: false,
        createdAt: time.datetime()
    })
    saveTodos(todos)
    println(ansi.green("✓ Added: ") + text)
}

func listTodos() {
    var todos = loadTodos()
    if (todos.length() == 0) {
        println(ansi.yellow("No todos yet. Add one with: todo add <text>"))
        return null
    }

    var rows = [["#", "Status", "Task", "Created"]]
    foreach (todo in todos) {
        var status = ""
        if (todo.done) {
            status = ansi.green("✓ Done")
        } else {
            status = ansi.red("○ Open")
        }
        rows.push([
            toString(todo.id),
            status,
            todo.text,
            todo.createdAt
        ])
    }
    table.print(rows)
}

func completeTodo(id) {
    var todos = loadTodos()
    var found = false
    foreach (todo in todos) {
        if (todo.id == id) {
            todo.done = true
            todo.completedAt = time.datetime()
            found = true
        }
    }
    if (found) {
        saveTodos(todos)
        println(ansi.green("✓ Completed todo #" + toString(id)))
    } else {
        println(ansi.red("✗ Todo #" + toString(id) + " not found"))
    }
}

func removeTodo(id) {
    var todos = loadTodos()
    var newTodos = todos.filter(func(t) { return t.id != id })
    if (newTodos.length() == todos.length()) {
        println(ansi.red("✗ Todo #" + toString(id) + " not found"))
    } else {
        saveTodos(newTodos)
        println(ansi.green("✓ Removed todo #" + toString(id)))
    }
}

func clearDone() {
    var todos = loadTodos()
    var active = todos.filter(func(t) { return !t.done })
    saveTodos(active)
    var removed = todos.length() - active.length()
    println(ansi.green("✓ Cleared " + toString(removed) + " completed todos"))
}

// ── Main ──
var argv = sys.argv()
if (argv.length() < 2) {
    println("Usage: verss run todo.vs <command> [args]")
    println("  list              List all todos")
    println("  add <text>        Add a new todo")
    println("  done <id>         Mark todo as complete")
    println("  remove <id>       Remove a todo")
    println("  clear             Clear completed todos")
} else {
    var cmd = argv[1]
    if (cmd == "list") { listTodos() }
    if (cmd == "add" and argv.length() >= 3) { addTodo(argv[2]) }
    if (cmd == "done" and argv.length() >= 3) { completeTodo(toInt(argv[2])) }
    if (cmd == "remove" and argv.length() >= 3) { removeTodo(toInt(argv[2])) }
    if (cmd == "clear") { clearDone() }
}
```

### Tutorial 3: File Processing Pipeline

```versscript
// process_logs.vs — Log File Analyzer
Permissions: allow file.read, file.write

import time
import ansi
import table

var logFile = "app.log"

// Sample: generate log data for demo
func generateSampleLogs() {
    var levels = ["INFO", "WARN", "ERROR", "DEBUG"]
    var messages = [
        "Request processed successfully",
        "Database connection slow",
        "Failed to authenticate user",
        "Cache miss for key user:42",
        "Rate limit exceeded",
        "Connection timeout",
        "File not found: config.yml",
        "Memory usage above 80%",
        "Scheduled task completed",
        "Invalid input received"
    ]
    var lines = []
    for (var i = 0; i < 200; i = i + 1) {
        var level = levels[math.floor(math.random() * levels.length())]
        var msg = messages[math.floor(math.random() * messages.length())]
        var ts = "2026-03-14 " + string.padLeft(toString(math.floor(math.random() * 24)), 2, "0") +
                 ":" + string.padLeft(toString(math.floor(math.random() * 60)), 2, "0") +
                 ":" + string.padLeft(toString(math.floor(math.random() * 60)), 2, "0")
        lines.push("[" + ts + "] [" + level + "] " + msg)
    }
    fs.writeFile(logFile, lines.join("\n"))
    println(ansi.green("Generated " + toString(lines.length()) + " sample log entries"))
}

// Parse log entries
func parseLogs(content) {
    var lines = content.split("\n")
    var entries = []
    foreach (line in lines) {
        if (line.length() < 10) continue
        var levelStart = indexOf(line, "] [") + 3
        var levelEnd = indexOf(substring(line, levelStart, len(line)), "]")
        var level = substring(line, levelStart, levelStart + levelEnd)
        var message = trim(substring(line, levelStart + levelEnd + 2, len(line)))
        entries.push({ level: level, message: message, raw: line })
    }
    return entries
}

// Analyze
func analyze(entries) {
    var counts = { INFO: 0, WARN: 0, ERROR: 0, DEBUG: 0 }
    var errorMessages = []

    foreach (entry in entries) {
        if (hasKey(counts, entry.level)) {
            counts[entry.level] = counts[entry.level] + 1
        }
        if (entry.level == "ERROR") {
            errorMessages.push(entry.message)
        }
    }

    println(ansi.bold("\n=== Log Analysis Report ===\n"))
    println("Total entries: " + toString(entries.length()))
    println("")

    var rows = [["Level", "Count", "Percentage"]]
    var total = entries.length()
    rows.push(["INFO", toString(counts.INFO), toString(math.round(counts.INFO / total * 100, 1)) + "%"])
    rows.push(["WARN", toString(counts.WARN), toString(math.round(counts.WARN / total * 100, 1)) + "%"])
    rows.push(["ERROR", toString(counts.ERROR), toString(math.round(counts.ERROR / total * 100, 1)) + "%"])
    rows.push(["DEBUG", toString(counts.DEBUG), toString(math.round(counts.DEBUG / total * 100, 1)) + "%"])
    table.print(rows)

    if (errorMessages.length() > 0) {
        println(ansi.red("\n⚠ Error messages:"))
        var unique = array.unique(errorMessages)
        foreach (msg in unique) {
            println("  • " + msg)
        }
    }
}

// Run
generateSampleLogs()
var content = fs.readFile(logFile)
var entries = parseLogs(content)
analyze(entries)
```

### Tutorial 4: Configuration Manager

```versscript
// config_manager.vs — Multi-format Configuration Manager
Permissions: allow file.read, file.write

import json
import yaml
import toml
import path
import ansi

class ConfigManager {
    func constructor(filePath) {
        this.filePath = filePath
        this.data = {}
        this.format = this._detectFormat(filePath)
        this.load()
    }

    func _detectFormat(fp) {
        var ext = path.ext(fp)
        if (ext == ".json") return "json"
        if (ext == ".yml" or ext == ".yaml") return "yaml"
        if (ext == ".toml") return "toml"
        return "json"    // default
    }

    func load() {
        if (fs.exists(this.filePath)) {
            var content = fs.readFile(this.filePath)
            if (this.format == "json") {
                this.data = json.parse(content)
            }
            if (this.format == "yaml") {
                this.data = yaml.parse(content)
            }
            if (this.format == "toml") {
                this.data = toml.parse(content)
            }
            println(ansi.green("✓ Loaded config from " + this.filePath))
        } else {
            println(ansi.yellow("⚠ Config file not found, using defaults"))
        }
    }

    func save() {
        var content = ""
        if (this.format == "json") {
            content = json.stringify(this.data)
        }
        if (this.format == "yaml") {
            content = yaml.stringify(this.data)
        }
        if (this.format == "toml") {
            content = toml.stringify(this.data)
        }
        fs.writeFile(this.filePath, content)
        println(ansi.green("✓ Saved config to " + this.filePath))
    }

    func get(key, defaultValue) {
        var parts = key.split(".")
        var current = this.data
        foreach (part in parts) {
            if (current == null or !hasKey(current, part)) {
                return defaultValue
            }
            current = current[part]
        }
        return current
    }

    func set(key, value) {
        var parts = key.split(".")
        var current = this.data
        for (var i = 0; i < parts.length() - 1; i = i + 1) {
            if (!hasKey(current, parts[i])) {
                current[parts[i]] = {}
            }
            current = current[parts[i]]
        }
        current[parts[parts.length() - 1]] = value
    }

    func has(key) {
        return this.get(key, null) != null
    }

    func remove(key) {
        var parts = key.split(".")
        var current = this.data
        for (var i = 0; i < parts.length() - 1; i = i + 1) {
            if (!hasKey(current, parts[i])) return null
            current = current[parts[i]]
        }
        // Remove last key
        current[parts[parts.length() - 1]] = null
    }
}

// Usage
var config = new ConfigManager("app.json")
config.set("database.host", "localhost")
config.set("database.port", 5432)
config.set("database.name", "myapp")
config.set("server.port", 3000)
config.set("server.debug", false)
config.set("app.name", "MyApp")
config.set("app.version", "1.0.0")
config.save()

println("DB Host: " + config.get("database.host", "unknown"))
println("Server Port: " + toString(config.get("server.port", 8080)))
println("App: " + config.get("app.name", "unnamed"))
```

### Tutorial 5: Text-Based Game

```versscript
// adventure.vs — Text Adventure Game
import random
import ansi

class Player {
    func constructor(name) {
        this.name = name
        this.health = 100
        this.attack = 15
        this.defense = 5
        this.gold = 0
        this.level = 1
        this.xp = 0
        this.inventory = []
    }

    func isAlive() {
        return this.health > 0
    }

    func addXP(amount) {
        this.xp = this.xp + amount
        if (this.xp >= this.level * 100) {
            this.xp = this.xp - (this.level * 100)
            this.level = this.level + 1
            this.health = 100
            this.attack = this.attack + 5
            this.defense = this.defense + 2
            println(ansi.yellow("★ Level Up! You are now level " + toString(this.level) + "!"))
        }
    }

    func status() {
        println(ansi.bold("\n=== " + this.name + " (Level " + toString(this.level) + ") ==="))
        println("❤ Health: " + toString(this.health) + "/100")
        println("⚔ Attack: " + toString(this.attack))
        println("🛡 Defense: " + toString(this.defense))
        println("💰 Gold: " + toString(this.gold))
        println("✨ XP: " + toString(this.xp) + "/" + toString(this.level * 100))
        if (this.inventory.length() > 0) {
            println("🎒 Inventory: " + this.inventory.join(", "))
        }
    }

    func takeDamage(amount) {
        var actual = math.max(1, amount - this.defense)
        this.health = this.health - actual
        if (this.health < 0) this.health = 0
        return actual
    }
}

class Enemy {
    func constructor(name, health, attack, xpReward, goldReward) {
        this.name = name
        this.health = health
        this.attack = attack
        this.xpReward = xpReward
        this.goldReward = goldReward
    }

    func isAlive() {
        return this.health > 0
    }

    func takeDamage(amount) {
        this.health = this.health - amount
        if (this.health < 0) this.health = 0
    }
}

func createEnemy(playerLevel) {
    var enemies = [
        { name: "Goblin", health: 30, attack: 8, xp: 25, gold: 10 },
        { name: "Skeleton", health: 40, attack: 12, xp: 35, gold: 15 },
        { name: "Wolf", health: 35, attack: 10, xp: 30, gold: 8 },
        { name: "Bandit", health: 50, attack: 15, xp: 45, gold: 25 },
        { name: "Dark Mage", health: 25, attack: 20, xp: 50, gold: 30 },
        { name: "Ogre", health: 80, attack: 18, xp: 60, gold: 40 },
        { name: "Dragon", health: 150, attack: 30, xp: 100, gold: 100 }
    ]
    var idx = math.min(math.floor(math.random() * (playerLevel + 2)), enemies.length() - 1)
    var e = enemies[idx]
    var scale = 1 + (playerLevel - 1) * 0.2
    return new Enemy(
        e.name,
        math.floor(e.health * scale),
        math.floor(e.attack * scale),
        math.floor(e.xp * scale),
        math.floor(e.gold * scale)
    )
}

func battle(player, enemy) {
    println(ansi.red("\n⚔ A wild " + enemy.name + " appears! (HP: " + toString(enemy.health) + ", ATK: " + toString(enemy.attack) + ")"))

    while (player.isAlive() and enemy.isAlive()) {
        println("\n  1) Attack  2) Defend  3) Run")
        print("  > ")
        var choice = readLine()

        if (choice == "1") {
            var dmg = player.attack + random.int(-3, 3)
            enemy.takeDamage(dmg)
            println(ansi.green("  You deal " + toString(dmg) + " damage!"))

            if (enemy.isAlive()) {
                var eDmg = player.takeDamage(enemy.attack + random.int(-2, 2))
                println(ansi.red("  " + enemy.name + " deals " + toString(eDmg) + " damage!"))
            }
        }
        if (choice == "2") {
            var eDmg = player.takeDamage(math.floor(enemy.attack / 2))
            println(ansi.blue("  🛡 You defend! Took only " + toString(eDmg) + " damage."))
        }
        if (choice == "3") {
            if (random.bool()) {
                println(ansi.yellow("  You escaped!"))
                return null
            } else {
                println(ansi.red("  Can't escape!"))
                var eDmg = player.takeDamage(enemy.attack)
                println(ansi.red("  " + enemy.name + " deals " + toString(eDmg) + " damage!"))
            }
        }

        println("  Your HP: " + toString(player.health) + " | " + enemy.name + " HP: " + toString(enemy.health))
    }

    if (player.isAlive()) {
        println(ansi.green("\n✓ Victory! Defeated the " + enemy.name + "!"))
        player.gold = player.gold + enemy.goldReward
        player.addXP(enemy.xpReward)
        println("  💰 +" + toString(enemy.goldReward) + " gold")
        println("  ✨ +" + toString(enemy.xpReward) + " XP")
    } else {
        println(ansi.red("\n✗ You have been defeated..."))
    }
}

// ── Game Loop ──
println(ansi.bold(ansi.yellow("\n╔════════════════════════════════╗")))
println(ansi.bold(ansi.yellow("║    VERSSCRIPT ADVENTURE RPG    ║")))
println(ansi.bold(ansi.yellow("╚════════════════════════════════╝")))

print("\nEnter your name: ")
var playerName = readLine()
var player = new Player(playerName)
println(ansi.green("\nWelcome, " + playerName + "! Your adventure begins...\n"))

var playing = true
while (playing and player.isAlive()) {
    println("\n" + ansi.bold("What will you do?"))
    println("  1) Explore (fight monsters)")
    println("  2) Rest (restore health)")
    println("  3) Status")
    println("  4) Quit")
    print("  > ")
    var action = readLine()

    if (action == "1") {
        var enemy = createEnemy(player.level)
        battle(player, enemy)
    }
    if (action == "2") {
        var healed = math.min(30, 100 - player.health)
        player.health = player.health + healed
        println(ansi.green("❤ Rested. Healed " + toString(healed) + " HP."))
    }
    if (action == "3") {
        player.status()
    }
    if (action == "4") {
        playing = false
        println(ansi.yellow("\nFarewell, " + player.name + "! Final stats:"))
        player.status()
    }
}

if (!player.isAlive()) {
    println(ansi.red("\n💀 Game Over. " + player.name + " has fallen."))
    player.status()
}
```

### Tutorial 6: Data Processing with CSV

```versscript
// data_analysis.vs — CSV Data Processor
Permissions: allow file.read, file.write

import csv
import table
import ansi
import fmt

// Generate sample sales data
func generateData() {
    var products = ["Widget", "Gadget", "Doohickey", "Thingamajig", "Whatchamacallit"]
    var regions = ["North", "South", "East", "West"]
    var rows = [["Date", "Product", "Region", "Quantity", "Price", "Total"]]

    for (var month = 1; month <= 12; month = month + 1) {
        for (var day = 1; day <= 28; day = day + 7) {
            var product = products[math.floor(math.random() * products.length())]
            var region = regions[math.floor(math.random() * regions.length())]
            var qty = random.int(1, 50)
            var price = math.round(random.float(5.0, 100.0), 2)
            var total = math.round(qty * price, 2)

            var dateStr = "2026-" + string.padLeft(toString(month), 2, "0") +
                          "-" + string.padLeft(toString(day), 2, "0")
            rows.push([dateStr, product, region, toString(qty), toString(price), toString(total)])
        }
    }

    var csvContent = csv.stringify(rows)
    fs.writeFile("sales.csv", csvContent)
    println(ansi.green("✓ Generated " + toString(rows.length() - 1) + " sales records"))
    return rows
}

func analyzeData(rows) {
    println(ansi.bold("\n=== Sales Data Analysis ===\n"))

    // Skip header
    var data = rows.slice(1)

    // Total revenue
    var totalRevenue = 0
    foreach (row in data) {
        totalRevenue = totalRevenue + toFloat(row[5])
    }
    println("📊 Total Revenue: " + fmt.currency(totalRevenue, "$"))
    println("📋 Total Records: " + toString(data.length()))
    println("📈 Avg per sale: " + fmt.currency(totalRevenue / data.length(), "$"))

    // Revenue by product
    println(ansi.bold("\n── Revenue by Product ──"))
    var productRevenue = {}
    foreach (row in data) {
        var product = row[1]
        if (!hasKey(productRevenue, product)) {
            productRevenue[product] = 0
        }
        productRevenue[product] = productRevenue[product] + toFloat(row[5])
    }

    var prodRows = [["Product", "Revenue", "% of Total"]]
    var prKeys = keys(productRevenue)
    foreach (k in prKeys) {
        var rev = productRevenue[k]
        var pct = math.round(rev / totalRevenue * 100, 1)
        prodRows.push([k, fmt.currency(rev, "$"), toString(pct) + "%"])
    }
    table.print(prodRows)

    // Revenue by region
    println(ansi.bold("\n── Revenue by Region ──"))
    var regionRevenue = {}
    foreach (row in data) {
        var region = row[2]
        if (!hasKey(regionRevenue, region)) {
            regionRevenue[region] = 0
        }
        regionRevenue[region] = regionRevenue[region] + toFloat(row[5])
    }

    var regRows = [["Region", "Revenue", "% of Total"]]
    var rKeys = keys(regionRevenue)
    foreach (k in rKeys) {
        var rev = regionRevenue[k]
        var pct = math.round(rev / totalRevenue * 100, 1)
        regRows.push([k, fmt.currency(rev, "$"), toString(pct) + "%"])
    }
    table.print(regRows)

    // Top 5 sales
    println(ansi.bold("\n── Top 5 Sales ──"))
    // Simple sort by total (descending)
    for (var i = 0; i < data.length(); i = i + 1) {
        for (var j = i + 1; j < data.length(); j = j + 1) {
            if (toFloat(data[j][5]) > toFloat(data[i][5])) {
                var temp = data[i]
                data[i] = data[j]
                data[j] = temp
            }
        }
    }

    var topRows = [["Date", "Product", "Region", "Qty", "Total"]]
    for (var i = 0; i < math.min(5, data.length()); i = i + 1) {
        topRows.push([data[i][0], data[i][1], data[i][2], data[i][3], fmt.currency(toFloat(data[i][5]), "$")])
    }
    table.print(topRows)
}

var rows = generateData()
analyzeData(rows)
```

### Tutorial 7: Event-Driven Architecture

```versscript
// event_system.vs — Event-Driven Application
import time
import ansi

// ── Event Bus ──
class EventBus {
    func constructor() {
        this.listeners = {}
        this.onceListeners = {}
        this.history = []
    }

    func on(event, callback) {
        if (!hasKey(this.listeners, event)) {
            this.listeners[event] = []
        }
        this.listeners[event].push(callback)
        return this
    }

    func once(event, callback) {
        if (!hasKey(this.onceListeners, event)) {
            this.onceListeners[event] = []
        }
        this.onceListeners[event].push(callback)
        return this
    }

    func emit(event, data) {
        this.history.push({
            event: event,
            data: data,
            time: time.datetime()
        })

        if (hasKey(this.listeners, event)) {
            foreach (cb in this.listeners[event]) {
                cb(data)
            }
        }

        if (hasKey(this.onceListeners, event)) {
            foreach (cb in this.onceListeners[event]) {
                cb(data)
            }
            this.onceListeners[event] = []
        }
    }

    func off(event) {
        if (hasKey(this.listeners, event)) {
            this.listeners[event] = []
        }
    }

    func getHistory() {
        return this.history
    }
}

// ── Application ──
var bus = new EventBus()

// Logger plugin
bus.on("*", func(data) {
    // In a real app, this would log to file
})

bus.on("user:login", func(data) {
    println(ansi.green("✓ User logged in: " + data.name))
})

bus.on("user:login", func(data) {
    println("  Sending welcome email to " + data.email)
})

bus.on("user:logout", func(data) {
    println(ansi.yellow("← User logged out: " + data.name))
})

bus.on("order:created", func(data) {
    println(ansi.blue("🛒 New order #" + data.id + " - " + data.product + " x" + toString(data.qty)))
})

bus.on("order:created", func(data) {
    println("  Processing payment of $" + toString(data.total))
})

bus.once("system:startup", func(data) {
    println(ansi.bold(ansi.green("🚀 System started at " + data.time)))
})

// Simulate application flow
bus.emit("system:startup", { time: time.datetime() })
bus.emit("user:login", { name: "Alice", email: "alice@example.com" })
bus.emit("order:created", { id: "ORD-001", product: "Widget", qty: 5, total: 49.95 })
bus.emit("order:created", { id: "ORD-002", product: "Gadget", qty: 2, total: 29.99 })
bus.emit("user:logout", { name: "Alice" })

println("\n📜 Event History: " + toString(bus.getHistory().length()) + " events recorded")
```

### Tutorial 8: Math & Science Calculations

```versscript
// science.vs — Scientific Computing Examples
import math
import units
import physics
import ansi
import table

println(ansi.bold("=== Scientific Computing with Versscript ===\n"))

// ── Quadratic Equation Solver ──
println(ansi.bold("1. Quadratic Equation: 2x² - 7x + 3 = 0"))
var a = 2
var b = -7
var c = 3
var discriminant = b * b - 4 * a * c

if (discriminant >= 0) {
    var x1 = (-b + math.sqrt(discriminant)) / (2 * a)
    var x2 = (-b - math.sqrt(discriminant)) / (2 * a)
    println("   x₁ = " + toString(x1))
    println("   x₂ = " + toString(x2))
}

// ── Statistics ──
println(ansi.bold("\n2. Statistical Analysis"))
var data = [23, 45, 67, 12, 89, 34, 56, 78, 90, 11, 43, 65, 87, 32, 54]

var statsRows = [["Metric", "Value"]]
statsRows.push(["Count", toString(data.length())])
statsRows.push(["Mean", toString(math.round(math.mean(data), 2))])
statsRows.push(["Median", toString(math.median(data))])
statsRows.push(["Std Dev", toString(math.round(math.stddev(data), 2))])
statsRows.push(["Variance", toString(math.round(math.variance(data), 2))])
statsRows.push(["Min", toString(math.min(..data))])
statsRows.push(["Max", toString(math.max(..data))])
statsRows.push(["Range", toString(math.range(data))])
statsRows.push(["Sum", toString(math.sum(data))])
table.print(statsRows)

// ── Trigonometry ──
println(ansi.bold("\n3. Trigonometric Values"))
var angles = [0, 30, 45, 60, 90, 180, 270, 360]
var trigRows = [["Angle (°)", "sin", "cos", "tan"]]
foreach (deg in angles) {
    var rad = math.toRadians(deg)
    var sinVal = toString(math.round(math.sin(rad), 4))
    var cosVal = toString(math.round(math.cos(rad), 4))
    var tanVal = "undefined"
    if (deg != 90 and deg != 270) {
        tanVal = toString(math.round(math.tan(rad), 4))
    }
    trigRows.push([toString(deg) + "°", sinVal, cosVal, tanVal])
}
table.print(trigRows)

// ── Physics ──
println(ansi.bold("\n4. Physics Calculations"))
println("   Free fall (t=3s):  d = " + toString(physics.distance(0, 3, 9.8)) + " m")
println("   Force (m=10kg):    F = " + toString(physics.force(10, 9.8)) + " N")
println("   Kinetic (5kg@10m/s): KE = " + toString(physics.kinetic(5, 10)) + " J")
println("   Potential (5kg@20m): PE = " + toString(physics.potential(5, 20, 9.8)) + " J")

// ── Unit Conversions ──
println(ansi.bold("\n5. Unit Conversions"))
var convRows = [["From", "To", "Result"]]
convRows.push(["100 °C", "°F", toString(units.convert(100, "C", "F")) + " °F"])
convRows.push(["1 km", "mi", toString(math.round(units.convert(1, "km", "mi"), 4)) + " mi"])
convRows.push(["1 kg", "lb", toString(math.round(units.convert(1, "kg", "lb"), 4)) + " lb"])
convRows.push(["1 GB", "MB", toString(units.convert(1, "GB", "MB")) + " MB"])
table.print(convRows)

// ── Number Theory ──
println(ansi.bold("\n6. Number Theory"))
println("   gcd(48, 18) = " + toString(math.gcd(48, 18)))
println("   lcm(12, 8) = " + toString(math.lcm(12, 8)))
println("   10! = " + toString(math.factorial(10)))
println("   fib(20) = " + toString(math.fibonacci(20)))
println("   C(10,3) = " + toString(math.nCr(10, 3)))
println("   P(10,3) = " + toString(math.nPr(10, 3)))

println(ansi.bold("\n   Primes up to 50:"))
var primes = []
for (var n = 2; n <= 50; n = n + 1) {
    if (math.isPrime(n)) primes.push(n)
}
println("   " + primes.join(", "))

println(ansi.bold("\n   Prime factorization of 360:"))
println("   " + math.primeFactors(360).join(" × "))
```

### Tutorial 9: Web Scraping & HTTP

```versscript
// web_client.vs — HTTP Client Examples
<settings: commentMode=javascript>
Permissions: allow net

import http
import json
import ansi
import table

println(ansi.bold("=== HTTP Client Examples ===\n"))

// ── GET Request ──
println(ansi.bold("1. Simple GET Request"))
var resp = http.get("https://httpbin.org/ip")
var data = json.parse(resp)
println("   Your IP: " + data.origin)

// ── GET with Headers ──
println(ansi.bold("\n2. GET with Custom Headers"))
var resp2 = http.fetch("https://httpbin.org/headers", {
    method: "GET",
    headers: {
        "User-Agent": "Versscript/1.0",
        "Accept": "application/json",
        "X-Custom-Header": "hello"
    }
})
println("   Response received")

// ── POST Request ──
println(ansi.bold("\n3. POST Request"))
var postBody = json.stringify({
    name: "Versscript",
    type: "programming language",
    features: ["classes", "modules", "discord", "gui"]
})
var resp3 = http.post("https://httpbin.org/post", postBody)
println("   POST response received")

// ── JSON API ──
println(ansi.bold("\n4. JSON API"))
var todos = json.parse(http.get("https://jsonplaceholder.typicode.com/todos?_limit=5"))
var todoRows = [["ID", "Title", "Completed"]]
foreach (todo in todos) {
    var status = "❌"
    if (todo.completed) status = "✅"
    var title = todo.title
    if (len(title) > 40) title = substring(title, 0, 40) + "..."
    todoRows.push([toString(todo.id), title, status])
}
table.print(todoRows)

// ── Download ──
println(ansi.bold("\n5. File Download"))
println("   Use: download(url, path)")
println("   Example: download('https://example.com/file.zip', 'file.zip')")
```

### Tutorial 10: Building a Discord Moderation Bot

```versscript
// moderator_bot.vs — Discord Moderation Bot
<settings: commentMode=javascript>
Permissions: allow net

import discord
import env
import time
import math

env.load()
var token = env.get("DISCORD_TOKEN")
var appId = env.get("APPLICATION_ID")

// Configuration
var CONFIG = {
    maxWarnings: 3,
    muteDuration: 600,
    logChannelName: "mod-log",
    bannedWords: ["spam", "scam", "free nitro"]
}

// State
var warnings = HashMap()
var muted = HashMap()

var client = discord.Client({
    intents: discord.Intents.Guilds
           + discord.Intents.GuildMessages
           + discord.Intents.MessageContent
           + discord.Intents.GuildMembers
})

client.on("ready", func(bot) {
    println("🛡 Moderator Bot online as " + bot.user.username)

    // Register moderation commands
    var commands = [
        discord.SlashCommandBuilder()
            .setName("warn")
            .setDescription("Warn a user")
            .setDefaultMemberPermissions(discord.PermissionFlags.ManageMessages)
            .addUserOption("user", "User to warn", true, null)
            .addStringOption("reason", "Reason for warning", true, null),

        discord.SlashCommandBuilder()
            .setName("kick")
            .setDescription("Kick a user")
            .setDefaultMemberPermissions(discord.PermissionFlags.KickMembers)
            .addUserOption("user", "User to kick", true, null)
            .addStringOption("reason", "Reason for kick", false, null),

        discord.SlashCommandBuilder()
            .setName("ban")
            .setDescription("Ban a user")
            .setDefaultMemberPermissions(discord.PermissionFlags.BanMembers)
            .addUserOption("user", "User to ban", true, null)
            .addStringOption("reason", "Reason for ban", false, null)
            .addIntegerOption("delete_days", "Days of messages to delete", false, {
                min_value: 0, max_value: 7
            }),

        discord.SlashCommandBuilder()
            .setName("warnings")
            .setDescription("Check warnings for a user")
            .addUserOption("user", "User to check", true, null),

        discord.SlashCommandBuilder()
            .setName("clear")
            .setDescription("Clear messages")
            .setDefaultMemberPermissions(discord.PermissionFlags.ManageMessages)
            .addIntegerOption("count", "Number of messages to clear", true, {
                min_value: 1, max_value: 100
            })
    ]

    discord.registerCommands(token, appId, commands)
    println("  Moderation commands registered!")
})

// Auto-moderation
client.on("messageCreate", func(msg) {
    if (msg.author.bot) return null

    var content = toLower(msg.content)
    foreach (word in CONFIG.bannedWords) {
        if (contains(content, word)) {
            msg.delete()
            msg.channel.send("⚠ " + discord.mentionUser(msg.author.id) + " Your message was removed for containing prohibited content.")

            var key = msg.author.id
            var count = 1
            if (warnings.has(key)) {
                count = warnings.get(key) + 1
            }
            warnings.set(key, count)

            if (count >= CONFIG.maxWarnings) {
                discord.kickMember(token, msg.guild_id, msg.author.id)
                msg.channel.send("🔨 " + msg.author.username + " was kicked after " + toString(CONFIG.maxWarnings) + " warnings.")
            }
            return null
        }
    }
})

// Slash command handler
client.on("interactionCreate", func(interaction) {
    if (!interaction.isCommand()) return null

    if (interaction.commandName == "warn") {
        var userId = interaction.getOption("user")
        var reason = interaction.getOption("reason")
        var key = userId
        var count = 1
        if (warnings.has(key)) {
            count = warnings.get(key) + 1
        }
        warnings.set(key, count)

        var embed = discord.Embed()
            .setTitle("⚠ Warning Issued")
            .setColor(0xFFA500)
            .addField("User", discord.mentionUser(userId), true)
            .addField("Warning #", toString(count), true)
            .addField("Reason", reason, false)
            .addField("Moderator", interaction.user.username, true)

        interaction.reply("", { embeds: [embed] })
    }

    if (interaction.commandName == "kick") {
        var userId = interaction.getOption("user")
        var reason = interaction.getOption("reason")
        if (reason == null) reason = "No reason provided"
        discord.kickMember(token, interaction.guildId, userId)
        interaction.reply("🔨 " + discord.mentionUser(userId) + " has been kicked. Reason: " + reason, null)
    }

    if (interaction.commandName == "ban") {
        var userId = interaction.getOption("user")
        var reason = interaction.getOption("reason")
        var deleteDays = interaction.getOption("delete_days")
        if (reason == null) reason = "No reason provided"
        if (deleteDays == null) deleteDays = 0
        discord.banMember(token, interaction.guildId, userId, deleteDays * 86400)
        interaction.reply("🔨 " + discord.mentionUser(userId) + " has been banned. Reason: " + reason, null)
    }

    if (interaction.commandName == "warnings") {
        var userId = interaction.getOption("user")
        var count = 0
        if (warnings.has(userId)) count = warnings.get(userId)
        interaction.reply(discord.mentionUser(userId) + " has **" + toString(count) + "** warning(s).", null)
    }

    if (interaction.commandName == "clear") {
        var count = interaction.getOption("count")
        interaction.deferReply({ ephemeral: true })
        // In production: use bulk-delete endpoint
        interaction.editReply("✓ Cleared " + toString(count) + " messages.", null)
    }
})

client.on("error", func(err) {
    log.error("Gateway error: " + err)
})

client.login(token)
```

---

## Cheatsheet

### Quick Reference Card

```
┌──────────────────────────────────────────────────────┐
│                 VERSSCRIPT CHEATSHEET                 │
├──────────────────────────────────────────────────────┤
│                                                      │
│  VARIABLES                                           │
│    var x = 42                                        │
│    let y = "hello"                                   │
│    const PI = 3.14                                   │
│                                                      │
│  FUNCTIONS                                           │
│    func name(a, b) { return a + b }                  │
│    var f = func(x) { return x * 2 }                  │
│    const g = (x) => x * 2                            │
│                                                      │
│  CLASSES                                             │
│    class Foo {                                       │
│      func constructor(x) { this.x = x }             │
│      func bar() { return this.x }                   │
│    }                                                 │
│    class Bar extends Foo {                           │
│      func constructor() { super.constructor(42) }   │
│    }                                                 │
│                                                      │
│  CONTROL FLOW                                        │
│    if (cond) { } elseif (cond) { } else { }         │
│    for (var i = 0; i < n; i = i + 1) { }            │
│    foreach (item in array) { }                       │
│    while (cond) { }                                  │
│    forever { break }                                 │
│    switch (val) { case "x": break; default: }        │
│                                                      │
│  ARRAYS                                              │
│    var a = [1, 2, 3]                                 │
│    a.push(4)                                         │
│    a.map(func(x) { return x * 2 })                   │
│    a.filter(func(x) { return x > 2 })                │
│    a.reduce(func(acc, x) { return acc + x }, 0)      │
│                                                      │
│  OBJECTS                                             │
│    var o = { key: "value", num: 42 }                 │
│    o.key    o["key"]                                 │
│    keys(o)  values(o)  entries(o)                    │
│                                                      │
│  HASHMAPS                                            │
│    var h = HashMap()                                 │
│    h.set("key", "val")  h.get("key")                │
│    h.has("key")  h.size()  h.keys()                 │
│                                                      │
│  ERROR HANDLING                                      │
│    try { } catch (e) { } finally { }                 │
│    throw "error message"                             │
│                                                      │
│  IMPORTS                                             │
│    import crypto                                     │
│    import mymod as m                                 │
│    import module:localfile                            │
│                                                      │
│  I/O                                                 │
│    println("Hello!")                                 │
│    var x = input("Prompt: ")                         │
│    var x = readLine()                                │
│                                                      │
│  COMMON MODULES                                      │
│    crypto  time  http  server  db  fs                │
│    json    csv   html  yaml   xml  toml              │
│    path    os    env   args   ansi table              │
│    regex   uuid  hash  jwt   math  random            │
│    discord window event cache validate               │
│                                                      │
│  CLI COMMANDS                                        │
│    verss run file.vs                                 │
│    verss run file.vs --dev                           │
│    verss compile file.vs -o output                   │
│    verss obfuscate file.vs -o out.vs                 │
│    verss repl                                        │
│    verss init                                        │
│    verss check file.vs                               │
│    verss fmt file.vs                                 │
│    verss version                                     │
│                                                      │
│  PERMISSIONS                                         │
│    Permissions: allow net                             │
│    Permissions: allow file.read, file.write           │
│    --dev flag grants all permissions                  │
│                                                      │
│  SETTINGS                                            │
│    <settings: ram: 2048mb>                            │
│    <settings: commentMode: python>                    │
│    -ram:4096mb (CLI override)                         │
│                                                      │
└──────────────────────────────────────────────────────┘
```

### Common Patterns

```versscript
// ── Read JSON config ──
var config = json.parse(fs.readFile("config.json"))

// ── HTTP API call ──
var data = json.parse(http.get("https://api.example.com/data"))

// ── File processing ──
var lines = fs.readFile("data.txt").split("\n")
var processed = lines.filter(func(l) { return len(l) > 0 })

// ── Hash password ──
var hashed = crypto.sha256(password + salt)

// ── Generate ID ──
var id = crypto.uuid()

// ── Measure performance ──
var start = clock()
// ... work ...
var elapsed = clock() - start
println("Took " + toString(elapsed) + "s")

// ── Timer callback ──
sleep(1000)
println("1 second later")

// ── Safe division ──
func safeDivide(a, b) {
    if (b == 0) return null
    return a / b
}

// ── Memoization ──
func memoize(fn) {
    var cache = HashMap()
    return func(x) {
        var key = toString(x)
        if (cache.has(key)) return cache.get(key)
        var result = fn(x)
        cache.set(key, result)
        return result
    }
}

var fastFib = memoize(func(n) {
    if (n <= 1) return n
    return fastFib(n - 1) + fastFib(n - 2)
})

// ── Retry with backoff ──
func retry(fn, maxAttempts) {
    var attempt = 0
    while (attempt < maxAttempts) {
        try {
            return fn()
        } catch (e) {
            attempt = attempt + 1
            if (attempt >= maxAttempts) throw e
            sleep(math.pow(2, attempt) * 100)
        }
    }
}

// ── Pipeline ──
func pipe(value, fns) {
    var result = value
    foreach (fn in fns) {
        result = fn(result)
    }
    return result
}

var result = pipe("  Hello, World!  ", [
    func(s) { return trim(s) },
    func(s) { return toLower(s) },
    func(s) { return replace(s, " ", "_") }
])
println(result)    // hello,_world!

// ── Debounce ──
var lastCall = 0
func debounce(fn, delay) {
    var now = millis()
    if (now - lastCall > delay) {
        lastCall = now
        fn()
    }
}

// ── Deep merge objects ──
func deepMerge(target, source) {
    var srcKeys = keys(source)
    foreach (key in srcKeys) {
        if (typeof(source[key]) == "object" and typeof(target[key]) == "object") {
            target[key] = deepMerge(target[key], source[key])
        } else {
            target[key] = source[key]
        }
    }
    return target
}

// ── Flatten nested arrays ──
func flattenDeep(arr) {
    var result = []
    foreach (item in arr) {
        if (typeof(item) == "array") {
            var inner = flattenDeep(item)
            foreach (i in inner) { result.push(i) }
        } else {
            result.push(item)
        }
    }
    return result
}

println(flattenDeep([1, [2, [3, [4, 5]]]]))    // [1, 2, 3, 4, 5]
```

---

## FAQ

**Q: What file extension should I use?**
A: `.vs` is standard. `.verss` is also supported.

**Q: How do I install third-party modules?**
A: Use `verss install @author:moduleName` to install community modules.

**Q: Can I compile my script to a standalone EXE?**
A: Yes! Use `verss compile app.vs -o app --independent` for a standalone executable.

**Q: How do I enable all permissions during development?**
A: Use the `--dev` flag: `verss run script.vs --dev`

**Q: What comment styles are supported?**
A: JavaScript (`//`, `/* */`) is the default. Configure with `<settings: commentMode=python>` for `#` comments, or use any other supported style.

**Q: Can I use Versscript for Discord bots?**
A: Yes! Versscript has a complete, native Discord module supporting message commands, slash commands, embeds, reactions, webhooks, and the full REST API. See the [Discord Module](#discord-module) section.

**Q: Can I create GUI applications?**
A: Yes! Use the `window` module to create native Win32 windows with HTML/CSS/JS rendering.

**Q: How do I debug my code?**
A: Install the VS Code extension. Set breakpoints in the editor gutter and press F5 to start debugging with full step-through, variable inspection, and call stack navigation.

**Q: What is `varcode`?**
A: `varcode` blocks let you store executable code as a value. You can pass code around, store it in variables, and execute it later with `exec()`. This enables meta-programming and self-modifying code patterns.

**Q: Is Versscript cross-platform?**
A: Yes. Versscript runs on Windows, macOS, and Linux. The source compiles with MSVC, GCC, and Clang.

**Q: How does the permission system work?**
A: Scripts must declare permissions for sensitive operations (file I/O, networking, process spawning). This provides sandboxed execution by default. Use `--dev` to bypass during development.

**Q: Can I use environment variables?**
A: Yes. Use `import env`, then `env.load()` to load a `.env` file and `env.get("KEY")` to read variables.

**Q: How do I handle errors?**
A: Use `try { } catch (e) { } finally { }` blocks. You can `throw` custom error messages as strings.

**Q: What is the maximum RAM I can allocate?**
A: Configure with `<settings: ram: 4096mb>` or via CLI: `verss run app.vs -ram:8192mb`. Default varies by system.

---

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/my-feature`)
3. Make your changes
4. Build and test (`verss run examples/hello.vs`)
5. Commit (`git commit -m "Add my feature"`)
6. Push (`git push origin feature/my-feature`)
7. Open a Pull Request

---

## VersOS

**VersOS** is a full operating system written entirely in Versscript — a desktop environment, file system, package manager, terminal, text editor, and more, all running on the Versscript runtime.

- **Repository:** [github.com/Verslang/VersOS](https://github.com/Verslang/VersOS)
- **32 files** across 11 directories (~166 KB of Versscript code)
- Includes: kernel, shell, window manager, app framework, settings, networking stack

---

## License

Versscript is developed by [Lonidev](https://github.com/Verslang).

---

<p align="center">
  <strong>Built with C++20 &bull; 500+ built-in functions &bull; 60+ modules</strong><br/>
  <a href="https://github.com/Verslang/Versscript">GitHub</a>
</p>