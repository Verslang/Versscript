# Variables and types

## Declaring variables

```versscript
var name = "Ada"        // can change
let count = 1           // same as var
const LIMIT = 3         // cannot be reassigned
count = count + LIMIT
println(name + " " + count)
```

```text
Ada 4
```

Assigning to a `const` is an error. With `strictMode=true` (or `--strict`), assigning to a name that was never declared is an error too, which catches typos:

```versscript
<settings: commentMode=javascript, strictMode=true>
var total = 1
totl = 2
```

```text error
totl
```

## Types

Values carry their type; variables do not.

| Type | Examples | `typeof(v)` |
|---|---|---|
| integer | `42`, `-7` | `"integer"` |
| float | `3.14`, `1.0` | `"float"` |
| string | `"hello"` | `"string"` |
| boolean | `true`, `false` | `"boolean"` |
| null | `null` | `"null"` |
| array | `[1, "two", 3.0]` | `"array"` |
| object | `{name: "x", n: 2}` | `"object"` |
| function | `func(x) { return x }`, `(x) => x` | `"function"` |
| class instance | `new Point(1, 2)` | the class name |

`typeOf(v)` works like JavaScript's `typeof` and reports both integers and floats as `"number"`:

```versscript
println(typeof(42) + " " + typeof(4.2) + " " + typeOf(42) + " " + typeof([1]) + " " + typeof(null))
```

```text
integer float number array null
```

## Numbers

Integers are 64-bit. Division of two integers gives an integer when it is exact and a float otherwise:

```versscript
println(6 / 3)
println(10 / 4)
println(7 % 3)
println(2 ** 10)
```

```text
2
2.5
1
1024
```

Floats are printed with up to 6 significant digits (`10 / 3` prints `3.33333`); the full value is kept internally.

## Converting

```versscript
println(toInt("42") + 1)
println(toFloat("2.5") * 2)
println(toString(3) + "!")
println(toBool(0))
println(parseInt("12px"))
```

```text
43
5
3!
false
12
```

`+` with a string on either side joins as text: `"n=" + 5` is `"n=5"`.

## Truthiness

In conditions, `false`, `null`, `0`, `0.0` and `""` count as false; everything else is true.

## Scope

Variables declared inside `{ }` are local to that block. Functions see the variables of the place where they were defined (closures, see [Functions](functions.md)).
