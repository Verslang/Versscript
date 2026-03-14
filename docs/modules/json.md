# json Module

JSON parsing and serialization.

```versscript
import json
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `json.parse(str)` | `object` | Parse a JSON string into a Versscript object |
| `json.stringify(value, pretty?)` | `string` | Serialize a value to JSON. Pass `true` for formatted output |

## Examples

### Parse JSON
```versscript
import json

var data = json.parse('{"name": "Alice", "age": 30}')
println(data.name)   § Alice
println(data.age)    § 30
```

### Stringify an object
```versscript
import json

var user = { name: "Bob", score: 42, active: true }
var compact = json.stringify(user)
var pretty = json.stringify(user, true)
println(compact)
println(pretty)
```

### Working with API responses
```versscript
import http
import json

var response = http.get("https://api.github.com/zen")
var data = json.parse(response.body)
println(json.stringify(data, true))
```

## See Also

- [http](http.md) — Making HTTP requests
- [db](db.md) — Database with JSON persistence
