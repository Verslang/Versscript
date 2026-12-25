# Versscript Modules Reference

## Overview

Versscript includes several built-in modules for common tasks. Import them with:

```versscript norun
import moduleName
§ or
import module:moduleName
§ or with alias
import moduleName -as alias
```

---

## crypto

Cryptographic functions for hashing, random data, and UUID generation.

```versscript
import crypto
```

| Function | Description | Example |
|----------|-------------|---------|
| `crypto.sha256(data)` | SHA-256 hash | `crypto.sha256("hello")` |
| `crypto.md5(data)` | MD5 hash | `crypto.md5("hello")` |
| `crypto.hash(algo, data)` | Hash with algorithm | `crypto.hash("sha256", "hello")` |
| `crypto.uuid()` | Generate UUID v4 | `crypto.uuid()` |
| `crypto.randomBytes(n)` | Random hex bytes | `crypto.randomBytes(16)` |
| `crypto.hmac(data, key)` | HMAC-SHA256 | `crypto.hmac("data", "key")` |
| `crypto.encrypt(data, key)` | AES encrypt | `crypto.encrypt("data", "key")` |
| `crypto.decrypt(data, key)` | AES decrypt | `crypto.decrypt("enc", "key")` |

### Example
```versscript
import crypto

var hash = crypto.sha256("my password" + "salt")
var id = crypto.uuid()
println("Hash: " + hash)
println("ID: " + id)
```

---

## http

HTTP client for making web requests.

```versscript
import http
```

| Function | Description | Example |
|----------|-------------|---------|
| `http.get(url)` | HTTP GET request | `http.get("https://api.example.com/data")` |
| `http.post(url, body)` | HTTP POST request | `http.post("https://api.example.com/data", '{"key":"value"}')` |
| `http.fetch(url, options)` | Fetch with options | `http.fetch("https://api.example.com", opts)` |

### Example
```versscript
import http
Permissions { allow net.http }

var response = http.get("https://api.github.com/zen")
println(response)
```

---

## server

HTTP server creation and routing.

```versscript
import server
```

| Function | Description | Example |
|----------|-------------|---------|
| `server.create(port)` | Create server | `server.create(8080)` |
| `server.route(srv, method, path, handler)` | Add route | `server.route(app, "GET", "/", handler)` |
| `server.static(srv, path, dir)` | Serve static files | `server.static(app, "/public", "./static")` |
| `server.listen(srv)` | Start listening | `server.listen(app)` |
| `server.stop(srv)` | Stop server | `server.stop(app)` |

### Example
```versscript norun
import server

var app = server.create(3000)
server.route(app, "GET", "/", func(req) {
    return {status: 200, body: "Hello World!"}
})
server.listen(app)
```

---

## client

TCP/HTTP client connections.

```versscript
import client
```

| Function | Description | Example |
|----------|-------------|---------|
| `client.connect(host, port)` | Connect to host | `client.connect("localhost", 8080)` |
| `client.send(conn, data)` | Send data | `client.send(conn, "hello")` |
| `client.close(conn)` | Close connection | `client.close(conn)` |

---

## db

In-memory key-value database with optional file persistence.

```versscript
import db
```

| Function | Description | Example |
|----------|-------------|---------|
| `db.set(key, value)` | Store a value | `db.set("user:1", "Alice")` |
| `db.get(key)` | Retrieve a value | `db.get("user:1")` |
| `db.has(key)` | Check if key exists | `db.has("user:1")` |
| `db.delete(key)` | Delete a key | `db.delete("user:1")` |
| `db.keys()` | List all keys | `db.keys()` |
| `db.values()` | List all values | `db.values()` |
| `db.size()` | Number of entries | `db.size()` |
| `db.clear()` | Remove all data | `db.clear()` |
| `db.save(file)` | Save to file | `db.save("data.json")` |
| `db.load(file)` | Load from file | `db.load("data.json")` |

### Example
```versscript
import db

db.set("count", "0")
var count = toInt(db.get("count"))
count = count + 1
db.set("count", toString(count))
println("Count: " + db.get("count"))
```

---

## net

Network utility functions.

```versscript
import net
```

| Function | Description | Example |
|----------|-------------|---------|
| `net.resolve(hostname)` | DNS resolution | `net.resolve("google.com")` |
| `net.isIPv4(addr)` | Check IPv4 format | `net.isIPv4("192.168.1.1")` |
| `net.isIPv6(addr)` | Check IPv6 format | `net.isIPv6("::1")` |

---

## html

HTML generation and templating module for building web pages programmatically.

```versscript
import html
```

| Function | Description | Example |
|----------|-------------|---------|
| `html.element(tag, attrs?, content?)` | Create HTML element | `html.element("div", {class: "box"}, "Hello")` |
| `html.escape(str)` | Escape HTML special chars | `html.escape("<script>")` |
| `html.unescape(str)` | Unescape HTML entities | `html.unescape("&lt;div&gt;")` |
| `html.document(title, head?, body)` | Full HTML5 document | `html.document("My Page", "", "<h1>Hi</h1>")` |
| `html.tag(name)` | Get open/close tag pair | `html.tag("div")` → `{open, close}` |
| `html.link(href, rel?)` | Create `<link>` element | `html.link("style.css")` |
| `html.script(src, inline?)` | Create `<script>` element | `html.script("app.js")` |
| `html.style(css)` | Create `<style>` element | `html.style("body { margin: 0; }")` |
| `html.img(src, alt?, attrs?)` | Create `<img>` element | `html.img("logo.png", "Logo")` |
| `html.a(href, text, attrs?)` | Create `<a>` element | `html.a("/about", "About Us")` |
| `html.list(items, ordered?)` | Create list from array | `html.list(["One", "Two"], false)` |
| `html.table(rows, headers?)` | Create table from 2D array | `html.table(data, true)` |
| `html.form(action, method?, content)` | Create form element | `html.form("/submit", "POST", inputs)` |
| `html.input(type, name, attrs?)` | Create input element | `html.input("text", "email")` |
| `html.meta(name, content)` | Create meta tag | `html.meta("description", "My site")` |
| `html.render(template, data)` | Template with `{{key}}` | `html.render("<h1>{{title}}</h1>", {title: "Hi"})` |
| `html.doctype()` | HTML5 doctype | `html.doctype()` |
| `html.comment(text)` | HTML comment | `html.comment("TODO")` |
| `html.attrs(obj)` | Object to attribute string | `html.attrs({id: "main"})` |
| `html.codeblock(htmlCode, title?)` | Open HTML in default browser | `html.codeblock("<h1>Hello!</h1>")` |

### Example
```versscript
Permissions { allow file }
import html

var page = html.document("My Site",
    html.link("style.css"),
    html.element("div", {class: "container"},
        html.element("h1", {}, "Welcome") +
        html.element("p", {}, "Built with Versscript") +
        html.a("/docs", "Documentation")
    )
)
file.write("index.html", page)
```

---

## css

CSS generation and utility module for building stylesheets programmatically.

```versscript
import css
```

| Function | Description | Example |
|----------|-------------|---------|
| `css.rule(selector, props)` | Create CSS rule block | `css.rule("body", {margin: "0", padding: "0"})` |
| `css.build(rules)` | Combine rules into stylesheet | `css.build([rule1, rule2])` |
| `css.media(query, rules)` | Create `@media` query | `css.media("(max-width: 768px)", rules)` |
| `css.keyframes(name, frames)` | Create `@keyframes` | `css.keyframes("fade", {"0%": {opacity: "0"}})` |
| `css.var(name, value?)` | CSS custom property | `css.var("primary", "#007bff")` |
| `css.inline(props)` | Generate inline style | `css.inline({color: "red", fontSize: "16px"})` |
| `css.import(url)` | `@import` statement | `css.import("fonts.css")` |
| `css.fontFace(family, src, props?)` | `@font-face` rule | `css.fontFace("Inter", "inter.woff2")` |
| `css.gradient(type, ...colors)` | CSS gradient string | `css.gradient("linear", "#000", "#fff")` |
| `css.rgba(r, g, b, a?)` | rgba/rgb color string | `css.rgba(255, 0, 0, 0.5)` |
| `css.hsl(h, s, l, a?)` | hsl/hsla color string | `css.hsl(210, 100, 50)` |
| `css.minify(css)` | Basic CSS minification | `css.minify(stylesheet)` |
| `css.codeblock(css, title?, bodyHtml?)` | Preview CSS in browser | `css.codeblock("h1{color:red}", "Preview", "<h1>Hi</h1>")` |
```versscript
Permissions { allow file }
import css

var styles = css.build([
    css.rule("body", {
        margin: "0",
        fontFamily: "'Inter', sans-serif",
        backgroundColor: "#0a0a0a",
        color: "#ffffff"
    }),
    css.rule(".container", {
        maxWidth: "1200px",
        margin: "0 auto",
        padding: "2rem"
    }),
    css.media("(max-width: 768px)", css.rule(".container", {
        padding: "1rem"
    }))
])
file.write("style.css", styles)
```

---

## js

JavaScript code generation module for creating client-side scripts programmatically.

```versscript
import js
```

| Function | Description | Example |
|----------|-------------|---------|
| `js.function(name, params, body)` | Create JS function | `js.function("greet", "name", "alert(name)")` |
| `js.arrow(params, body)` | Arrow function | `js.arrow("x", "return x * 2")` |
| `js.var(name, value)` | `let` declaration | `js.var("count", "0")` |
| `js.constant(name, value)` | `const` declaration | `js.constant("API", "'https://...'")` |
| `js.addEventListener(elem, event, handler)` | Event listener | `js.addEventListener("btn", "click", "handler")` |
| `js.querySelector(selector)` | querySelector code | `js.querySelector(".nav")` |
| `js.querySelectorAll(selector)` | querySelectorAll code | `js.querySelectorAll("li")` |
| `js.getElementById(id)` | getElementById code | `js.getElementById("app")` |
| `js.fetch(url, options?)` | Fetch API call | `js.fetch("/api/data")` |
| `js.console(method, msg)` | Console logging | `js.console("log", "Hello")` |
| `js.class(name, body)` | ES6 class | `js.class("App", "constructor() {}")` |
| `js.iife(body)` | IIFE wrapper | `js.iife("console.log('init')")` |
| `js.domReady(code)` | DOMContentLoaded | `js.domReady("init()")` |
| `js.stringify(value)` | JSON.stringify code | `js.stringify("data")` |
| `js.import(module)` | ES module import | `js.import("./utils.js")` |
| `js.export(name)` | ES module export | `js.export("App")` |
| `js.async(name, params, body)` | Async function | `js.async("fetchData", "", "await fetch(...)")` |
| `js.minify(code)` | Basic JS minification | `js.minify(script)` |
| `js.codeblock(code, mode?)` | Run JS with Node.js or browser | `js.codeblock("console.log('hi')")` / `js.codeblock(code, "browser")` |

### Example
```versscript
import js

var script = js.domReady(
    js.var("btn", js.getElementById("submit")) + "\n" +
    js.addEventListener("btn", "click", js.arrow("e", "e.preventDefault();\nalert('Clicked!');"))
)
println(script)
```

---

## cpp

C++ native module loader for loading and calling functions from compiled DLLs/shared libraries.

```versscript
import cpp
```

| Function | Description | Example |
|----------|-------------|---------|
| `cpp.compile(source, output, flags?)` | Compile C++ to DLL | `cpp.compile("mod.cpp", "mod.dll")` |
| `cpp.load(dllPath)` | Load shared library | `cpp.load("mylib.dll")` |
| `cpp.call(handle, func, ...args)` | Call exported function | `cpp.call(lib, "hello")` |
| `cpp.unload(handle)` | Unload library | `cpp.unload(lib)` |
| `cpp.hasFunction(handle, name)` | Check if function exists | `cpp.hasFunction(lib, "add")` |
| `cpp.generate(name, ret, params, body)` | Generate C++ source | `cpp.generate("add", "int", "int a, int b", "return a+b;")` |
| `cpp.boilerplate()` | Get module boilerplate | `cpp.boilerplate()` |
| `cpp.codeblock(code, flags?)` | Compile and run C++ code | `cpp.codeblock("#include<iostream>\nint main(){std::cout<<\"Hi\";}")` |

### Creating a C++ Module
1. Generate boilerplate:
```versscript
Permissions { allow file }
import cpp
file.write("mymodule.cpp", cpp.boilerplate())
```

2. Edit the `.cpp` file — export functions with this signature:
```cpp
extern "C" {
    __declspec(dllexport) const char* myFunc(const char* jsonArgs) {
        // Parse args, do work, return string result
        static std::string result = "Hello from C++!";
        return result.c_str();
    }
}
```

3. Compile and use:
```versscript
import cpp
Permissions { allow process.exec, cpp }   // compile runs a compiler, load loads a DLL

var result = cpp.compile("mymodule.cpp", "mymodule.dll")
if (result.success) {
    var lib = cpp.load("mymodule.dll")
    var output = cpp.call(lib, "myFunc", "arg1", "arg2")
    println(output)
    cpp.unload(lib)
}
```

---

## File I/O

File operations are available through the `file` namespace (built-in, no import needed).

| Function | Description |
|----------|-------------|
| `file.read(path)` | Read file contents |
| `file.write(path, content)` | Write to file |
| `file.append(path, content)` | Append to file |
| `file.exists(path)` | Check if file exists |
| `file.delete(path)` | Delete a file |
| `file.list(dir)` | List directory contents |
| `file.mkdir(dir)` | Create directory |
| `file.copy(src, dst)` | Copy file |
| `file.move(src, dst)` | Move/rename file |
| `file.stat(path)` | Get file info |
| `file.size(path)` | File size in bytes |
| `file.lines(path)` | Read file as line array |
| `file.getLine(path, n)` | Get nth line |
| `file.setLine(path, n, text)` | Set nth line |
| `file.deleteLine(path, n)` | Delete nth line |
| `file.search(path, query)` | Search for text in file |
| `file.replace(path, old, new)` | Replace text in file |
| `file.inject(path, pos, text)` | Inject text at position |
| `file.self()` | Current script file path |
| `file.isDir(path)` | Check if directory |
| `file.ext(path)` | Get file extension |
| `file.name(path)` | Get file name |
| `file.abs(path)` | Get absolute path |
| `file.head(path, n?)` | First n lines (default 10) |
| `file.tail(path, n?)` | Last n lines (default 10) |
| `file.count(path, query)` | Count occurrences |
| `file.searchReplace(path, s, r)` | Search and replace all |
| `file.getRange(path, start, end)` | Get line range |

### Example
```versscript
Permissions { allow file }
file.write("output.txt", "Hello, Versscript!")
var content = file.read("output.txt")
println(content)

if (file.exists("output.txt")) {
    println("File exists!")
}
```

---

## json

JSON parsing and serialization.

```versscript
import json
```

| Function | Description | Example |
|----------|-------------|---------|
| `json.parse(str)` | Parse JSON string | `json.parse('{"name":"Alice"}')` |
| `json.stringify(val, pretty?)` | Serialize to JSON | `json.stringify(obj, true)` |
| `json.isValid(str)` | Check if valid JSON | `json.isValid('{"a":1}')` |

---

## math

Mathematical functions and constants (built-in, no import needed).

| Function | Description |
|----------|-------------|
| `math.abs(x)` | Absolute value |
| `math.ceil(x)` | Ceiling |
| `math.floor(x)` | Floor |
| `math.round(x, precision?)` | Round to precision |
| `math.sqrt(x)` | Square root |
| `math.cbrt(x)` | Cube root |
| `math.pow(base, exp)` | Power |
| `math.exp(x)` | e^x |
| `math.log(x)` | Natural log |
| `math.log2(x)` | Base-2 log |
| `math.log10(x)` | Base-10 log |
| `math.sin(x)` | Sine (radians) |
| `math.cos(x)` | Cosine (radians) |
| `math.tan(x)` | Tangent (radians) |
| `math.asin(x)` | Arc sine |
| `math.acos(x)` | Arc cosine |
| `math.atan(x)` | Arc tangent |
| `math.atan2(y, x)` | Two-argument arc tangent |
| `math.min(a, b)` | Minimum |
| `math.max(a, b)` | Maximum |
| `math.clamp(val, lo, hi)` | Clamp to range |
| `math.sign(x)` | Sign (-1, 0, 1) |
| `math.radians(deg)` | Degrees to radians |
| `math.degrees(rad)` | Radians to degrees |
| `math.random()` | Random float [0,1) |
| `math.lerp(a, b, t)` | Linear interpolation |
| `math.solve(equation)` | Solve quadratic |
| `math.isPrime(n)` | Check if prime |
| `math.factorial(n)` | Factorial |
| `math.fibonacci(n)` | Nth Fibonacci |
| `math.gcd(a, b)` | Greatest common divisor |
| `math.lcm(a, b)` | Least common multiple |
| `math.sum(arr)` | Sum of array |
| `math.avg(arr)` | Average of array |
| `math.median(arr)` | Median of array |
| `math.stddev(arr)` | Standard deviation |
| `math.distance(x1,y1,x2,y2)` | 2D distance |
| `math.map(v,inMin,inMax,outMin,outMax)` | Map range |

### Constants
| Constant | Value | Description |
|----------|-------|-------------|
| `math.PI` | 3.14159... | Pi |
| `math.E` | 2.71828... | Euler's number |
| `math.TAU` | 6.28318... | Tau (2π) |
| `math.PHI` | 1.61803... | Golden ratio |
| `math.SQRT2` | 1.41421... | √2 |
| `math.INF` | ∞ | Infinity |

---

## string

String manipulation utilities (also aliased as `str`, `text`).

| Function | Description |
|----------|-------------|
| `string.split(str, sep)` | Split string |
| `string.join(arr, sep)` | Join array to string |
| `string.trim(str)` | Trim whitespace |
| `string.replace(str, old, new)` | Replace substring |
| `string.repeat(str, n)` | Repeat string |
| `string.padStart(str, len, fill?)` | Pad start |
| `string.padEnd(str, len, fill?)` | Pad end |
| `string.startsWith(str, prefix)` | Check prefix |
| `string.endsWith(str, suffix)` | Check suffix |
| `string.contains(str, sub)` | Check contains |
| `string.reverse(str)` | Reverse string |
| `string.upper(str)` | Uppercase |
| `string.lower(str)` | Lowercase |
| `string.isNumeric(str)` | Check if numeric |
| `string.isAlpha(str)` | Check if alphabetic |
| `string.isAlphaNum(str)` | Check if alphanumeric |
| `string.template(tmpl, data)` | Template with `{{key}}` |

---

## regex

Regular expression operations.

```versscript
import regex
```

| Function | Description | Example |
|----------|-------------|---------|
| `regex.match(str, pattern)` | Find matches | `regex.match("hello 123", "\\d+")` |
| `regex.test(str, pattern)` | Test pattern | `regex.test("abc", "^[a-z]+$")` |
| `regex.replace(str, pattern, replacement)` | Regex replace | `regex.replace("hello", "[aeiou]", "*")` |
| `regex.split(str, pattern)` | Split by pattern | `regex.split("a,b,,c", ",+")` |

---

## os

Operating system information.

| Function | Description |
|----------|-------------|
| `os.platform()` | OS platform name |
| `os.arch()` | CPU architecture |
| `os.hostname()` | Machine hostname |
| `os.username()` | Current username |
| `os.tmpdir()` | Temp directory |
| `os.homedir()` | Home directory |
| `os.cpus()` | CPU core count |
| `os.memory()` | Total memory bytes |
| `os.uptime()` | System uptime seconds |

---

## time

Time and date functions.

| Function | Description |
|----------|-------------|
| `time.now()` | Current timestamp string |
| `time.ms()` | Milliseconds since epoch |
| `time.sleep(ms)` | Sleep for milliseconds |
| `time.format(fmt)` | Format current time |

---

## process

Process management.

| Function | Description |
|----------|-------------|
| `process.exec(cmd)` | Execute command |
| `process.spawn(cmd, args?)` | Spawn process |
| `process.pid()` | Current process ID |
| `process.exit(code?)` | Exit process |
| `process.env(key?)` | Environment variable |
| `process.cwd()` | Current directory |

---

## path

Path manipulation utilities.

| Function | Description |
|----------|-------------|
| `path.join(...parts)` | Join path parts |
| `path.dirname(path)` | Directory name |
| `path.basename(path)` | Base filename |
| `path.ext(path)` | File extension |
| `path.resolve(path)` | Absolute path |
| `path.normalize(path)` | Normalize path |

---

## ram / memory

Memory block management for low-level data storage.

```versscript
import ram
```

| Function | Description |
|----------|-------------|
| `ram.allocate(name, size)` | Allocate memory block |
| `ram.store(block, key, value)` | Store value in block |
| `ram.get(block, key)` | Get value from block |
| `ram.remove(block, key)` | Remove key from block |
| `ram.free(block)` | Free memory block |
| `ram.size(block)` | Block capacity |
| `ram.used(block)` | Used bytes |
| `ram.keys(block)` | Keys in block |
| `ram.clear(block)` | Clear block data |
| `ram.exists(block)` | Check if block exists |
| `ram.blocks()` | List all blocks |
| `ram.stats()` | Memory statistics |

---

## define / types

Type definition and interface system.

```versscript
import define
```

| Function | Description |
|----------|-------------|
| `define.function(name, fn)` | Register function definition |
| `define.type(name, schema)` | Register type schema |
| `define.interface(name, methods)` | Register interface |
| `define.listAll()` | List all definitions |
| `define.typeof(value)` | Get type name |

---

## env (Global)

Environment variables loaded from `.env` file (no import needed).

| Function | Description |
|----------|-------------|
| `env.get(key)` | Get env variable value |
| `env.has(key)` | Check if variable exists |
| `env.keys()` | List all variable names |

---

## project (Global)

Project configuration from `verscript_config.json` (no import needed).

| Property | Description |
|----------|-------------|
| `project.name` | Project name |
| `project.version` | Project version |
| `project.main` | Entry point file |

---

## window

GUI and dialog module for creating windows, alerts, forms, and interactive apps.

```versscript
import window
```

### Dialogs

| Function | Description |
|----------|-------------|
| `window.alert(message, title?)` | Show alert dialog |
| `window.confirm(message, title?)` | Yes/No confirmation → `bool` |
| `window.prompt(message, defaultValue?)` | Input dialog → `string` |
| `window.select(message, options, title?)` | Dropdown selection dialog → `string` |

### File Dialogs

| Function | Description |
|----------|-------------|
| `window.fileDialog(mode?, filter?, title?)` | Open/Save file dialog → `string` path |
| `window.folderDialog(title?)` | Folder browser dialog → `string` path |
| `window.colorPicker(title?)` | Color picker → hex color `string` |

### GUI Windows

| Function | Description |
|----------|-------------|
| `window.create(options?)` | Create window object `{title, width, height, mode, html, resizable}` |
| `window.form(options)` | Interactive form `{title, fields: [{name, type, label, value, options}]}` |
| `window.progress(title, percent)` | Progress bar dialog |
| `window.table(data, title?)` | Display array of objects as HTML table |
| `window.list(items, title?)` | List selection dialog |
| `window.notification(title, message)` | System toast notification |
| `window.app(options)` | Full GUI app `{title, body, css, js, width, height}` |

### Window Object Methods

After `window.create()`, the returned window object has:

| Method | Description |
|--------|-------------|
| `win.setTitle(title)` | Set window title |
| `win.setSize(width, height)` | Set window size |
| `win.setHtml(htmlString)` | Set HTML content (switches to html mode) |
| `win.loadFile(path)` | Load HTML file |
| `win.on(event, callback)` | Register event handler |
| `win.show()` | Show the window |
| `win.close()` | Close the window |

### Example: GUI Application
```versscript norun
import window

// Simple app with custom HTML/CSS/JS
window.app({
    title: "My App",
    body: "<h1>Welcome</h1><button onclick='alert(\"Hello!\")'>Click Me</button>",
    css: ".content { text-align: center; }",
    js: "console.log('App loaded')"
})
```

### Example: File Operations
```versscript norun
import window

// Pick a file
var path = window.fileDialog("open", "Text files (*.txt)|*.txt")
println("Selected: " + path)

// Pick a color
var color = window.colorPicker()
println("Color: " + color)
```
| `project.configPath` | Path to config file |

---

## Writing Community Modules

Community modules are written in pure Versscript and distributed via the `vs_modules` directory.

### Quick Start
```bash
verss install @yourname:modulename
```

### Module Structure
```
vs_modules/@yourname/modulename/
  main.vs         # Entry point
  module.json     # Metadata (optional)
```

### Exporting

Use the `exports` object to expose your module's API:
```versscript norun
<settings: commentMode=javascript>

exports.version = "1.0.0"

exports.greet = func(name) {
    return "Hello, " + name + "!"
}

exports.add = func(a, b) {
    return a + b
}
```

Or use `module.exports` for a full replacement:
```versscript norun
module.exports = {
    greet: func(name) { return "Hello!" },
    version: "2.0.0"
}
```

### Using `require()` for Sub-Modules

Within your module, use `require()` to load other `.vs` files:
```versscript norun
var helpers = require("./helpers")
var config = require("./config")

exports.run = func() {
    return helpers.format(config.defaultName)
}
```

### Module System Built-ins

These functions are available globally (no import needed):

| Function | Description |
|----------|-------------|
| `require(path)` | Load a `.vs` file and return its exports |
| `createModule()` | Create an empty module object |
| `defineExport(exports, name, value)` | Add a named export |
| `keys(obj)` | Get all property keys |
| `values(obj)` | Get all property values |
| `entries(obj)` | Get `[key, value]` pairs |
| `assign(target, ...sources)` | Copy properties between objects |
| `hasProperty(obj, key)` | Check for a property |
| `deleteProperty(obj, key)` | Remove a property |
| `structuredClone(val)` | Deep copy a value |
| `pipe(val, ...fns)` | Pipe value through functions |
| `compose(...fns)` | Compose functions right-to-left |

### Example: Full Module

```versscript norun
// vs_modules/@lonidev/mathutils/main.vs
<settings: commentMode=javascript>

exports.name = "mathutils"
exports.version = "1.0.0"

exports.clamp = func(val, min, max) {
    if (val < min) { return min }
    if (val > max) { return max }
    return val
}

exports.lerp = func(a, b, t) {
    return a + (b - a) * t
}

exports.isPrime = func(n) {
    if (n < 2) { return false }
    if (n < 4) { return true }
    if (n % 2 == 0) { return false }
    var i = 3
    while (i * i <= n) {
        if (n % i == 0) { return false }
        i = i + 2
    }
    return true
}
```

Usage:
```versscript norun
import @lonidev:mathutils -as mu

println(mu.clamp(15, 0, 10))   // 10
println(mu.lerp(0, 100, 0.5))  // 50
println(mu.isPrime(17))        // true
```
