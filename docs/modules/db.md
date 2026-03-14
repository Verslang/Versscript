# db Module

In-memory key-value database with optional file persistence. Supports JSON, CSV, and plain-text storage modes. Also aliased as `database`.

```versscript
import db
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `db.create(name, options?)` | `bool` | Create a named database. Options: `{file, mode}` |
| `db.set(name, key, value)` | `bool` | Store a value |
| `db.set(key, value)` | `bool` | Store in default database |
| `db.get(name, key)` | `any` | Retrieve a value |
| `db.get(key)` | `any` | Retrieve from default database |
| `db.has(name, key)` | `bool` | Check if key exists |
| `db.delete(name, key)` | `bool` | Delete a key |
| `db.insert(name, object)` | `int` | Insert with auto-incremented ID |
| `db.keys(name?)` | `array` | List all keys |
| `db.values(name?)` | `array` | List all values |
| `db.size(name?)` | `int` | Number of entries |
| `db.clear(name?)` | `bool` | Remove all data |
| `db.drop(name?)` | `bool` | Delete database and file |
| `db.list()` | `array` | List all database names |
| `db.save(name, path, mode?)` | `bool` | Save to file. Modes: `"json"`, `"csv"`, `"plain"` |
| `db.load(name, path)` | `bool` | Load from file |
| `db.setMode(name, mode)` | `bool` | Set write mode |
| `db.setFile(name, path)` | `bool` | Link database to file for auto-save |

## Examples

### Simple key-value storage
```versscript
import db

db.set("username", "alice")
db.set("score", "100")

println("User: " + db.get("username"))
println("Score: " + db.get("score"))
println("Keys: " + db.keys())
```

### File-backed database
```versscript
import db

db.create("users", { file: "users.json", mode: "json" })

db.set("users", "user:1", "Alice")
db.set("users", "user:2", "Bob")

§ Data auto-saves to users.json on every write

println("Total users: " + db.size("users"))
```

### Using insert with auto-ID
```versscript
import db

db.create("logs")
var id1 = db.insert("logs", "Server started")
var id2 = db.insert("logs", "Client connected")
println("Log entry ID: " + id1)
```

## See Also

- [json](json.md) — JSON parsing and serialization
- [file](file.md) — Direct file operations
