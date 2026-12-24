# Debugging

## Error messages

Every runtime error shows the kind of error, the message, the file and line, and the source line with a marker:

```text norun
ReferenceError: Undefined variable: 'totl'
  --> hello.vs:2:9
   2 | println(totl + 1)
     |         ^
```

## --debug

`verss app.vs --debug` (or `<settings: debug=true>`) adds:

- a summary of the active settings at the start,
- a call stack on errors: `at NAME (called from file:line)` for each active function,
- a timing report at the end.

## debug()

`debug(a, b, ...)` prints its arguments with their types and the file and line, to standard error, and returns the first argument, so it can wrap any expression:

```versscript norun
var total = debug(2 + 3) * 10    // [debug app.vs:1] int 5
println(total)                   // 50
```

## --trace

`--trace` prints every statement with its line number as it runs. Useful for finding where a script hangs or goes wrong; combine with `--time` to also see where it spends its time.

## Step debugger

`verss app.vs --step` starts the debugger before the first statement; `--break=app.vs:12` stops when line 12 is reached (repeat the option for more breakpoints). At the `(vsdb)` prompt:

| Command | Does |
|---|---|
| Enter, `s`, `step`, `n`, `next` | run the next statement |
| `c`, `continue` | run until the next breakpoint |
| `p expr`, `print expr` | evaluate an expression in the current scope, e.g. `p items[0]` |
| `vars`, `locals` | show the local variables |
| `bt`, `where` | show the call stack |
| `q`, `quit` | stop the script (exit code 130) |

Breakpoints are set on the command line with `--break`.

## Profiling

`--time` (or `timing=true`) prints, on exit, how often each function was called and how much time it took, slowest first.

## Limits as a debugging aid

When a loop or recursion runs away, the script stops with `maxIterations` or `Maximum call depth exceeded` and the line where it happened, so an endless loop shows up as a clear error instead of a hung terminal. See [Settings](script-settings.md).
