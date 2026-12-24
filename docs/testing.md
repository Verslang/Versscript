# Testing

## Tests inside a script

`test(name, function)` runs a test and reports PASS or FAIL. At the end, the script prints a summary and exits with 1 if any test failed:

```versscript
func slugify(s) { return replace(toLower(trim(s)), " ", "-") }

test("lowercases", () => { assertEqual(slugify("Hello"), "hello") })
test("replaces spaces", () => { assertEqual(slugify(" a b "), "a-b") })
test("throws on bad input", () => { assertThrows(() => { throw "bad" }) })
```

```text
  PASS lowercases
  PASS replaces spaces
  PASS throws on bad input
```

The summary line `3 passed, 0 failed` goes to standard error.

| Function | Fails when |
|---|---|
| `assert(cond, message)` | `cond` is false |
| `assertEqual(actual, expected)` | the values differ (arrays and objects are compared by content) |
| `assertThrows(f)` | calling `f` does not throw |

A failing assertion shows both values:

```versscript
test("math", () => { assertEqual(1 + 1, 3) })
```

```text exit=1
  FAIL math: assertEqual failed: expected 3 but got 2
```

## Smoke tests: verss test

`verss test <folder>` runs every `.vs` file in the folder and compares its output with comments at the top of the file:

```versscript norun
// expect-output: hello
// expect-exit: 0
// expect-error: warning[settings]
println("hello")
```

| Comment | Checks |
|---|---|
| `expect-output: text` | standard output contains this line (several are checked in order) |
| `expect-error: text` | standard error contains the text |
| `expect-exit: n` | the exit code (default 0) |

Each file runs in its own process with a time limit, so a hanging test fails instead of blocking the run. Versscript's own `tests/smoke` folder is a good set of examples:

```text norun
> verss test tests\smoke
  PASS  tests\smoke\01_hello.vs
  ...
23 passed, 0 failed (946 ms)
```

## These docs are tested too

Every example on these pages is run by `tools/doctest.ps1`, which compares the program's output with the `text` block below it.
