# Permissions

Some operations need the script to ask for them first. Without a grant, they fail with an error that tells you what to add:

```versscript
file.write("notes.txt", "hello")
```

```text error
Permission denied: file.write
```

## Granting

Put a `Permissions` block near the top of the script:

```versscript
Permissions { allow file.read }
var text = file.read("ex.vs")       // the example reads itself
println(startsWith(text, "Permissions"))
```

```text
true
```

- A name grants that permission and everything below it: `allow file` covers `file.read`, `file.write`, `file.delete`; `allow net` covers `net.http`, `net.tcp.listen`, ...
- Several names: `Permissions { allow file, net }` or one per line.
- `deny` takes one away. **The most specific rule wins**, so this allows reading and writing but not deleting:

```versscript
Permissions { allow file; deny file.delete }
try {
    file.delete("does-not-matter.txt")
} catch (e) {
    println("blocked: file.delete")
}
```

```text
blocked: file.delete
```

- `Permissions { allow * }` grants everything; `--dev` on the command line does the same for one run.
- The same list can come from settings: `<settings: Permissions=file.read net>` or `Permissions: file.read net.http` in `versscript.vconf`.

## Permission names

| Name | Covers |
|---|---|
| `file.read`, `file.write`, `file.delete`, `file.execute` | the `file` module and file functions |
| `net.http`, `net.http.head`, `net.download` | HTTP requests through `import http`, `download()` |
| `net.tcp.connect`, `net.tcp.listen`, `net.udp` | sockets, `import server` (listening) |
| `input.keyboard`, `input.mouse`, `input.gamepad`, `input.hotkey` (+ `.simulate`) | reading and simulating input |
| `sys.clipboard.read`, `sys.clipboard.write`, `sys.info.network` | clipboard, network information |
| `memory.allocate` | raw memory blocks |

## What is not gated (yet)

Be aware of these limits when running scripts you did not write:

- The global `http` object (used without `import http`) does not check `net.http`.
- `shell`, `exec` and `system` run programs **without** a permission check.
- `cpp.load` loads native DLLs without a check (`allow cpp` is accepted but not required).
- Everything else (math, strings, JSON, time, ...) needs no permission.

A script that you do not trust should be reviewed before running it, permissions or not.

## Ports

`allowedPorts` limits which ports a script may listen on or connect to:

```text norun
<settings: allowedPorts=80,443,8000-8100>
```
