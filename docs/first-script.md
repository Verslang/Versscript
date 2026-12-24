# Your first script

Save this as `hello.vs`:

```versscript
var name = "world"
println("Hello, " + name + "!")
```

```text
Hello, world!
```

Run it:

```text norun
> verss hello.vs
warning[settings]: no <settings:> block in hello.vs - running with enforced defaults (...)
Hello, world!
```

The warning only says that the script did not choose its settings, so the defaults were used. Add a settings line at the top to choose explicitly and silence it:

```versscript
<settings: commentMode=javascript>
// now // comments are the declared style
println("no warning")
```

```text
no warning
```

`verss hello.vs -nowarn` also hides warnings, and `verss run hello.vs` is the same as `verss hello.vs`.

## Input and arguments

`input(prompt)` reads a line from the keyboard. Arguments after `--` arrive in the `ARGV` array:

```text norun
> verss greet.vs -- Ada Lovelace
```

```versscript
var who = "stranger"
if (length(ARGV) > 0) { who = join(ARGV, " ") }
println("Hello, " + who)
```

```text
Hello, stranger
```

Run with `-- Ada Lovelace`, it prints `Hello, Ada Lovelace`.

## The REPL

`verss repl` starts an interactive prompt where every line runs immediately. It is handy for trying out functions; `exit` leaves it.

## When something goes wrong

Errors show the file, line, the source line and where in it the problem is:

```versscript
var total = 10
println(totl + 1)
```

```text error
Undefined variable: 'totl'
```

Next: [Command line](cli.md), [Settings](script-settings.md), then the language starting with [Syntax and comments](syntax.md).
