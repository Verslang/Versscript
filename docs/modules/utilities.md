# Utility Modules

Small utility modules available in Versscript.

---

## uuid

Generate unique identifiers.

```versscript
import uuid

println(uuid.v4())       § e.g. 550e8400-e29b-41d4-a716-446655440000
println(uuid.generate()) § same as v4()
```

---

## base64

Base64 encoding and decoding.

```versscript
import base64

var encoded = base64.encode("Hello, World!")
println(encoded)  § SGVsbG8sIFdvcmxkIQ==

var decoded = base64.decode(encoded)
println(decoded)  § Hello, World!
```

---

## hex

Hexadecimal encoding and decoding.

```versscript
import hex

var encoded = hex.encode("hello")
println(encoded)  § 68656c6c6f

var decoded = hex.decode(encoded)
println(decoded)  § hello
```

---

## url

URL encoding, decoding, and parsing.

```versscript
import url

println(url.encode("hello world"))   § hello%20world
println(url.decode("hello%20world")) § hello world

var parsed = url.parse("https://example.com:8080/path?q=1")
println(parsed.host)     § example.com
println(parsed.port)     § 8080
println(parsed.path)     § /path
println(parsed.query)    § q=1
println(parsed.protocol) § https
```

---

## color

Color utilities.

```versscript
import color

println(color.rgb(255, 100, 50))  § rgb(255, 100, 50)
println(color.hex(255, 100, 50))  § #ff6432
println(color.random())           § random hex color
```

---

## csv

CSV parsing and generation.

```versscript
import csv

var data = csv.parse("name,age\nAlice,30\nBob,25")
for each row in data {
    println(row)
}

var output = csv.stringify([
    ["name", "age"],
    ["Alice", "30"],
    ["Bob", "25"]
])
println(output)
```

---

## buffer

Binary buffer operations. Also aliased as `buf`.

```versscript
import buffer

var b = buffer.create(1024)
var b2 = buffer.from("hello")
println(buffer.toString(b2))
var combined = buffer.concat([b, b2])
```

---

## stream

Readable and writable streams.

```versscript
import stream

var input = stream.readable("data.txt")
var output = stream.writable("output.txt")
stream.pipe(input, output)
```

---

## async Module

Promise-like async operations. Also aliased as `promise`.

```versscript
import async

var result = async.resolve(42)
async.delay(1000)  § wait 1 second

var all = async.all([
    async.resolve(1),
    async.resolve(2),
    async.resolve(3)
])
```

---

## shell

Shell command execution.

> **Permission:** `shell.exec` and `shell.run` (also reachable as `exec`) need `Permissions { allow process.exec }`.

```versscript
import shell

var output = shell.exec("echo hello")
println(output)

shell.run("notepad.exe")  § fire and forget
```
