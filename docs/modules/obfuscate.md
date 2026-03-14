# obfuscate Module

Code obfuscation for Versscript source files. Rename variables, encode strings, and inject dead code.

```versscript
import obfuscate
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `obfuscate.code(source, options?)` | `string` | Obfuscate source code string |
| `obfuscate.file(input, output?, options?)` | `bool` | Obfuscate a `.vs` file; write to output or overwrite |
| `obfuscate.string(str)` | `string` | Encode a string to hex escape format |
| `obfuscate.decode(hexStr)` | `string` | Decode a hex-encoded string |

## Options Object

| Key | Type | Default | Description |
|-----|------|---------|-------------|
| `renameVars` | `bool` | `true` | Rename variables to random names |
| `encodeStrings` | `bool` | `true` | Convert strings to hex escapes |
| `deadCode` | `bool` | `false` | Inject dead code blocks |
| `deadCodeCount` | `int` | `5` | Number of dead code blocks to inject |
| `seed` | `int` | random | Random seed for reproducible output |

## Examples

### Obfuscate a source string
```versscript
import obfuscate

var source = "var name = \"hello\"\nprintln(name)"
var obfuscated = obfuscate.code(source)
println(obfuscated)
```

### Obfuscate a file
```versscript
import obfuscate

§ Obfuscate and write to new file
obfuscate.file("src/app.vs", "dist/app.vs")

§ Obfuscate with options
obfuscate.file("src/app.vs", "dist/app.vs", {
    renameVars: true,
    encodeStrings: true,
    deadCode: true,
    deadCodeCount: 10
})
```

### String encoding
```versscript
import obfuscate

var encoded = obfuscate.string("secret")
println(encoded)  § hex-encoded form

var decoded = obfuscate.decode(encoded)
println(decoded)  § secret
```

### Reproducible obfuscation
```versscript
import obfuscate

§ Same seed = same output every time
var result = obfuscate.code(source, { seed: 42 })
```

## See Also

- [file](file.md) — Read source files to obfuscate
- [code](code.md) — Code analysis module
