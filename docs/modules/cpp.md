# cpp Module

Compile, load, and call C++ code at runtime. Also generates C++ boilerplate.

> **Permission:** `cpp.load` needs `Permissions { allow cpp }`; `cpp.compile` and `cpp.codeblock` run a compiler and need `allow process.exec`.

```versscript
import cpp
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `cpp.compile(source, output)` | `bool` | Compile C++ source file to DLL/shared library |
| `cpp.load(path)` | `object` | Load a compiled DLL |
| `cpp.call(lib, funcName, args?)` | `any` | Call a function from loaded library |
| `cpp.unload(lib)` | `null` | Unload a library |
| `cpp.hasFunction(lib, name)` | `bool` | Check if library exports a function |
| `cpp.generate(type, name)` | `string` | Generate C++ code (class, function, etc.) |
| `cpp.boilerplate(name)` | `string` | Generate a full C++ project boilerplate |
| `cpp.codeblock(code)` | `string` | Wrap C++ code for display |

## Examples

### Compile and use a C++ library
```versscript
import cpp

§ Compile a C++ source file
cpp.compile("math_lib.cpp", "math_lib.dll")

§ Load and call functions
var lib = cpp.load("math_lib.dll")
if (cpp.hasFunction(lib, "add")) {
    var result = cpp.call(lib, "add", [10, 20])
    println("Result: " + result)
}
cpp.unload(lib)
```

### Generate C++ code
```versscript
import cpp

var code = cpp.generate("class", "Player")
println(code)

var boilerplate = cpp.boilerplate("MyProject")
file.write("project.cpp", boilerplate)
```

## See Also

- [code](code.md) — Code analysis and generation
- [file](file.md) — File I/O operations
