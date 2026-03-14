# regex Module

Regular expression operations for pattern matching, searching, replacing, and splitting text. Also aliased as `re`.

```versscript
import regex
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `regex.match(str, pattern)` | `bool` | Check if pattern is found anywhere in string |
| `regex.find(str, pattern)` | `array` | Find all matches, returns array of strings |
| `regex.replace(str, pattern, replacement)` | `string` | Replace all matches with replacement |
| `regex.split(str, pattern)` | `array` | Split string by pattern |
| `regex.test(str, pattern)` | `bool` | Test if entire string matches pattern |

## Examples

### Pattern matching
```versscript
import regex

println(regex.match("hello 123 world", "\\d+"))  § true
println(regex.test("abc123", "^[a-z]+\\d+$"))     § true
println(regex.test("abc!23", "^[a-z]+\\d+$"))     § false
```

### Finding all matches
```versscript
import regex

var emails = regex.find(
    "Contact alice@example.com or bob@test.org",
    "[\\w.]+@[\\w.]+"
)
for each email in emails {
    println(email)
}
```

### Search and replace
```versscript
import regex

var result = regex.replace("Hello World 123", "\\d+", "###")
println(result) § Hello World ###
```

### Splitting text
```versscript
import regex

var parts = regex.split("one,,two,,,three", ",+")
for each part in parts {
    println(part)
}
§ one
§ two
§ three
```

## See Also

- [string](string.md) — String manipulation utilities
