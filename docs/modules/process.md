# process Module

Process management — run commands and spawn processes.

> **Permission:** `process.run`, `process.spawn` and `process.execCapture` need `Permissions { allow process.exec }`. So does the `mediaconvert` module, which runs ffmpeg through them.

```versscript
import process
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `process.run(command)` | `int` | Execute command, return exit code |
| `process.spawn(command)` | `bool` | Start a background process |
| `process.argv()` | `array` | Script arguments |

## Examples

### Running commands
```versscript
import process

var exitCode = process.run("echo Hello")
println("Exit code: " + exitCode)
```

### Spawning background processes
```versscript
import process

process.spawn("notepad.exe")
println("Notepad launched in background")
```

## See Also

- [os](os.md) — OS info and `os.exec()` for capturing output
- [shell](shell.md) — Shell execution module
