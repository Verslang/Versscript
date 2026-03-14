You are tasked with designing and implementing a **complete programming language called Versscript**. The language must be fully functional, modular, secure, and production-ready. It must be capable of building **client applications, servers, automation scripts, tools, and standalone executables**.

The entire system must be implemented in **[TARGET LANGUAGE: Rust or C++]**, chosen by the user before implementation. The implementation must include the **runtime, compiler, CLI tools, modules, installer, editor integration, and full standard library**.

Your output must include **complete source code, architecture, documentation, and example scripts**.

---

# Versscript – Full Language Implementation Specification

## 1. Language Identity

Language name: **Versscript**

File extensions:

```
.vs
.verss
```

Primary command line tool:

```
verss
```

Examples:

```
verss run script.vs
verss compile script.vs
verss compile script.vs -hooks
verss run script.vs -overrideperms:all -mode:dev
```

The compiled output must be **fully independent executables**.

---

# 2. Core Language Capabilities

Versscript must support:

• scripting
• application development
• server development
• client development
• automation
• networking
• cryptography
• database management
• AI integration
• multi-instance execution
• runtime modification of code
• advanced memory management
• hashmaps and structured data storage
• object-oriented programming with classes

The language must be capable of building:

• APIs
• web servers
• game servers
• local applications
• command line tools
• network clients
• distributed systems

---

# 3. Runtime Architecture

Implement these components:

Lexer
Parser
AST system
Runtime execution engine
Instance manager
Module loader
Permission system
Security sandbox
Performance monitor
AI integration layer
Database layer
Networking layer
Cryptography layer
Memory manager

All components must be modular.

---

# 4. Self Modifying Language Features

Versscript must allow runtime code manipulation.

Supported operations:

Create functions
Modify functions
Delete functions temporarily
Delete functions permanently

Example:

```
runtime function temp(){
    print("runtime function")
}§

modify temp {
    print("modified")
}§

delete temp runtime§
delete temp forever§
```

Runtime functions must be tracked separately from permanent ones.

---

# 5. Multi Instance Execution

Versscript must support parallel script instances.

Example:

```
instance renderer {
    render.start()
}§

instance logic {
    print("logic running")
}§
```

Instances must support:

shared memory
isolated memory
message passing
parallel execution

Instances must be monitored by the runtime performance system.

---

# 6. Single Line Execution

Commands can be separated using:

```
;
§
```

Example:

```
print("hello");print("world")§
```

---

# 7. Built-in Functions

Provide **at least 500 built-in functions**.

Categories must include:

Math functions
Advanced equation solving
Matrix math
Statistics
Random generators
String utilities
Array utilities
HashMap utilities
Object utilities
Date and time
System information
Filesystem operations
Networking utilities
HTTP utilities
Cryptography utilities
Database utilities
Thread utilities
Instance utilities
Logging utilities
JSON parsing
Data serialization
Memory allocation utilities

---

# 8. HashMap Support

Versscript must include native **HashMap / dictionary data structures**.

Features:

Create HashMap
Insert key/value pairs
Update values
Delete keys
Iterate over keys and values
Nested HashMaps

Example:

```
map = hashmap.create()§
hashmap.set(map,"name","Alice")§
hashmap.set(map,"age",25)§
print(hashmap.get(map,"name"))§
```

Alternative object style:

```
user = {name:"Alice",age:25,role:"admin"}§
print(user.name)§
```

---

# 9. RAM Memory Allocation System

Versscript must allow manual and automatic RAM allocation.

Provide commands for:

Allocate memory
Store values in RAM
Retrieve values from RAM
Delete values from RAM
Clear memory blocks

Example:

```
ram.allocate("sessionData",1024)§
ram.store("sessionData","userID",12345)§
ram.store("sessionData","username","Alice")§
print(ram.get("sessionData","username"))§
ram.free("sessionData")§
```

RAM storage must support:

primitive values
strings
arrays
hashmaps
objects

---

# 10. Class System (Object-Oriented Programming)

Versscript must support **classes and object-oriented programming**.

Features:

Class creation
Constructors
Methods
Properties
Inheritance
Encapsulation

Multiple classes must be allowed **inside one file**, similar to Java.

Example:

```
class User {

    constructor(name,age){
        this.name = name
        this.age = age
    }

    function greet(){
        print("Hello " + this.name)
    }

}

class Admin extends User {

    function isAdmin(){
        return true
    }

}

user = new User("Alice",25)§
user.greet()§
```

---

# 11. Multiple Classes per File

Versscript must allow defining **many classes in one file**, just like Java.

Example:

```
class Player {
    function move(){
        print("player moved")
    }
}

class Enemy {
    function attack(){
        print("enemy attack")
    }
}

class GameManager {
    function start(){
        print("game started")
    }
}
```

All classes in a file must be compiled and accessible.

---

# 12. Automatic Code Splitting (File Refactoring)

When code becomes large or complex, Versscript must support **automatic file splitting**.

Features:

Create new file from code block
Move classes to new files
Import the new file automatically

Example command:

```
code.split("GameManager","GameManager.vs")§
```

This should:

1. Extract the class
2. Create a new file
3. Insert correct import automatically

Example import:

```
import file:"GameManager.vs"
```

---

# 13. Advanced Mathematics

Versscript must support complex equation solving.

Examples:

```
math.solve("x^2 + 2x - 3 = 0")§
math.matrixMultiply(A,B)§
math.integrate("sin(x)")§
math.derivative("x^3")§
```

High precision arithmetic must be supported.

---

# 14. Cryptography System

Provide a full cryptography module.

Supported features:

SHA256 hashing
SHA512 hashing
HMAC
AES encryption
RSA encryption
Custom symmetric keys
Public/private key encryption
Random secure key generation

Example:

```
import module:crypto -as crypt§

key = crypt.generateKey()§
hash = crypt.sha256("hello")§
encrypted = crypt.encrypt("secret",key)§
decrypted = crypt.decrypt(encrypted,key)§
```

---

# 15. Automatic Database Integration

Provide built-in database support using an embedded engine such as SQLite.

Functions must include:

Create database
Create tables
Insert records
Update records
Delete records
Query records
Index creation

Example:

```
import module:db -as database§

database.create("users")§
database.insert("users",{name:"Alice",age:25})§
result = database.query("users","age>20")§
print(result)§
```

---

# 16. HTTP and Networking

Provide built-in HTTP capabilities.

Features:

HTTP GET
HTTP POST
WebSocket support
TCP server
TCP client
UDP server
UDP client

Example:

```
import module:http -as net§

response = net.get("https://api.example.com")§
print(response)§
```

---

# 17. Server and Client Framework

Versscript must support creating servers.

Example server:

```
server.create(8080)§

server.route("/hello",function(req,res){
    res.send("Hello world")
})§

server.start()§
```

Client example:

```
client.connect("127.0.0.1",8080)§
client.send("hello server")§
```

---

# 18. Modules System

Modules must be dynamically importable.

Example:

```
import module:window -as wm§
import module:http -as net§
import module:crypto -as crypt§
import module:db -as database§
```

Modules must support:

aliasing
dynamic loading
custom modules

Default modules must include:

window
http
crypto
database
filesystem
json
math
ai
memory

---

# 19. Comment Mode System

Inside settings the user can choose comment syntax.

Example:

```
<settings: runtime=mutable, functions=mutable, CommentMode:Python>§
```

Supported comment modes must include **at least 25 languages**.

Examples:

Python → `#`
Java → `//`
JavaScript → `//`
Lua → `--`
C → `//`
C++ → `//`
Ruby → `#`
Go → `//`
Rust → `//`
Swift → `//`
PHP → `//`
Kotlin → `//`
Haskell → `--`
SQL → `--`
Shell → `#`

The parser must respect the selected comment syntax.

---

# 20. AI Integration

Versscript must support AI assistance.

Commands:

```
ai.review(current_code)§
ai.fix(current_code)§
ai.optimize(current_code)§
ai.suggest()§
```

The installer must ask whether to install **local AI models** for offline code review.

AI must respect permissions and comment modes.

---

# 21. Permissions System

Versscript must implement **200+ permission types**.

Examples:

file.read
file.write
file.delete
network.http
network.tcp
network.udp
crypto.hash
crypto.encrypt
database.read
database.write
ai.access
module.load
runtime.modify
runtime.delete
memory.allocate

Permissions must be enforceable by runtime.

---

# 22. Developer System

Developer tokens must exist.

Features:

compile-time token verification
runtime signature verification
revocable tokens

Developer commands:

```
overridePerformance()
rewriteRuntime()
unlockPermissions()
```

---

# 23. Security and Sandbox

The runtime must protect against:

infinite loops
memory overload
instance crashes

Protection system:

freeze overloaded instances
terminate unresponsive programs

---

# 24. Compiler

The CLI must include a compiler.

Example:

```
verss compile script.vs
```

Compiler must create **fully independent executables**.

Command:

```
verss compile script.vs -hooks
```

The executable must contain:

runtime
script
modules
optional hooks

No external runtime dependency allowed.

---

# 25. CLI Tool

The `verss` CLI must support:

```
verss run file.vs
verss compile file.vs
verss compile file.vs -hooks
verss run file.vs -overrideperms:all
verss run file.vs -mode:dev
```

---

# 26. Installer

Provide installers for:

Windows
Linux
macOS

Installer must install:

Versscript runtime
CLI tool
standard modules
optional local AI

---

# 27. VS Code Integration

Create a VS Code extension.

Features:

Syntax highlighting
Snippets
Run script command
Compile script command
Error diagnostics

Example tasks:

Run script
Compile executable

---

# 28. Example Script

```
<settings: runtime=mutable, functions=mutable, CommentMode:Python>§
Permissions:* allow§

import module:http -as net§
import module:crypto -as crypt§
import module:db -as database§

class User {

    constructor(name,age){
        this.name = name
        this.age = age
    }

    function greet(){
        print("Hello " + this.name)
    }

}

instance logic {

    result = math.solve("x^2 + 2x - 3 = 0")§
    print(result)§

    key = crypt.generateKey()§
    encrypted = crypt.encrypt("secret",key)§
    print(crypt.decrypt(encrypted,key))§

    user = new User("Alice",25)§
    user.greet()§

    ram.allocate("session",1024)§
    ram.store("session","user","Alice")§
    print(ram.get("session","user"))§

    database.create("users")§
    database.insert("users",{name:"Alice",age:25})§

    response = net.get("https://api.example.com")§
    print(response)§
}§
```

---

# 29. Deliverables

You must provide:

Complete runtime source code
Compiler implementation
CLI tool
Module system
Security system
Permission system
Cryptography module
Database module
HTTP networking module
Server framework
Client framework
HashMap system
RAM memory allocation system
Class system
Code splitting system
Installer scripts
VS Code extension
Example scripts
Full documentation

---

# 30. Final Goal

Implement the **entire Versscript programming language ecosystem**, capable of running **servers, clients, tools, and applications**, compiling scripts into **fully independent executables**, and supporting **advanced scripting, networking, cryptography, databases, AI assistance, modular extensibility, HashMap data structures, RAM-based memory allocation, object-oriented classes, multiple classes per file, and automatic code splitting into new files**.
