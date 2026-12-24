# Versscript

Versscript is a dynamically typed scripting language with classes, closures and a large built-in library (files, HTTP, JSON, crypto, databases, GUI windows, and more). Scripts run with `verss` and need no setup: no project file, no settings block, no imports for the basics.

```versscript
var langs = ["Verslang", "Versscript", "vtile"]
for (var i = 0; i < length(langs); i++) {
    println((i + 1) + ". " + langs[i])
}
```

```text
1. Verslang
2. Versscript
3. vtile
```

## Highlights

- **Familiar syntax.** `var`, `func`, `class`, `if`, `for`, `while`, arrow lambdas, `try`/`catch`. Semicolons are optional.
- **Batteries included.** More than 60 built-in modules: `import http`, `import json`, `import crypto`, `import db`, `import server`, `import window`.
- **Safe by default.** Scripts need permission to touch files, the network or other programs (see [Permissions](permissions.md)), and loops and recursion have limits, so a runaway script stops with an error instead of hanging.
- **Settings are optional.** Without a `<settings:>` block a script runs with sensible defaults and Versscript says so in one warning (see [Settings](script-settings.md)).
- **Debugging and testing built in.** `--debug`, `--trace`, `--step`, breakpoints, and a test runner with `test()` and `assertEqual()`.

## A small but complete program

```versscript
class Account {
    func constructor(owner, balance) {
        this.owner = owner
        this.balance = balance
    }
    func deposit(amount) {
        if (amount <= 0) { throw "deposit must be positive" }
        this.balance += amount
        return this
    }
}

var acc = new Account("Ada", 100)
acc.deposit(50).deposit(25)
println(acc.owner + " has " + acc.balance)

try {
    acc.deposit(-5)
} catch (e) {
    println("refused: " + e)
}
```

```text
Ada has 175
refused: deposit must be positive
```

## Where to go next

- [Install](install.md) and [Your first script](first-script.md).
- The **Language** pages, each with examples that are run whenever the docs are tested.
- [Module library](MODULES.md) for everything you can `import`.

> These pages are served by a Versscript program. Run `verss module docs:verss` and open http://localhost:4412.
