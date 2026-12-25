# os Module

Operating system information and shell execution. Also aliased as `system`.

> **Permission:** `os.exec` needs `Permissions { allow process.exec }`.

```versscript
import os
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `os.platform()` | `string` | OS name: `"windows"`, `"macos"`, or `"linux"` |
| `os.arch()` | `string` | CPU architecture: `"x64"`, `"arm64"`, or `"x86"` |
| `os.env(key)` | `string` | Get environment variable |
| `os.setEnv(key, value)` | `bool` | Set environment variable |
| `os.cwd()` | `string` | Current working directory |
| `os.home()` | `string` | User home directory |
| `os.temp()` | `string` | Temp directory path |
| `os.exec(command)` | `string` | Execute shell command, return output |
| `os.exit(code?)` | — | Exit process with code (default 0) |
| `os.sleep(ms)` | `null` | Sleep for milliseconds |
| `os.cpus()` | `int` | Number of CPU cores |
| `os.pid()` | `int` | Current process ID |
| `os.uptime()` | `int` | System uptime in seconds |

## Examples

### System information
```versscript
import os

println("Platform: " + os.platform())
println("Arch: " + os.arch())
println("CPUs: " + os.cpus())
println("Home: " + os.home())
println("PID: " + os.pid())
```

### Running shell commands
```versscript
import os

var output = os.exec("dir")
println(output)
```

### Environment variables
```versscript
import os

os.setEnv("MY_VAR", "hello")
println(os.env("MY_VAR"))  § hello
println(os.env("PATH"))
```

### Timed operations
```versscript
import os

println("Working...")
os.sleep(2000)
println("Done! (waited 2 seconds)")
```

## See Also

- [process](process.md) — Process management
- [env](env.md) — Environment variable management with .env files
- [path](path.md) — Path manipulation
