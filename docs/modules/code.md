# code Module

Source code analysis and generation utilities.

```versscript
import code
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `code.split(source)` | `array` | Split source code into logical sections/blocks |
| `code.generate(type, name, params?)` | `string` | Generate boilerplate code |
| `code.refactor(source, rules)` | `string` | Apply refactoring rules to source |

## Examples

### Splitting code
```versscript
import code

var source = file.read("app.vs")
var blocks = code.split(source)
for each block in blocks {
    println("---")
    println(block)
}
```

### Generating boilerplate
```versscript
import code

var fn = code.generate("function", "greet", ["name", "age"])
println(fn)
§ func greet(name, age) {
§     ...
§ }
```

## See Also

- [obfuscate](obfuscate.md) — Code obfuscation
- [file](file.md) — Read/write source files
