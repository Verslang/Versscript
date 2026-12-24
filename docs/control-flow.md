# Control flow

## if / else

```versscript
func grade(score) {
    if (score >= 90) { return "A" }
    else if (score >= 75) { return "B" }
    else { return "C" }
}
println(grade(95) + grade(80) + grade(10))
```

```text
ABC
```

## Loops

```versscript
for (var i = 0; i < 3; i++) { print(i + " ") }
println("")

var n = 0
while (n < 3) { n++ }
println("while: " + n)

foreach (var lang in ["vs", "vl"]) { print(lang + " ") }
println("")
```

```text
0 1 2 
while: 3
vs vl 
```

`forever { }` loops until a `break`:

```versscript
var k = 0
forever {
    k++
    if (k == 5) { break }
    if (k % 2 == 0) { continue }
    print(k + " ")
}
println("")
```

```text
1 3 
```

## switch

```versscript
func name(d) {
    switch (d) {
        case 0: return "Sunday"
        case 6: return "Saturday"
        default: return "weekday"
    }
}
println(name(0) + ", " + name(3))
```

```text
Sunday, weekday
```

## Loop safety

Every loop counts its iterations. If one runs more than `maxIterations` times (10 million by default), the script stops with an error that names the loop, instead of hanging:

```versscript
<settings: commentMode=javascript, maxIterations=1000>
var i = 0
while (true) { i++ }
```

```text error
maxIterations
```

Raise the limit with `<settings: maxIterations=...>` for loops that really need it.
