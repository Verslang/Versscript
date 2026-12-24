# Arrays, objects and maps

## Arrays

```versscript
var a = [3, 1, 2]
push(a, 4)
println(a)
println(length(a) + " items, first " + a[0] + ", last " + a[length(a) - 1])
println(sort(a))
println(reverse(a))
println(slice(a, 1, 3))
println(includes(a, 2) + " " + indexOf(a, 2))
```

```text
[3, 1, 2, 4]
4 items, first 3, last 4
[1, 2, 3, 4]
[4, 2, 1, 3]
[1, 2]
true 2
```

`sort`, `reverse` and `slice` return new arrays. `push`, `pop`, `shift` and `unshift` change the array. The same operations are available as methods: `a.push(5)`, `a.join(", ")`, `a.map(f)`, `a.filter(f)`.

```versscript
var q = [1, 2, 3]
var last = pop(q)
var first = shift(q)
unshift(q, 0)
println(q + " " + first + " " + last)
println(sort(["pear", "apple", "fig"]))
println(sort([3, 10, 2], (x, y) => y - x))
```

```text
[0, 2] 1 3
["apple", "fig", "pear"]
[10, 3, 2]
```

More helpers: `map filter reduce find findIndex every some sum unique flat chunk zip range take drop first last groupBy partition`. See [Built-in functions](builtins.md).

## Objects

```versscript
var user = {name: "Ada", langs: ["vs", "vl"]}
user.age = 36
user["city"] = "London"
println(user.name + " " + user.age + " " + user.city)
println(sort(keys(user)))
println(hasKey(user, "age"))
```

```text
Ada 36 London
["age", "city", "langs", "name"]
true
```

Objects are hash maps: `keys()` returns the keys in no particular order, so sort them when the order matters.

## HashMap

`HashMap()` is a map with methods:

```versscript
var m = HashMap()
m.set("a", 1)
m.set("b", 2)
println(m.get("a") + m.get("b"))
println(m.has("c"))
println(length(m.keys()))
```

```text
3
false
2
```

## JSON

```versscript
var data = {name: "Ada", tags: ["x", "y"], n: 2}
var text = JSON.stringify(data)
println(text)
var back = JSON.parse(text)
println(back.tags[1])
```

```text
{"name":"Ada","tags":["x","y"],"n":2}
y
```
