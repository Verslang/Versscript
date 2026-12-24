# Functions and lambdas

```versscript
func add(a, b) {
    return a + b
}
println(add(2, 40))
```

```text
42
```

`function` works as a synonym for `func`. A function without `return` returns `null`.

## Default and rest parameters

Defaults are evaluated when the call leaves the parameter out; `...rest` collects the remaining arguments into an array:

```versscript
func greet(name, greeting = "Hello") {
    return greeting + ", " + name
}
func total(first, ...more) {
    var t = first
    foreach (m in more) { t += m }
    return t
}
println(greet("Ada"))
println(greet("Ada", "Hi"))
println(total(1, 2, 3, 4))
```

```text
Hello, Ada
Hi, Ada
10
```

## Lambdas

Arrow functions and anonymous `func` expressions are values:

```versscript
var double = (x) => x * 2
var square = func(x) { return x * x }
println(double(21) + " " + square(9))
println(map([1, 2, 3], (x) => x * 10))
println(filter([1, 2, 3, 4, 5, 6], (x) => x % 3 == 0))
println(reduce([1, 2, 3, 4], (acc, x) => acc + x, 0))
```

```text
42 81
[10, 20, 30]
[3, 6]
10
```

## Closures

A function keeps access to the variables around it, even after the outer function returned:

```versscript
func counter() {
    var n = 0
    return () => { n++; return n }
}
var next = counter()
next()
next()
println(next())
```

```text
3
```

## Recursion

```versscript
func fib(n) {
    if (n < 2) { return n }
    return fib(n - 1) + fib(n - 2)
}
println(fib(20))
```

```text
6765
```

Recursion deeper than `maxCallDepth` (10000 by default) stops with an error instead of crashing the interpreter. See [Settings](script-settings.md).

## Functions as arguments

```versscript
func applyTwice(f, v) { return f(f(v)) }
println(applyTwice((x) => x + 3, 10))
```

```text
16
```
