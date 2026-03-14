# env Module

Environment variable management with `.env` file support. Available globally — no import needed.

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `env.load(path?)` | `int` | Load `.env` file. Auto-detects from script directory or CWD. Returns number of variables loaded |
| `env.get(key, default?)` | `string` | Get environment variable value. Returns `default` or `null` if not found |
| `env.set(key, value)` | `bool` | Set environment variable for current process |
| `env.has(key)` | `bool` | Check if environment variable exists |

## .env File Format

```
# Comments start with #
DATABASE_URL=postgres://localhost:5432/mydb
API_KEY="my-secret-key"
DEBUG=true
PORT=3000
```

- Lines starting with `#` are comments
- Values can be optionally quoted with `"` or `'`
- Whitespace around keys is trimmed

## Examples

### Loading from .env file
```versscript
§ Load .env from script directory (auto-detected)
env.load()

var token = env.get("API_TOKEN")
var port = env.get("PORT", "8080")
println("Token: " + token)
println("Port: " + port)
```

### Manual environment variables
```versscript
env.set("MY_APP_MODE", "production")

if (env.has("MY_APP_MODE")) {
    println("Mode: " + env.get("MY_APP_MODE"))
}
```

### Loading a specific .env file
```versscript
env.load("config/.env.production")
var dbUrl = env.get("DATABASE_URL")
println("DB: " + dbUrl)
```

## See Also

- [os](os.md) — OS-level environment access via `os.env()`
- [config](config.md) — Configuration file management
