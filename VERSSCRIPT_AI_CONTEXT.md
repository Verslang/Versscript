# Versscript — Complete Language Reference for AI Context

> Paste this entire document into any AI chat (ChatGPT, Claude, Gemini, etc.) before asking questions about Versscript. This gives the AI full knowledge of the language.

---

## What is Versscript?

Versscript is a custom programming language implemented in C++20. It features a lexer, parser, AST, runtime, compiler, module system, permission system, and a VS Code extension. It can build scripts, servers, GUI apps, CLI tools, and compile to standalone executables.

- **File extensions:** `.vs`, `.verss`
- **CLI tool:** `verss`
- **Created by:** Lonidev
- **Implementation:** C++20, Win32 API for native features

---

## CLI Commands

```bash
verss run <file.vs>                 # Execute a script
verss run --dev <file.vs>           # Run with all permissions granted
verss repl                          # Interactive REPL
verss compile <file.vs>             # Compile to standalone .exe
verss compile <file.vs> --nowindow  # Compile as GUI app (no console window)
verss check <file.vs>               # Syntax check only
verss fmt <file.vs>                 # Auto-format code
verss init                          # Initialize a new project (creates verss.json)
verss install @author:module        # Install community module
verss version                       # Show version
verss help                          # Show help
```

**Flags:** `--dev` `--debug` `--comment-mode <mode>` `-O<level>` `-key:value` `--independent` `--dependent` `--no-window`

---

## Syntax Overview

### Variables & Constants

```versscript
var name = "Alice"
var age = 25
var pi = 3.14159
var active = true
var items = [1, 2, 3]
var config = {theme: "dark", lang: "en"}
const MAX = 100
let temp = 42
```

### Data Types (13 total)

| Type | Example |
|------|---------|
| INTEGER | `42`, `-15`, `0xFF`, `1_000_000` |
| FLOAT | `3.14`, `1e10`, `1.5E-3` |
| STRING | `"hello"`, `'world'` |
| BOOLEAN | `true`, `false` |
| ARRAY | `[1, 2, 3]` |
| OBJECT | `{key: "value"}` |
| HASHMAP | `HashMap()` |
| NULL | `null` |
| FUNCTION | `func(x) { return x }` |
| CLASS | `class Foo { ... }` |
| INSTANCE | `new Foo()` |
| NATIVE_FUNCTION | (built-in C++ function) |
| NONE | (uninitialized) |

### Number Literals

```versscript
42              § integer
3.14            § float
0xFF            § hex
1_000_000       § underscored
1e10            § scientific
```

### String Escapes

`\n` `\t` `\r` `\\` `\"` `\'` `\0`

### Comments

The default comment character is `§` (section sign). You can change the comment mode:

```versscript
<settings:
  CommentMode: "double-slash"
>
```

Supported modes (40+): `python` (`#`), `javascript`/`cpp` (`//`), `lua` (`--`), `haskell` (`--`), `sql` (`--`), `ruby` (`#`), `lisp` (`;`), `matlab` (`%`), `fortran` (`!`), `default` (`§`), and many more.

Block comments: `/* ... */`

### Operators

| Category | Operators |
|----------|-----------|
| Arithmetic | `+` `-` `*` `/` `%` `**` |
| Comparison | `==` `!=` `<` `>` `<=` `>=` |
| Logical | `&&` / `and`, `\|\|` / `or`, `!` / `not` |
| Bitwise | `&` `\|` `^` `~` `<<` `>>` |
| Assignment | `=` `+=` `-=` `*=` `/=` |
| Increment | `++` `--` |
| Other | `??` (nullish), `?:` (ternary), `.` (member), `->` (arrow), `@` (decorator) |

### Statement Separator

Statements can end with newline, `;`, or `§`:

```versscript
print("a"); print("b")§ print("c")
```

---

## Control Flow

### If / Else If / Else

```versscript
if (x > 10) {
    println("big")
} else if (x > 5) {
    println("medium")
} else {
    println("small")
}

// also supports: elseif
```

### While Loop

```versscript
var i = 0
while (i < 10) {
    println(i)
    i = i + 1
}
```

### For Loop

```versscript
for (var i = 0; i < 10; i++) {
    println(i)
}
```

### Foreach Loop

```versscript
var items = ["a", "b", "c"]
foreach (var item in items) {
    println(item)
}
```

### Forever Loop

```versscript
forever {
    println("infinite loop")
    break  // exit
}
```

### Switch / Case

```versscript
switch (value) {
    case "a" {
        println("alpha")
    }
    case "b" {
        println("beta")
    }
    default {
        println("other")
    }
}
```

---

## Functions

```versscript
func add(a, b) {
    return a + b
}

// Alternative keyword
function multiply(a, b) {
    return a * b
}

// Lambda / anonymous
var double = func(x) { return x * 2 }

// Call
println(add(3, 5))
println(double(4))
```

---

## Classes & OOP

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
dog.learn("sit")
dog.learn("shake")
println(dog.speak())         // Rex says Woof!
println(dog.showTricks())    // Rex knows: sit, shake
```

Multiple classes per file are allowed (Java-style).

---

## Error Handling

```versscript
try {
    var result = riskyOperation()
} catch (e) {
    println("Error: " + e)
} finally {
    println("Cleanup done")
}

throw "Something went wrong"
```

---

## Enums

```versscript
enum Color {
    Red, Green, Blue
}

println(Color.Red)    // 0
println(Color.Green)  // 1
println(Color.Blue)   // 2
```

---

## Imports & Modules

```versscript
// Import a standard module
import server
import crypto
import http

// Import another .vs file
import file:"utils.vs"

// Import with alias
import file:"helpers.vs" as helpers
```

---

## Settings Block

```versscript
<settings:
  CommentMode: "double-slash"
  StrictMode: true
  ModuleSource: "community"
  AllowCommunityModules: true
  CommunityModuleSource: "https://modules.versscript.dev"
>
```

---

## Permissions System

Versscript has a security permission system. Scripts must declare what they need:

### Modern Syntax (recommended)

```versscript
<settings:
  Permissions: file.read, file.write, net.http, crypto
>
```

### Legacy Syntax

```versscript
Permissions {
    allow fileRead
    allow fileWrite
    deny network
}
```

### All Permissions (60+)

| Category | Permissions |
|----------|------------|
| **File** | fileRead, fileWrite, fileDelete, fileList, fileMkdir, fileCopy, fileMove, fileStat, fileAppend |
| **Network** | network, httpGet, httpPost, httpPut, httpDelete, httpFetch, websocket, dns, net.download |
| **Server** | serverCreate, serverListen, serverRoute, serverStop, clientConnect |
| **System** | exec, env, processInfo, exit, sleep |
| **Crypto** | cryptoHash, cryptoRandom, cryptoUuid |
| **Database** | dbRead, dbWrite, dbDelete, dbKeys, dbClear, dbSave, dbLoad |
| **Memory** | memoryAlloc, memoryFree, memoryRead, memoryWrite |
| **Instances** | instanceCreate, instanceStop, instanceList, instanceJoin |
| **Modules** | moduleLoad, import |
| **Runtime** | runtimeModify, runtimeDelete, eval |
| **Special** | all (grant everything), none (deny all) |

Use `--dev` flag to bypass permissions during development.

---

## Built-in Functions (300+)

### I/O

```versscript
print("text")           // print without newline
println("text")         // print with newline
write("text")           // raw write
input.read("prompt> ")  // read line from user (when modules loaded, use input.read)
error("msg")            // print to stderr
format("Hello %s", name) // string formatting
```

### Type Functions

```versscript
typeof(x)      // returns type as string: "int", "float", "string", "bool", "array", "object", "function", "null"
toInt(x)       // convert to integer
toFloat(x)     // convert to float
toString(x)    // convert to string
toBool(x)      // convert to boolean
len(x)         // length of string/array/object
```

### Math Module (`math.*`)

```versscript
// Basic
math.abs(-5)          // 5
math.ceil(4.3)        // 5
math.floor(4.7)       // 4
math.round(4.5)       // 5
math.max(a, b)
math.min(a, b)
math.clamp(x, lo, hi)
math.sign(x)

// Powers & Roots
math.pow(2, 10)       // 1024
math.sqrt(16)         // 4
math.cbrt(27)         // 3
math.exp(1)           // 2.71828...

// Logarithms
math.log(x)           // natural log
math.log2(x)
math.log10(x)

// Trigonometry
math.sin(x)  math.cos(x)  math.tan(x)
math.asin(x) math.acos(x) math.atan(x) math.atan2(y, x)
math.sinh(x) math.cosh(x) math.tanh(x)
math.toRadians(deg)
math.toDegrees(rad)

// Number Theory
math.gcd(a, b)
math.lcm(a, b)
math.factorial(n)
math.fibonacci(n)
math.isPrime(n)

// Statistics
math.mean(arr)
math.median(arr)
math.mode(arr)
math.variance(arr)
math.stddev(arr)
math.sum(arr)
math.product(arr)

// Linear Algebra
math.dot(a, b)
math.cross(a, b)
math.magnitude(v)
math.normalize(v)
math.matrixMultiply(A, B)
math.transpose(M)
math.determinant(M)

// Calculus
math.solve("x^2 + 2x - 3 = 0")
math.derivative("x^3")
math.integrate("sin(x)")
math.lerp(a, b, t)

// Constants
math.PI       // 3.14159...
math.E        // 2.71828...
math.TAU      // 6.28318...
math.PHI      // 1.61803...
math.SQRT2    // 1.41421...
math.INF      // infinity
math.NaN      // not a number
```

### String Module (`string.*`)

```versscript
string.length(s)         // or s.length()
string.upper(s)          // or s.toUpperCase()
string.lower(s)          // or s.toLowerCase()
string.trim(s)
string.split(s, delim)   // or s.split(delim)
string.join(arr, delim)  // or arr.join(delim)
string.replace(s, old, new)
string.contains(s, sub)  // or s.contains(sub)
string.startsWith(s, prefix)
string.endsWith(s, suffix)
string.indexOf(s, sub)
string.substring(s, start, end)
string.charAt(s, i)
string.repeat(s, n)
string.reverse(s)
string.padLeft(s, len, ch)
string.padRight(s, len, ch)
string.capitalize(s)
string.isDigit(s)
string.isAlpha(s)
string.count(s, sub)
```

### Array Module

```versscript
var arr = [1, 2, 3, 4, 5]

// Methods on arrays
arr.push(6)
arr.pop()
arr.shift()
arr.unshift(0)
arr.indexOf(3)
arr.contains(3)
arr.reverse()
arr.sort()
arr.slice(1, 3)
arr.length()
arr.join(", ")

// Functional
arr.map(func(x) { return x * 2 })
arr.filter(func(x) { return x > 3 })
arr.reduce(func(acc, x) { return acc + x }, 0)
arr.forEach(func(x) { println(x) })
arr.every(func(x) { return x > 0 })
arr.some(func(x) { return x > 4 })

// Static
array.create(5, 0)     // [0, 0, 0, 0, 0]
array.range(1, 10)     // [1, 2, ..., 9]
array.flatten(nested)
array.unique(arr)
array.zip(a, b)
```

### HashMap

```versscript
var map = HashMap()
map.set("key", "value")
map.get("key")
map.has("key")
map.delete("key")
map.keys()
map.values()
map.size()
map.clear()

// Or use hashmap module:
var m = hashmap.create()
hashmap.set(m, "name", "Alice")
hashmap.get(m, "name")
```

### Object Functions

```versscript
keys(obj)
values(obj)
entries(obj)
assign(target, source)
hasProperty(obj, "key")
deleteProperty(obj, "key")
freeze(obj)
structuredClone(obj)
```

### JSON

```versscript
json.parse('{"name": "Alice"}')
json.stringify(obj)
json.isValid(str)
```

### File I/O (`file.*`)

```versscript
file.read("path.txt")             // read entire file
file.write("path.txt", "content") // write file
file.append("path.txt", "more")   // append to file
file.exists("path.txt")           // check if exists
file.delete("path.txt")           // delete file
file.list("./dir")                // list directory
file.mkdir("./newdir")            // create directory
file.copy("src", "dst")           // copy file
file.move("src", "dst")           // move/rename
file.stat("path.txt")             // file info (size, modified, etc.)
file.size("path.txt")             // file size
file.lines("path.txt")            // read as array of lines
file.getLine("f.txt", 5)          // get specific line
file.setLine("f.txt", 5, "new")   // set specific line
file.search("f.txt", "pattern")   // search in file
file.self()                       // path to current script
```

### Crypto

```versscript
crypto.sha256("text")
crypto.md5("text")
crypto.hash("sha512", "text")
crypto.uuid()
crypto.randomBytes(32)
crypto.hmac("sha256", "key", "data")
crypto.encrypt("aes", "key", "plaintext")
crypto.decrypt("aes", "key", "ciphertext")
```

### HTTP Client

```versscript
http.get("https://api.example.com/data")
http.post("https://api.example.com/data", body)
http.fetch(url, options)
```

### HTTP Server

```versscript
import server

var app = server.create(8080)

server.route(app, "GET", "/", func(req) {
    return {
        status: 200,
        body: "Hello World!"
    }
})

server.route(app, "GET", "/api/data", func(req) {
    return {
        status: 200,
        body: json.stringify({message: "OK"})
    }
})

server.listen(app)  // blocks and serves
server.stop(app)    // stop server
```

### Database (`db.*`)

```versscript
db.set("key", "value")
db.get("key")
db.has("key")
db.delete("key")
db.keys()
db.values()
db.size()
db.clear()
db.save("data.db")
db.load("data.db")
```

### OS / System

```versscript
os.platform()       // "windows", "linux", "macos"
os.arch()            // "x64", "arm64"
os.hostname()
os.username()
os.cpus()
os.memory()
os.uptime()
os.env("PATH")
os.setEnv("KEY", "value")
os.cwd()
os.home()
os.temp()
os.exec("command")
os.exit(0)
os.sleep(1000)       // milliseconds
os.pid()
```

### Process

```versscript
process.run("program", ["arg1", "arg2"])
process.spawn("program")
process.argv()       // command line arguments
process.pid()
```

### Time

```versscript
time.now()           // current timestamp string
time.unix()          // unix epoch milliseconds
time.sleep(1000)     // sleep ms
time.format(ts, fmt)
```

### Regex

```versscript
regex.match("text", "pattern")
regex.test("text", "pattern")
regex.replace("text", "pattern", "replacement")
regex.split("text", "pattern")
```

### RAM Memory

```versscript
ram.allocate("block1", 1024)
ram.store("block1", "key", "value")
ram.get("block1", "key")
ram.remove("block1", "key")
ram.free("block1")
ram.size("block1")
ram.used("block1")
ram.keys("block1")
ram.exists("block1")
ram.clear("block1")
ram.blocks()
ram.stats()
```

### Path

```versscript
path.join("dir", "file.txt")
path.dirname("/a/b/c.txt")    // "/a/b"
path.basename("/a/b/c.txt")   // "c.txt"
path.ext("file.vs")           // ".vs"
path.stem("file.vs")          // "file"
path.resolve("./relative")
path.normalize("a//b/../c")
path.isAbsolute("/root")
```

### Window / GUI

```versscript
// Dialogs
window.alert("Hello!")
window.confirm("Are you sure?")         // returns true/false
window.prompt("Enter name:", "default") // returns string
window.select("Choose:", ["A", "B"])    // returns selection

// File/folder pickers
window.fileDialog("Open File", "*.vs")
window.folderDialog("Select Folder")
window.colorPicker()

// Notifications
window.notification("Title", "Message")
window.progress("Loading...", 75)

// GUI app (opens in browser --app mode, looks like native window)
window.app("My App", "<html>...</html>", 800, 600)

// win module for advanced windows
var win = window.create({title: "App", width: 800, height: 600})
win.show("<html><body><h1>Hello</h1></body></html>")
```

### HTML / CSS / JS Generation

```versscript
// HTML
html.element("div", {class: "box"}, "content")
html.tag("h1", "Title")
html.document("My Page", "<h1>Hello</h1>")
html.list(["item1", "item2"], "ul")
html.table([["A", "B"], ["1", "2"]])
html.form("/submit", [html.input("text", "name")])
html.codeblock("<div>test</div>")

// CSS
css.rule(".box", {color: "red", padding: "10px"})
css.build([rule1, rule2])
css.media("max-width: 768px", rules)
css.gradient("linear", "red", "blue")
css.minify(cssString)
css.codeblock("body { margin: 0; }")

// JS
js.function("greet", ["name"], 'alert("Hi " + name)')
js.arrow(["x"], "x * 2")
js.addEventListener("click", handler)
js.fetch("url")
js.minify(jsString)
js.codeblock("console.log('hello')")
```

### C++ Interop

```versscript
cpp.boilerplate("mylib")    // generate C++ template
cpp.compile("mylib.cpp")    // compile to DLL
cpp.load("mylib.dll")       // load DLL
cpp.call("mylib", "func", [args])
cpp.unload("mylib")
```

---

## Extended Modules (70+)

These are automatically available — no import needed:

| Module | Key Methods |
|--------|------------|
| `stack` | push, pop, peek, size, isEmpty, clear, toArray |
| `queue` | enqueue, dequeue, peek, size, isEmpty |
| `set` | add, has, delete, size, values, union, intersect, difference |
| `graph` | addNode, addEdge, neighbors, bfs, dfs, shortestPath |
| `tree` | create, insert, search, traverse, height, size |
| `heap` | create, push, pop, peek, size |
| `csv` | parse, stringify, fromArray, header |
| `markdown` | bold, italic, heading, link, image, list, table, code |
| `xml` | parse, stringify, element |
| `yaml` | parse, stringify |
| `toml` | parse, stringify |
| `buffer` | create, write, read, slice, length, toString |
| `cache` | create, set, get, has, delete, clear, size |
| `router` | create, add, match |
| `cors` | create, headers |
| `jwt` | sign, verify, decode |
| `base64` | encode, decode |
| `hex` | encode, decode |
| `url` | parse, stringify, encode, decode |
| `color` | rgb, hex, hsl, random, lighten, darken, contrast |
| `validate` | isEmail, isURL, isIP, isUUID, isDate, isJSON, isHex, isBase64, isEmpty, matches, minLength, maxLength, inRange |
| `uuid` | v4, isValid |
| `semver` | parse, compare, satisfies, increment |
| `diff` | text, lines, words, chars |
| `zip`/`gzip`/`compress` | compress, decompress |
| `scheduler` | create, add, run, cancel, delay, interval |
| `timer` | start, stop, elapsed, reset |
| `event`/`emitter` | create, on, emit, off, once, listeners |
| `i18n` | create, t, setLocale, getLocale, addTranslation |
| `mime` | lookup, extension |
| `encoding` | utf8Encode, utf8Decode, toBytes, fromBytes |
| `stream` | create, write, read, pipe, close |
| `middleware` | create, use, run |
| `session` | create, get, set, destroy |
| `hash` | sha256, md5, sha512, crc32, murmur |

---

## Runtime Modification

```versscript
// Create a function at runtime
runtime function temp() {
    print("I'm temporary")
}

// Modify an existing function
modify temp {
    print("I'm modified now")
}

// Delete a runtime function
delete temp runtime     // temporary removal
delete temp forever     // permanent removal
```

---

## Multi-Instance Execution

```versscript
instance renderer {
    render.start()
}

instance logic {
    print("logic running")
}
```

Instances support shared memory, isolated memory, message passing, and parallel execution.

---

## Project Configuration (`verss.json`)

```json
{
  "name": "my-project",
  "version": "1.0.0",
  "main": "src/main.vs",
  "description": "My Versscript project"
}
```

---

## Complete Example: CLI Calculator

```versscript
<settings:
  CommentMode: "double-slash"
  StrictMode: true
>

func calculate(a, op, b) {
    if (op == "+") return a + b
    if (op == "-") return a - b
    if (op == "*") return a * b
    if (op == "/") {
        if (b == 0) {
            println("Error: Division by zero!")
            return 0
        }
        return a / b
    }
    if (op == "%" || op == "mod") return a % b
    if (op == "^" || op == "**") {
        var result = 1
        var i = 0
        while (i < b) {
            result = result * a
            i = i + 1
        }
        return result
    }
    println("Unknown operator: " + op)
    return 0
}

println("=============================")
println("  Versscript CLI Calculator  ")
println("=============================")
println("")
println("Operators: + - * / % ^ (power)")
println("Type 'quit' to exit")
println("")

var running = true
while (running) {
    var line = input.read("calc> ")

    if (line == "quit" || line == "exit" || line == "q") {
        println("Goodbye!")
        running = false
    } else if (line != "") {
        var parts = line.split(" ")
        if (len(parts) == 3) {
            var a = toFloat(parts[0])
            var op = parts[1]
            var b = toFloat(parts[2])
            var result = calculate(a, op, b)
            println("  = " + toString(result))
        } else {
            println("  Usage: <number> <operator> <number>")
        }
    }
}
```

---

## Complete Example: HTTP Server

```versscript
import server

var app = server.create(8080)

server.route(app, "GET", "/", func(req) {
    return {
        status: 200,
        body: "Welcome to Versscript Server!"
    }
})

server.route(app, "GET", "/api/hello", func(req) {
    return {
        status: 200,
        body: json.stringify({message: "Hello from Versscript!", version: "1.0"})
    }
})

server.listen(app)
```

---

## Complete Example: Classes & OOP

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
    func describe() {
        return "Circle with radius " + this.radius + ", area = " + this.area()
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
}

var c = new Circle(5)
var r = new Rectangle(4, 6)
println(c.describe())    // Circle with radius 5, area = 78.5398...
println(r.area())        // 24
```

---

## Complete Example: File Operations

```versscript
<settings:
  Permissions: file.read, file.write, file.delete
>

// Write a file
file.write("output.txt", "Hello Versscript!\nLine 2\nLine 3")

// Read it back
var content = file.read("output.txt")
println("Content: " + content)

// Read as lines
var lines = file.lines("output.txt")
foreach (var line in lines) {
    println("  > " + line)
}

// Check existence
println("Exists: " + file.exists("output.txt"))
println("Size: " + file.size("output.txt"))

// Cleanup
file.delete("output.txt")
```

---

## Keywords (54 total)

`if` `else` `elseif` `while` `for` `foreach` `return` `break` `continue` `forever` `switch` `case` `default` `function` `func` `class` `new` `this` `extends` `constructor` `enum` `static` `private` `public` `import` `module` `as` `instance` `runtime` `modify` `delete` `try` `catch` `finally` `throw` `var` `let` `const` `true` `false` `null` `and` `or` `not` `in` `server` `client` `file` `settings` `Permissions` `allow` `deny` `super`

---

## Common Patterns

### Input handling with modules loaded

When extended modules are loaded (the default), `input` becomes a module object. Use `input.read("prompt")` instead of `input("prompt")`.

### Permission errors

If you get a permission error, either add the permission to your settings block or run with `--dev` flag.

### GUI apps

Use `window.app()` for quick HTML-based GUIs that open in a chromeless browser window (looks like a native app). Use `window.create()` + `win.show()` for more control.

---

## How to Ask an AI About Versscript

After pasting this document, you can ask things like:
- "Write a Versscript program that..."
- "How do I use the file module in Versscript?"
- "Debug this Versscript code: ..."
- "Convert this Python script to Versscript"
- "What's the equivalent of JavaScript's fetch() in Versscript?"
