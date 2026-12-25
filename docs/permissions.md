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
| `net.http`, `net.http.head`, `net.download` | HTTP requests (`http.get/post/fetch`, `net.fetch`), `download()` |
| `net` | all of the above plus `net.resolve` and the raw request helpers |
| `process.exec` | running programs: `shell.exec/run` (also `exec`), `system`/`os.exec`, `process.run/spawn/execCapture`, `cpp.compile`, `cpp.codeblock` |
| `cpp` | loading native DLLs with `cpp.load` |
| `net.tcp.connect`, `net.tcp.listen`, `net.udp` | sockets, `import server` (listening) |
| `input.keyboard`, `input.mouse`, `input.gamepad`, `input.hotkey` (+ `.simulate`) | reading and simulating input |
| `sys.clipboard.read`, `sys.clipboard.write`, `sys.info.network` | clipboard, network information |
| `memory.allocate` | raw memory blocks |

## Running programs and native code

Starting another program and loading a DLL are the most powerful things a script can do, so both need a grant:

```versscript
try {
    shell.exec("echo hi")
} catch (e) {
    println("blocked: " + contains(toString(e), "process.exec"))
}
Permissions { allow process.exec }
println(trim(shell.exec("echo hi")))
```

```text
blocked: true
hi
```

A `.vtile` file may load its own compiled Verslang part (`VTILE_DLL`) without `allow cpp`; any other DLL needs it. Modules that call programs for you need the grant too, for example `mediaconvert` (it runs ffmpeg).

Everything else (math, strings, JSON, time, ...) needs no permission. The helpers that show dialogs, play sounds or use the clipboard start fixed system commands internally and are not gated as `process.exec`.

## Ports

`allowedPorts` limits which ports a script may listen on or connect to:

```text norun
<settings: allowedPorts=80,443,8000-8100>
```
