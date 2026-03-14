# path Module

File path manipulation utilities. Works cross-platform.

```versscript
import path
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `path.join(...parts)` | `string` | Join path segments with OS separator |
| `path.dirname(path)` | `string` | Directory name of path |
| `path.basename(path)` | `string` | File name with extension |
| `path.ext(path)` | `string` | File extension (e.g. `".txt"`) |
| `path.stem(path)` | `string` | File name without extension |
| `path.resolve(path)` | `string` | Convert to absolute path |
| `path.normalize(path)` | `string` | Normalize path (resolve `.` and `..`) |
| `path.isAbsolute(path)` | `bool` | Check if path is absolute |
| `path.relative(path, base)` | `string` | Make path relative to base |

## Examples

### Building paths
```versscript
import path

var configFile = path.join("config", "settings", "app.json")
println(configFile) § config\settings\app.json

println(path.dirname(configFile))  § config\settings
println(path.basename(configFile)) § app.json
println(path.ext(configFile))      § .json
println(path.stem(configFile))     § app
```

### Resolving paths
```versscript
import path

var abs = path.resolve("./scripts/main.vs")
println(abs)
println(path.isAbsolute(abs))      § true
println(path.isAbsolute("./test")) § false
```

## See Also

- [file](file.md) — File I/O operations
- [os](os.md) — OS information
