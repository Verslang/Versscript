# file Module

Comprehensive file I/O module for reading, writing, searching, and manipulating files and directories. Available globally — no import needed. Requires `file.read` or `file.write` permissions for most operations.

## Functions

### Reading

| Function | Returns | Description |
|----------|---------|-------------|
| `file.read(path)` | `string` | Read entire file as string |
| `file.lines(path)` | `array` | Read file as array of lines |
| `file.getLine(path, n)` | `string` | Get line `n` (1-based) |
| `file.readLine(path, n)` | `string` | Alias for `getLine` |
| `file.getRange(path, start, end)` | `array` | Get lines from `start` to `end` |
| `file.head(path, n?)` | `array` | First `n` lines (default 10) |
| `file.tail(path, n?)` | `array` | Last `n` lines (default 10) |
| `file.count(path)` | `int` | Count number of lines |
| `file.exists(path)` | `bool` | Check if file exists |
| `file.size(path)` | `int` | File size in bytes |
| `file.self()` | `string` | Path of the running script |

### Writing

| Function | Returns | Description |
|----------|---------|-------------|
| `file.create(path, content?)` | `bool` | Create a file, optionally with content |
| `file.write(path, content)` | `bool` | Write string to file (overwrites) |
| `file.append(path, content)` | `bool` | Append text to file |
| `file.copy(src, dst)` | `bool` | Copy file |
| `file.move(src, dst)` | `bool` | Move or rename file |
| `file.remove(path)` | `bool` | Delete a file |
| `file.delete(path)` | `bool` | Alias for `remove` |

### Line-level editing

| Function | Returns | Description |
|----------|---------|-------------|
| `file.setLine(path, n, text)` | `bool` | Replace line `n` with new text |
| `file.replaceLine(path, n, text)` | `bool` | Alias for `setLine` |
| `file.deleteLine(path, n)` | `bool` | Delete line `n` |
| `file.inject(path, n, text)` | `bool` | Insert text at line `n` |
| `file.insert(path, n, text)` | `bool` | Alias for `inject` |

### Search & Replace

| Function | Returns | Description |
|----------|---------|-------------|
| `file.search(path, pattern)` | `array` | Find text, returns `[{line, text, col}]` |
| `file.replace(path, search, replace)` | `int` | Replace all occurrences, returns count |
| `file.searchReplace(path, search, replace)` | `int` | Alias for `replace` |

## Examples

### Read and write files
```versscript
file.write("hello.txt", "Hello, Versscript!")
var content = file.read("hello.txt")
println(content)
```

### Line-by-line processing
```versscript
var lines = file.lines("data.csv")
for each line in lines {
    println(line)
}
```

### Search and replace
```versscript
var matches = file.search("config.txt", "port")
for each m in matches {
    println("Line " + m.line + ": " + m.text)
}

var count = file.replace("config.txt", "port=8080", "port=3000")
println("Replaced " + count + " occurrences")
```

### Self-modifying script
```versscript
var myPath = file.self()
var myCode = file.read(myPath)
println("This script has " + file.count(myPath) + " lines")
```

## Permissions

| Permission | Required for |
|------------|--------------|
| `file.read` | `read`, `lines`, `getLine`, `getRange`, `head`, `tail`, `search` |
| `file.write` | `write`, `create`, `append`, `copy`, `move`, `setLine`, `inject`, `replace` |
| `file.delete` | `remove`, `delete` |

## See Also

- [path](path.md) — Path manipulation
- [os](os.md) — OS-level operations
