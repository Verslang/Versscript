# string Module

String manipulation utilities. Also aliased as `str` and `text`.

```versscript
import string
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `string.capitalize(str)` | `string` | Capitalize first letter |
| `string.camelCase(str)` | `string` | Convert to camelCase |
| `string.snakeCase(str)` | `string` | Convert to snake_case |
| `string.kebabCase(str)` | `string` | Convert to kebab-case |
| `string.pad(str, len, char?)` | `string` | Pad end to length |
| `string.padStart(str, len, char?)` | `string` | Pad start to length |
| `string.repeat(str, n)` | `string` | Repeat string `n` times |
| `string.reverse(str)` | `string` | Reverse string |
| `string.truncate(str, max, suffix?)` | `string` | Truncate with suffix (default `"..."`) |
| `string.count(str, sub)` | `int` | Count occurrences of substring |
| `string.words(str)` | `array` | Split into array of words |
| `string.lines(str)` | `array` | Split into array of lines |
| `string.isNumeric(str)` | `bool` | Check if string is numeric |
| `string.isAlpha(str)` | `bool` | Check if all alphabetic |
| `string.isAlphaNum(str)` | `bool` | Check if all alphanumeric |
| `string.template(tmpl, data)` | `string` | Replace `{{key}}` placeholders with values |

## Examples

### Case conversion
```versscript
import string

println(string.camelCase("hello world"))    § helloWorld
println(string.snakeCase("HelloWorld"))     § hello_world
println(string.kebabCase("HelloWorld"))     § hello-world
println(string.capitalize("versscript"))    § Versscript
```

### String utilities
```versscript
import string

println(string.repeat("*", 10))            § **********
println(string.reverse("hello"))            § olleh
println(string.truncate("Hello World!", 8)) § Hello...
println(string.padStart("42", 5, "0"))      § 00042
```

### Validation
```versscript
import string

println(string.isNumeric("123.45"))  § true
println(string.isAlpha("hello"))     § true
println(string.isAlphaNum("abc123")) § true
```

### Template strings
```versscript
import string

var result = string.template("Hello, {{name}}! You have {{count}} messages.", {
    name: "Alice",
    count: "5"
})
println(result)
§ Hello, Alice! You have 5 messages.
```

## See Also

- [regex](regex.md) — Regular expression operations
