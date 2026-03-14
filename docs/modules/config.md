# config Module

Configuration file management (INI-style). Also aliased as `cfg` and `ini`.

```versscript
import config
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `config.set(key, value)` | `null` | Set a config value |
| `config.get(key, default?)` | `any` | Get a config value |
| `config.load(path)` | `bool` | Load config from file |
| `config.save(path)` | `bool` | Save config to file |
| `config.has(key)` | `bool` | Check if key exists |
| `config.keys()` | `array` | List all config keys |

## Examples

```versscript
import config

config.load("app.ini")
config.set("database.host", "localhost")
config.set("database.port", "5432")

println(config.get("database.host"))
println(config.has("database.port"))  § true
println(config.keys())

config.save("app.ini")
```

## See Also

- [settings](settings.md) — Application settings management
- [env](env.md) — Environment variables
