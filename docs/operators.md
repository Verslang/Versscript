# Operators

## Arithmetic

| Operator | Meaning | Example |
|---|---|---|
| `+` | add, or join when one side is a string | `3 + 4` is `7`, `"a" + 1` is `"a1"` |
| `-  *` | subtract, multiply | |
| `/` | divide (integer when exact, else float) | `9 / 3` is `3`, `7 / 2` is `3.5` |
| `%` | remainder | `7 % 3` is `1` |
| `**` | power | `2 ** 8` is `256` |

## Comparison

`== != < > <= >=` compare numbers numerically and strings alphabetically. `==` compares arrays and objects by content.

## Logic

`&&` / `and`, `||` / `or`, `!` / `not`. `&&` and `||` stop early:

```versscript
var calls = 0
func touch(v) { calls++; return v }
if (touch(false) and touch(true)) { println("no") }
if (touch(true) or touch(true)) { println("calls: " + calls) }
println(not false)
```

```text
calls: 2
true
```

## Assignment

`=` plus `+= -= *= /= %=`, and `++` / `--`. They work on variables, object properties and array elements:

```versscript
var p = {x: 1}
var a = [10, 20]
p.x += 5
a[1] *= 3
a[0]++
println(p.x + " " + a[0] + " " + a[1])
```

```text
6 11 60
```

## Conditional and null-coalescing

```versscript
var n = 7
println(n % 2 == 0 ? "even" : "odd")
var missing = null
println(missing ?? "default")
```

```text
odd
default
```

## Spread

`...` expands an array inside an array literal or a call:

```versscript
var a = [1, 2]
var b = [...a, 3, ...a]
println(b)
```

```text
[1, 2, 3, 1, 2]
```
