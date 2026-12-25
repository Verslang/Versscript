# Versscript Language Reference

## Table of Contents
- [Overview](#overview)
- [Syntax Basics](#syntax-basics)
- [Comments](#comments)
- [Variables](#variables)
- [Data Types](#data-types)
- [Operators](#operators)
- [Control Flow](#control-flow)
- [Functions](#functions)
- [Classes](#classes)
- [Enums](#enums)
- [Arrays](#arrays)
- [Objects](#objects)
- [HashMaps](#hashmaps)
- [Error Handling](#error-handling)
- [Modules](#modules)
- [Community Modules](#community-modules)
- [Instances](#instances)
- [Runtime Functions](#runtime-functions)
- [Permissions](#permissions)
- [Settings](#settings)
- [Environment Variables](#environment-variables)
- [Project Configuration](#project-configuration)
- [CLI Commands](#cli-commands)
- [Built-in Functions](#built-in-functions)
- [Functions](#functions)
- [Classes](#classes)
- [Arrays](#arrays)
- [Objects](#objects)
- [HashMaps](#hashmaps)
- [Error Handling](#error-handling)
- [Modules](#modules)
- [Instances](#instances)
- [Runtime Functions](#runtime-functions)
- [Permissions](#permissions)
- [Settings](#settings)

---

## Overview

Versscript is a dynamically-typed programming language built in C++ with a clean, expressive syntax. It supports object-oriented programming, first-class functions, built-in modules for cryptography, networking, file I/O, HTML/CSS/JS generation, native C++ interop, and a comprehensive standard library with 500+ built-in functions.

**File extensions:** `.vs`, `.verss`

**CLI usage:**
```bash
verss run script.vs          # Execute a script
verss run --dev script.vs    # Execute with dev mode (all permissions)
verss repl                   # Interactive REPL
verss compile script.vs      # Compile to standalone executable
verss check script.vs        # Syntax check without executing
verss fmt script.vs          # Format source code
verss init                   # Initialize new project
verss version                # Show version info
verss help                   # Show help
```

---

## Syntax Basics

Versscript uses a clean, semicolon-optional syntax. Newlines and semicolons both work as statement terminators.

```versscript
§ Statements are terminated by newlines
println("Hello")
println("World")

§ Semicolons also work
println("Hello"); println("World")
```

---

## Comments

Versscript supports the section sign `§` as the primary comment character, plus 25+ configurable comment modes.

```versscript
§ This is a section sign comment (default)
// This is a C-style line comment
/* This is a
   block comment */
```

**Comment modes** can be set via settings:
- `javascript` — `//` and `/* */`
- `python` — `#` and `''' '''`
- `html` — `<!-- -->`
- `lua` — `--` and `--[[ ]]`
- `sql` — `--` and `/* */`
- And 20+ more

---

## Variables

```versscript
§ Mutable variable
var name = "Alice"
var age = 30
var pi = 3.14159

§ Let (also mutable, alias for var)
let count = 0

§ Constant (cannot be reassigned)
const MAX_SIZE = 100
const APP_NAME = "MyApp"

§ Compound assignment
var x = 10
x += 5    § x = 15
x -= 3    § x = 12
x *= 2    § x = 24
x /= 4   § x = 6
```

---

## Data Types

| Type | Example | Description |
|------|---------|-------------|
| Integer | `42` | 64-bit integer |
| Float | `3.14` | 64-bit floating point |
| String | `"hello"` | UTF-8 string |
| Boolean | `true`, `false` | Boolean value |
| Null | `null` | Null value |
| Array | `[1, 2, 3]` | Dynamic array |
| Object | `{key: "value"}` | Key-value object |
| HashMap | `HashMap()` | Hash map |
| Function | `func(x) { x * 2 }` | First-class function |
| Class | `class Foo {}` | Class definition |
| Instance | `new Foo()` | Class instance |

**Type checking:**
```versscript
typeof(42)        § "integer"
typeof("hello")   § "string"
typeof(true)      § "boolean"
typeof([1,2])     § "array"
typeof(null)      § "null"
```

**Type conversion:**
```versscript
toInt("42")       § 42
toFloat("3.14")   § 3.14
toString(42)      § "42"
toBool(1)         § true
```

---

## Operators

### Arithmetic
| Operator | Description | Example |
|----------|-------------|---------|
| `+` | Addition / String concat | `3 + 4` → `7` |
| `-` | Subtraction | `10 - 3` → `7` |
| `*` | Multiplication | `4 * 5` → `20` |
| `/` | Division | `10 / 3` → `3.33` |
| `%` | Modulo | `10 % 3` → `1` |
| `**` | Power | `2 ** 8` → `256` |

### Comparison
| Operator | Description |
|----------|-------------|
| `==` | Equal |
| `!=` | Not equal |
| `<` | Less than |
| `>` | Greater than |
| `<=` | Less or equal |
| `>=` | Greater or equal |

### Logical
| Operator | Description |
|----------|-------------|
| `and` / `&&` | Logical AND |
| `or` / `\|\|` | Logical OR |
| `not` / `!` | Logical NOT |

### Other
| Operator | Description |
|----------|-------------|
| `??` | Null coalesce |
| `? :` | Ternary |
| `...` | Spread |
| `=>` | Arrow |

---

## Control Flow

### If / Else
```versscript norun
if (score >= 90) {
    println("A")
} else if (score >= 80) {
    println("B")
} else {
    println("F")
}

§ Single-line (no braces)
if (x > 0) println("positive")

§ elseif keyword also works
if (x > 0) {
    println("positive")
} elseif (x < 0) {
    println("negative")
} else {
    println("zero")
}
```

### For Loop
```versscript
for (var i = 0; i < 10; i = i + 1) {
    println(i)
}
```

### ForEach Loop
```versscript
var fruits = ["apple", "banana", "cherry"]
foreach (fruit in fruits) {
    println(fruit)
}
```

### While Loop
```versscript
var count = 0
while (count < 5) {
    println(count)
    count = count + 1
}
```

### Forever Loop
```versscript
var i = 0
forever {
    if (i >= 10) break
    println(i)
    i = i + 1
}
```

### Switch
```versscript
switch (color) {
    case "red":
        println("Stop")
        break
    case "green":
        println("Go")
        break
    default:
        println("Unknown")
}
```

### Break / Continue
```versscript
for (var i = 0; i < 10; i = i + 1) {
    if (i == 5) break
    if (i % 2 == 0) continue
    println(i)
}
```

---

## Functions

### Declaration
```versscript
func greet(name) {
    return "Hello, " + name + "!"
}
println(greet("Alice"))

§ 'function' keyword also works
function add(a, b) {
    return a + b
}
```

### Lambda / Anonymous Functions
```versscript
var double = func(x) { return x * 2 }
println(double(5))  § 10

§ As arguments
var nums = [1, 2, 3, 4, 5]
var doubled = nums.map(func(x) { return x * 2 })
var evens = nums.filter(func(x) { return x % 2 == 0 })
var sum = nums.reduce(func(acc, x) { return acc + x }, 0)
```

### Recursion
```versscript
func fibonacci(n) {
    if (n <= 1) return n
    return fibonacci(n - 1) + fibonacci(n - 2)
}
println(fibonacci(10))  § 55
```

---

## Classes

### Declaration
```versscript
class Animal {
    func constructor(name, sound) {
        this.name = name
        this.sound = sound
    }
    
    func speak() {
        return this.name + " says " + this.sound
    }
}

var cat = new Animal("Cat", "Meow")
println(cat.speak())
```

### Inheritance
```versscript norun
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
dog.learn("sit")
dog.learn("shake")
println(dog.showTricks())
```

### Access Modifiers
```versscript
class Account {
    func constructor(owner, balance) {
        this.owner = owner
        this.balance = balance
    }
    
    public func getBalance() {
        return this.balance
    }
    
    private func validate() {
        return this.balance >= 0
    }
}
```

---

## Enums

```versscript
enum Color {
    RED,
    GREEN,
    BLUE
}

println(Color.RED)    § 0
println(Color.GREEN)  § 1
println(Color.BLUE)   § 2

§ Enums with custom values
enum Status {
    ACTIVE = 1,
    INACTIVE = 0,
    PENDING = 2
}
```

---

## Arrays

```versscript
var arr = [1, 2, 3, 4, 5]

§ Access
arr[0]              § 1
arr[arr.length()-1]  § 5

§ Methods
arr.push(6)          § Add to end
arr.pop()            § Remove from end
arr.shift()          § Remove from front
arr.unshift(0)       § Add to front
arr.length()         § Length
arr.join(", ")       § Join as string
arr.reverse()        § Reverse in place
arr.slice(1, 3)      § Slice
arr.indexOf(3)       § Find index
arr.includes(4)      § Check existence
arr.sort()           § Sort
arr.flat()           § Flatten
arr.clear()          § Clear all

§ Functional methods
arr.map(func(x) { return x * 2 })
arr.filter(func(x) { return x > 2 })
arr.reduce(func(acc, x) { return acc + x }, 0)
arr.forEach(func(x, i) { println(i + ": " + x) })
arr.every(func(x) { return x > 0 })
arr.some(func(x) { return x > 3 })
```

---

## Objects

```versscript
var person = {
    name: "Alice",
    age: 30,
    greet: func() {
        return "Hi, I'm " + this.name
    }
}

§ Access
person.name           § "Alice"
person["age"]         § 30
person.greet()        § "Hi, I'm Alice"
```

---

## HashMaps

```versscript
var map = HashMap()

§ Methods
map.set("key", "value")   § Set a key
map.get("key")             § Get a value
map.has("key")             § Check if key exists
map.delete("key")          § Remove a key
map.keys()                 § Get all keys
map.values()               § Get all values
map.size()                 § Number of entries
map.clear()                § Remove all entries
```

---

## Error Handling

```versscript
try {
    var result = riskyOperation()
    println(result)
} catch (e) {
    println("Error: " + e)
} finally {
    println("Cleanup done")
}

§ Throw errors
func divide(a, b) {
    if (b == 0) throw "Division by zero"
    return a / b
}
```

### Error Types

Versscript provides categorized error messages with source location:

| Error Type | When |
|------------|------|
| **SyntaxError** | Invalid syntax, unexpected tokens |
| **ReferenceError** | Undefined variables, missing methods |
| **TypeError** | Wrong type for operation |
| **ModuleError** | Module not found, import failure |
| **PermissionError** | Missing permission in settings |
| **MathError** | Division by zero, overflow |
| **ImportError** | File import failures |
| **ConfigError** | Invalid settings/configuration |
| **RuntimeError** | General runtime errors |

Error messages include file, line, and column:
```
SyntaxError: Unexpected token ':' at server.vs:42:15
  42 |     var x = invalid : syntax
```

---

## Modules

### Import
```versscript norun
§ Import built-in module
import crypto

§ Import with module: prefix
import module:crypto

§ Import with alias
import server -as srv

§ Import file
import file:"mylib.vs"

§ Import community module
import @author:modulename
import @author:modulename -as alias
```

### Built-in Modules
- `crypto` — SHA-256, MD5, UUID, random bytes, encryption
- `server` — HTTP server creation and routing
- `client` — TCP/HTTP client connections
- `db` — In-memory key-value database with file persistence
- `net` — DNS resolution, IP validation
- `http` — HTTP GET/POST requests
- `html` — HTML generation and templating
- `css` — CSS generation and utilities
- `js` — JavaScript code generation
- `cpp` — C++ native module loader and interop
- `json` — JSON parsing and stringification
- `math` — Mathematical functions and constants
- `string` — String manipulation utilities
- `regex` — Regular expressions
- `path` — Path manipulation
- `os` — Operating system information
- `time` — Time and date functions
- `process` — Process management
- `ram` / `memory` — Memory block management
- `define` / `types` — Type definitions and interfaces

See [MODULES.md](MODULES.md) for full module documentation.

---

## Community Modules

Import third-party modules published by community authors:

```versscript norun
import @author:modulename
import @lonidev:utils -as u
```

### Resolution Order
1. `vs_modules/@author/name/main.vs` (local project, walks up directories)
2. `~/.versscript/modules/@author/name/main.vs` (global install)

### Creating a Community Module

**Quick start:**
```bash
verss install @yourname:modulename
```

This scaffolds a module with the correct structure.

**Manual setup** — create a folder:
```
vs_modules/@yourname/modulename/main.vs
```

In `main.vs`, use the `exports` object to expose your module's API:
```versscript norun
// vs_modules/@yourname/utils/main.vs
<settings: commentMode=javascript>

exports.version = "1.0.0"

exports.greet = func(name) {
    return "Hello, " + name + "!"
}

exports.add = func(a, b) {
    return a + b
}
```

You can also use `module.exports` for a complete replacement:
```versscript norun
module.exports = {
    greet: func(name) { return "Hello, " + name + "!" },
    version: "1.0.0"
}
```

### Using `require()` for Local Modules

For project-internal modules, use `require()` instead of `import`:
```versscript norun
var helpers = require("./lib/helpers")
var config = require("./config")

println(helpers.formatDate())
println(config.appName)
```

### Module Audit Summary

Of 95 built-in modules, **74 (78%) can be recreated in pure Versscript**:
- String/Text: json, csv, html, markdown, xml, yaml, toml, string
- Data structures: stack, queue, set, hashmap, graph, tree, heap
- Math/Science: math, matrix, vector, geometry, physics, units
- Web logic: router, middleware, cors, session, jwt, sql
- Encoding: base64, hex, url, hash, encoding
- Utilities: cache, buffer, stream, diff, compress, i18n, args

**21 modules require C++** (system calls, sockets, crypto, filesystem, window API).

---

## Instances

Instances run code in separate threads:

```versscript
instance worker {
    for (var i = 0; i < 100; i = i + 1) {
        println("[Worker] " + i)
    }
}

§ The main thread continues while worker runs
println("Main thread continues...")
```

---

## Runtime Functions

Modify code at runtime:

```versscript
§ Modify an existing function
func hello() {
    return "Hello!"
}

runtime function hello() {
    return "Hello, World!"
}

println(hello())  § "Hello, World!"

§ Delete a variable
var temp = 42
delete temp
§ temp is no longer defined
```

---

## Permissions

Control script capabilities. Names are dotted; a parent grants its children and the most specific rule wins:

```versscript
Permissions {
    allow file
    deny file.delete
    allow net.http
}
println("granted")

§ Names include:
§ file.read, file.write, file.delete, file.execute
§ net.http, net.download, net.tcp.connect, net.tcp.listen, net.udp
§ input.keyboard, input.mouse, input.gamepad, input.hotkey
§ sys.clipboard.read, sys.clipboard.write, memory.allocate
§ process.exec (running programs), cpp (loading DLLs)
```

See [Permissions](permissions.md) for the full list.

---

## Settings

Configure the script environment via inline settings or `.vconf` files:

```versscript
<settings: commentMode=javascript>
<settings: maxIterations=1000000>
<settings: devMode=true>
```

### Settings Hierarchy (lowest to highest priority)
1. User config (global)
2. Project config (`.vconf` or `verscript_config.json`)
3. `.env` file
4. Script `<settings>` block
5. CLI flags (`-key:value`)

### CLI Settings Override
```bash
verss run -commentMode:python -maxIterations:500000 script.vs
```

---

## Environment Variables

Versscript automatically loads `.env` files from the script directory.

**.env file format:**
```env
API_KEY=your-secret-key
DB_HOST=localhost
DB_PORT=5432
# Comments are supported
APP_NAME="My App"
```

**Access in scripts:**
```versscript
§ env is available globally (no import needed)
var key = env.get("API_KEY")
var exists = env.has("DB_HOST")
var allKeys = env.keys()
```

| Function | Description |
|----------|-------------|
| `env.get(key)` | Get environment variable value |
| `env.has(key)` | Check if variable exists |
| `env.keys()` | List all .env variable names |

---

## Project Configuration

Projects use `verscript_config.json` for metadata:

```json
{
    "name": "my-project",
    "version": "1.0.0",
    "main": "main.vs",
    "description": "My Versscript project"
}
```

**Initialize with CLI:**
```bash
verss init
```

This creates:
- `verscript_config.json` — project metadata
- `.env` — environment variables
- `main.vs` — entry point script
- `vs_modules/` — community modules directory

**Access in scripts:**
```versscript norun
§ project is available globally (no import needed)
println(project.name)       § "my-project"
println(project.version)    § "1.0.0"
println(project.main)       § "main.vs"
println(project.configPath) § path to config file
```

---

## CLI Commands

| Command | Description |
|---------|-------------|
| `verss run <file>` | Execute a script |
| `verss run --dev <file>` | Execute with all permissions |
| `verss repl` | Interactive REPL |
| `verss compile <file>` | Compile to standalone `.exe` |
| `verss compile <file> --nowindow` | Compile without console window |
| `verss check <file>` | Syntax check without execution |
| `verss fmt <file>` | Format source code |
| `verss init` | Initialize new project |
| `verss install <@author:mod>` | Install / scaffold a community module |
| `verss version` | Show version info |
| `verss help` | Show help |

### Install Command

Create a community module scaffold:
```bash
verss install @myname:mymodule
```

This creates:
```
vs_modules/@myname/mymodule/
  main.vs        # Entry point with exports
  module.json    # Module metadata
```

### Compile Options
```bash
§ Basic compile
verss compile app.vs

§ Compile without console window (GUI apps)
verss compile app.vs --nowindow

§ The output .exe is self-contained and runs anywhere
```

---

## Built-in Functions

### I/O
| Function | Description |
|----------|-------------|
| `println(...)` | Print with newline |
| `print(...)` | Print without newline |
| `input(prompt)` | Read user input |

### Type
| Function | Description |
|----------|-------------|
| `typeof(val)` | Get type name |
| `toInt(val)` | Convert to integer |
| `toFloat(val)` | Convert to float |
| `toString(val)` | Convert to string |
| `toBool(val)` | Convert to boolean |
| `len(val)` | Get length |

### Math (via `math.` namespace)
| Function | Description |
|----------|-------------|
| `math.abs(x)` | Absolute value |
| `math.ceil(x)` | Ceiling |
| `math.floor(x)` | Floor |
| `math.round(x)` | Round |
| `math.sqrt(x)` | Square root |
| `math.cbrt(x)` | Cube root |
| `math.pow(x,y)` | Power |
| `math.exp(x)` | e^x |
| `math.sin(x)` | Sine |
| `math.cos(x)` | Cosine |
| `math.tan(x)` | Tangent |
| `math.log(x)` | Natural log |
| `math.log2(x)` | Base-2 log |
| `math.log10(x)` | Base-10 log |
| `math.random()` | Random 0-1 |
| `math.min(a,b)` | Minimum |
| `math.max(a,b)` | Maximum |
| `math.clamp(v,lo,hi)` | Clamp to range |
| `math.lerp(a,b,t)` | Linear interpolation |
| `math.solve(eq)` | Solve quadratic equation |
| `math.isPrime(n)` | Check if prime |
| `math.factorial(n)` | Factorial |
| `math.fibonacci(n)` | Nth Fibonacci |
| `math.gcd(a,b)` | Greatest common divisor |
| `math.lcm(a,b)` | Least common multiple |
| `math.sum(arr)` | Sum of array |
| `math.avg(arr)` | Average of array |
| `math.median(arr)` | Median of array |
| `math.stddev(arr)` | Standard deviation |
| `math.PI` | Pi constant |
| `math.E` | Euler's number |
| `math.TAU` | Tau (2π) |
| `math.PHI` | Golden ratio |
| `math.INF` | Infinity |

### String (via `string.` namespace)
| Function | Description |
|----------|-------------|
| `string.split(s, sep)` | Split string |
| `string.trim(s)` | Trim whitespace |
| `string.replace(s, old, new)` | Replace substring |
| `string.repeat(s, n)` | Repeat string |
| `string.padStart(s, len, ch)` | Pad start |
| `string.padEnd(s, len, ch)` | Pad end |
| `string.startsWith(s, pre)` | Check prefix |
| `string.endsWith(s, suf)` | Check suffix |
| `string.contains(s, sub)` | Check contains |
| `string.reverse(s)` | Reverse string |
| `string.template(tmpl, data)` | Template with `{{key}}` |

### Array (via `array.` namespace)
| Function | Description |
|----------|-------------|
| `array.create(size, val)` | Create array |
| `array.range(start, end)` | Range array |
| `array.from(val)` | Convert to array |
| `array.isArray(val)` | Check if array |

### JSON
| Function | Description |
|----------|-------------|
| `json.parse(str)` | Parse JSON string |
| `json.stringify(val)` | Convert to JSON |
| `json.isValid(str)` | Check if valid JSON |

### Time
| Function | Description |
|----------|-------------|
| `time.now()` | Current timestamp |
| `time.ms()` | Milliseconds since epoch |
| `time.sleep(ms)` | Sleep for milliseconds |
| `time.format(fmt)` | Format current time |

### System
| Function | Description |
|----------|-------------|
| `sys.exit(code)` | Exit program |
| `sys.args()` | Command line args |
| `sys.env(name)` | Environment variable |
| `sys.exec(cmd)` | Execute command |
| `sys.sleep(ms)` | Sleep milliseconds |

### Native Builtins (no import needed)
| Function | Description |
|----------|-------------|
| `download(url, path)` | Download file from URL to path (requires `net.download` permission) |
| `run(filePath)` | Execute a file and capture output (requires `file.execute` permission) |
| `open(filePath)` | Open file with system default application (requires `file.execute` permission) |
| `exec(command)` | Execute system command and return output |

### Module System
| Function | Description |
|----------|-------------|
| `require(path)` | Load a `.vs` file as a module, return its `exports` |
| `createModule()` | Create a new empty module object |
| `defineExport(exports, name, val)` | Add a named export to a module |
| `keys(obj)` | Get all keys of an object |
| `values(obj)` | Get all values of an object |
| `entries(obj)` | Get `[key, value]` pairs of an object |
| `assign(target, source)` | Copy properties from source to target |
| `hasProperty(obj, key)` | Check if object has a property |
| `deleteProperty(obj, key)` | Remove a property from an object |
| `structuredClone(val)` | Deep copy a value |
| `freeze(obj)` | Return a frozen copy of an object |
| `mixin(target, ...sources)` | Mix properties from multiple objects |
| `pipe(val, ...fns)` | Pipe value through functions |
| `compose(...fns)` | Compose functions right-to-left |

```versscript norun
// Using require() for local modules
var utils = require("./lib/helpers")
println(utils.greet("World"))

// Using module.exports pattern
// In helpers.vs:
module.exports = {
    greet: func(name) { return "Hello, " + name + "!" }
}
```

```versscript norun
<settings:
  CommentMode: "double-slash"
  Permissions: net.download, file.execute
>

// Download a file from the internet
download("https://example.com/file.zip", "file.zip")

// Run an executable
var output = run("program.exe")
println(output)

// Open a file with default app
open("document.pdf")
```

---

## Codeblock Execution

The `html`, `css`, `js`, and `cpp` modules include a `codeblock()` function that compiles/runs code in the respective language.

### HTML Codeblock
```versscript
import html
// Opens HTML in the default browser
html.codeblock("<h1>Hello World</h1><p>From Versscript!</p>")
```

### CSS Codeblock
```versscript
import css
// Preview CSS in the browser with optional HTML body
css.codeblock("body { background: #222; color: #0f0; } h1 { font-size: 3em; }", "CSS Preview", "<h1>Styled!</h1>")
```

### JS Codeblock
```versscript
import js
// Run JavaScript with Node.js (default)
var result = js.codeblock("console.log('Hello from Node.js!'); console.log(2 + 2);")
println(result)

// Or run in browser mode
js.codeblock("document.body.innerHTML = '<h1>Hello!</h1>';", "browser")
```

### C++ Codeblock
```versscript
import cpp
Permissions { allow process.exec }   // codeblock runs a compiler
// Compile and run C++ code (requires g++ or clang++ in PATH)
var output = cpp.codeblock("#include <iostream>\nint main() { std::cout << \"Hello from C++!\" << std::endl; return 0; }")
println(output)
```

---

## Community Module Requirements

All community modules (`vs_modules/`) **must** include a `<settings:>` block. Without it, the module will fail to load with an error.

```versscript norun
// vs_modules/@author/mymodule/main.vs
<settings:
  CommentMode: "double-slash"
  Permissions: file.read
  Description: "My utility module"
>

exports.greet = func(name) {
    return "Hello, " + name + "!"
}
```
| `sys.platform()` | OS platform |
