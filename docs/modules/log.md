# log Module

Structured logging with levels and file output. Also aliased as `logger`.

```versscript
import log
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `log.info(msg)` | `null` | Log info-level message |
| `log.warn(msg)` | `null` | Log warning-level message |
| `log.error(msg)` | `null` | Log error-level message |
| `log.debug(msg)` | `null` | Log debug-level message |
| `log.trace(msg)` | `null` | Log trace-level message |
| `log.toFile(path, msg)` | `null` | Append log message to file |

## Examples

```versscript
import log

log.info("Application started")
log.warn("Disk space low")
log.error("Connection failed")
log.debug("Variable x = 42")
log.toFile("app.log", "Server started on port 8080")
```
