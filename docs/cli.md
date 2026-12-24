# Command line

```text norun
verss <file.vs> [options] [-- script arguments]
```

## Commands

| Command | What it does |
|---|---|
| `verss file.vs` / `verss run file.vs` | run a script |
| `verss run <name>` | run a named script from the project's `verscript_config.json` |
| `verss repl` | interactive prompt |
| `verss test [dir]` | run the smoke tests in a folder, see [Testing](testing.md) |
| `verss check file.vs` | check the syntax without running |
| `verss fmt file.vs` | format a file |
| `verss module <author:name> [args]` | run an installed module, e.g. `verss module docs:verss` |
| `verss module list` | list installed modules |
| `verss init` | create a project (`verscript_config.json`, folders) |
| `verss install @author:module` | install a community module into `~/.versscript/modules` |
| `verss compile file.vs [-o app.exe]` | build a standalone executable (`--independent` bundles the runtime, `--dependent` needs `verss` on `PATH`, `--no-window` hides the console) |
| `verss build file.vs` | build a `.vsbin` bytecode file |
| `verss dll file.vs [-o lib.dll] [--exports a,b]` | build a Windows DLL from a script |
| `verss obfuscate file.vs [-o out.vs]` | rename variables, encode strings, add dead code |
| `vtile file.vtile` | run a mixed Versscript + Verslang file (`verss file.vtile` works too) |
| `verss version`, `verss help` | version and help |

## Options

| Option | Meaning |
|---|---|
| `--debug` | settings summary, stack traces with call sites, timing report |
| `--trace` | print every statement as it executes |
| `--time` | per-function time profile when the script ends |
| `--step` | start in the step debugger |
| `--break=file:line` | stop in the debugger at that line (repeatable) |
| `--strict` | assigning to an undeclared variable is an error |
| `-nowarn` / `--werror` | hide warnings / treat warnings as errors |
| `--comment-mode <mode>` | override the comment style |
| `--dev` | developer mode: all permissions granted |
| `-key:value` | override any setting, e.g. `-maxCallDepth:500` |
| `-- a b c` | everything after `--` goes to the script as `ARGV` |

See [Debugging](debugging.md) for the debugger commands.

## Where settings come from

Later sources override earlier ones:

1. `~/.versscript/config.vconf` (your defaults),
2. `versscript.vconf` in the project folder,
3. the script's own `<settings:>` block,
4. `-key:value` options on the command line.

Details in [Settings](script-settings.md) and [Configuration files](SETTINGS.md).

## Exit codes

A script exits with 0, or 1 when it stops with an uncaught error. `exit(n)` ends it with code `n`. `verss test` exits with 1 when any test fails.
