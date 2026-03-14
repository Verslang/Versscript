# crypto Module

Cryptographic functions for hashing, random data, and UUID generation.

```versscript
import crypto
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `crypto.sha256(data)` | `string` | SHA-256 hash of input string |
| `crypto.md5(data)` | `string` | MD5 hash of input string |
| `crypto.hash(algo, data)` | `string` | Hash with specified algorithm |
| `crypto.uuid()` | `string` | Generate a random UUID v4 |
| `crypto.randomBytes(n)` | `string` | Generate `n` random bytes as hex |

## Examples

### Hashing a password
```versscript
import crypto

var password = "mySecret123"
var salt = crypto.randomBytes(16)
var hash = crypto.sha256(password + salt)
println("Hash: " + hash)
println("Salt: " + salt)
```

### Generating unique identifiers
```versscript
import crypto

var userId = crypto.uuid()
var sessionToken = crypto.randomBytes(32)
println("User ID: " + userId)
println("Session: " + sessionToken)
```

### Using different hash algorithms
```versscript
import crypto

var data = "Hello, World!"
println("SHA-256: " + crypto.sha256(data))
println("MD5: " + crypto.md5(data))
println("Generic: " + crypto.hash("sha256", data))
```
