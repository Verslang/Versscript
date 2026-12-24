# Built-in functions

These are available in every script without an import. Each group has a short example that runs as part of the doc tests. Modules you `import` are listed in the [Module library](MODULES.md).

## Output and input

| Function | Does |
|---|---|
| `println(v)`, `print(v)` | write to standard output, with or without a newline |
| `input(prompt)` | read a line from the keyboard |
| `debug(v, ...)` | print values with type and location to standard error |
| `exit(code)`, `sys.exit(code)` | end the script with that exit code |
| `sleep(ms)` | wait |

## Types and conversion

`typeof`, `typeOf`, `toInt`, `toFloat`, `toString`, `toBool`, `parseInt`, `parseFloat`, `instanceof`. To check a type, compare `typeof(v)`.

```versscript
println(toInt("7") * 6)
println((typeof([1]) == "array") + " " + (typeof(5) == "string"))
```

```text
42
true false
```

## Math

`Math` is always there; `import math` adds the same functions directly by name.

```versscript
println(Math.max(3, 9) + " " + Math.min(3, 9))
println(Math.floor(2.7) + " " + Math.ceil(2.1) + " " + Math.round(2.5))
println(Math.sqrt(81) + " " + Math.pow(2, 8) + " " + Math.abs(-4))
println(Math.PI > 3.14)
```

```text
9 3
2 3 3
9 256 4
true
```

`Math.random()` returns a float in [0, 1); `Math.random(a, b)` an integer from `a` to `b`.

## Strings

`length`, `toUpper`, `toLower`, `trim`, `split`, `join`, `replace`, `substring`, `charAt`, `indexOf`, `contains`, `startsWith`, `endsWith`, `ord`, `chr`, `match`, `findAll`. More in the `string` namespace (`string.repeat`, `string.padLeft`, ...). See [Strings](strings.md).

```versscript
println("ab".repeat(3) + " " + string.padLeft("7", 3, "0"))
```

```text
ababab 007
```

## Arrays

`length`, `push`, `pop`, `shift`, `unshift`, `slice`, `sort`, `reverse`, `includes`, `indexOf`, `map`, `filter`, `reduce`, `find`, `findIndex`, `sum`, `unique`, `flat`, `range`, `keys`, `values`, `zip`, `chunk`, `take`, `drop`, `first`, `last`, `groupBy`, `partition`, `count`. As methods also `a.every(f)` and `a.some(f)`; `array.concat(a, b)` joins two arrays. See [Arrays, objects and maps](collections.md).

```versscript
println(range(1, 6))
println(sum([1, 2, 3, 4]))
println(find([5, 8, 12], (x) => x > 6))
println([2, 4].every((x) => x % 2 == 0) + " " + [1, 3].some((x) => x > 2))
println(array.concat([1], [2, 3]))
```

```text
[1, 2, 3, 4, 5]
10
8
true true
[1, 2, 3]
```

## JSON and time

```versscript
var s = JSON.stringify({ok: true})
println(s + " " + JSON.parse("[1,2,3]")[2])
var t0 = time.unix()
println(time.unix() >= t0)
```

```text
{"ok":true} 3
true
```

`time` is a namespace: `time.unix()` is seconds since 1970, `time.now()` milliseconds, `time.date()`, `time.format(...)`, `time.measure(f)` and more. `sleep(ms)` waits.

## Environment

| Name | Is |
|---|---|
| `ARGV` | the script's arguments (after `--`) |
| `env.get(name)`, `env.has(name)`, `env.keys()` | environment variables, including those from a `.env` file next to the project config |
| `project` | fields from `verscript_config.json` (only when one exists) |

## Testing

`test`, `assert`, `assertEqual`, `assertThrows`. See [Testing](testing.md).
