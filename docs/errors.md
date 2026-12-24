# Errors

## throw, try, catch, finally

```versscript
func divide(a, b) {
    if (b == 0) { throw "division by zero" }
    return a / b
}

try {
    println(divide(10, 2))
    println(divide(1, 0))
    println("not reached")
} catch (e) {
    println("caught: " + e)
} finally {
    println("finally always runs")
}
```

```text
5
caught: division by zero
finally always runs
```

Any value can be thrown: a string, a number, an object. Errors raised by the runtime itself (an undefined variable, a missing permission, calling something that is not a function) can be caught the same way:

```versscript
try {
    var x = undefinedThing + 1
} catch (e) {
    println("runtime error caught")
}
```

```text
runtime error caught
```

`finally` also runs when the `try` block returns from a function:

```versscript
func work() {
    try {
        return "result"
    } finally {
        println("cleanup")
    }
}
println(work())
```

```text
cleanup
result
```

## Uncaught errors

An error that nobody catches stops the script with exit code 1 and shows where it happened:

```versscript
var config = {port: 80}
println(config.port.toUpperCase())
```

```text error
toUpperCase
```

With `--debug`, the message also includes the call stack (`at NAME (called from file:line)` for every active function). See [Debugging](debugging.md).

## Assertions

`assert(condition, message)` throws when the condition is false; `assertEqual(actual, expected)` and `assertThrows(f)` are made for tests. See [Testing](testing.md).
