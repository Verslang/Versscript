# Settings

A script can start with a settings block. It is **optional**: without one, the script runs with safe defaults and Versscript prints one warning that lists them.

```versscript
<settings: commentMode=javascript, strictMode=true>
var x = 1
println(x)
```

```text
1
```

Settings can also be written over several lines:

```versscript
<settings:>
    commentMode = javascript
    maxCallDepth = 500
</settings:>
println("multi-line settings")
```

```text
multi-line settings
```

## Available settings

| Setting | Values | Default | Meaning |
|---|---|---|---|
| `commentMode` | `auto`, `javascript`, `python`, `lua`, `sql`, `bash`, `c`, ... (40 styles) | `auto` | which comment syntax the script uses; `auto` accepts `//`, `/* */`, `#` and `§` |
| `strictMode` | `true` / `false` | `false` | assigning to an undeclared variable is an error |
| `functions` | `mutable` / `immutable` | `mutable` | whether functions can be redefined |
| `runtime` | `mutable` / `locked` | `mutable` | whether the runtime can be modified from the script |
| `maxIterations` | number | `10000000` | loop safety limit; a loop that runs longer stops with an error |
| `maxCallDepth` | number | `10000` | maximum nested calls; protects against runaway recursion |
| `warnings` | `on` / `off` / `error` | `on` | show, hide, or fail on warnings |
| `debug`, `trace`, `timing` | `true` / `false` | `false` | same as `--debug`, `--trace`, `--time` |
| `devMode` | `true` / `false` | `false` | development mode |
| `ram` | size such as `512mb` | `256mb` | memory budget |
| `instances` | `single`, `parallel` or a number | `single` | how `instance` blocks run |
| `SecurityMode` | `Normal` / `Strict` | `Normal` | security level |
| `profile` | `dev`, `server`, `secure`, `production` | | apply a preset (see [Configuration files](SETTINGS.md)) |
| `allowedPorts` | e.g. `80,443,8000-8100` | | ports a script may use |

## Mistakes are warnings, not crashes

A misspelled setting is ignored with a suggestion, and the script still runs:

```versscript
<settings: commentMode=javascript, stictMode=true>
println("still runs")
```

```text
still runs
```

On standard error this prints `warning[settings]: unknown setting 'stictMode' - did you mean 'strictMode'?`.

## The limits protect you

With the defaults, an accidental endless loop or recursion stops with a clear error instead of hanging or eating memory:

```versscript
<settings: commentMode=javascript, maxCallDepth=100>
func down(n) { return down(n + 1) }
down(0)
```

```text error
Maximum call depth exceeded
```

## Turning warnings off or into errors

`-nowarn` (or `warnings=off`) hides warnings; `--werror` (or `warnings=error`) makes the script fail on the first warning, which is useful in CI.
