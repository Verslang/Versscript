# Strings

Strings are written in double quotes. `\n`, `\t`, `\"` and `\\` are escapes.

```versscript
var s = "Hello, Versscript"
println(length(s))
println(toUpper(s) + " / " + toLower(s))
println(substring(s, 7, 17))
println(indexOf(s, "Vers") + " " + contains(s, "script"))
println(replace(s, "Hello", "Bye"))
println(split("a,b,c", ","))
println(join(["x", "y", "z"], "-"))
println(trim("   padded   ") + "|")
println(startsWith(s, "Hell") + " " + endsWith(s, "pt"))
println(charAt(s, 0) + ord("A") + chr(66))
```

```text
17
HELLO, VERSSCRIPT / hello, versscript
Versscript
7 true
Bye, Versscript
["a", "b", "c"]
x-y-z
padded|
true true
H65B
```

- `substring(s, start, end)` takes characters from `start` up to, but not including, `end`.
- `indexOf(s, part, from)` searches from position `from` (default 0) and returns -1 when not found.
- `split(s, "")` splits into single characters.
- Most functions also work as methods: `s.upper()`, `s.split(",")`, `s.trim()`, `s.replace(a, b)`.

## Interpolation

`${name}` inside a string is replaced by the variable's value. Dotted paths work, and unknown names are left as they are:

```versscript
var user = {name: "Ada"}
var n = 3
println("${user.name} has ${n} messages, ${missing} stays")
```

```text
Ada has 3 messages, ${missing} stays
```

## Building strings

`+` joins strings and converts numbers and other values automatically. For many pieces, collect them in an array and `join` once:

```versscript
var parts = []
for (var i = 1; i <= 5; i++) { push(parts, "#" + i) }
println(join(parts, " "))
```

```text
#1 #2 #3 #4 #5
```

## Formatting

The `format` module formats numbers and fills `%` placeholders:

```versscript
println(format.sprintf("%s has %d items", "cart", 3))
println(format.bytes(1536))
```

```text
cart has 3 items
1.50 KB
```

## Regular expressions

Patterns use ECMAScript syntax. `match(text, pattern)` and `Regex.test(text, pattern)` are true only when the **whole** text matches; `findAll` returns every match inside the text:

```versscript
println(match("order-1234", "[0-9]+"))
println(match("1234", "[0-9]+"))
println(findAll("a1b22c333", "[0-9]+"))
println(Regex.replace("a1b2", "[0-9]", "#"))
```

```text
false
true
["1", "22", "333"]
a#b#
```

To test whether a pattern occurs somewhere, use `length(findAll(text, pattern)) > 0` or wrap it: `match(text, ".*[0-9]+.*")`.
