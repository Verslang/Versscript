# random Module

Random number and value generation. Also aliased as `rand`.

```versscript
import random
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `random.int(min, max)` | `int` | Random integer in range [min, max] |
| `random.float(min?, max?)` | `float` | Random float (default 0.0–1.0) |
| `random.bool()` | `bool` | Random `true` or `false` |
| `random.choice(array)` | `any` | Pick random element from array |
| `random.shuffle(array)` | `array` | Shuffle array (returns new array) |
| `random.string(length)` | `string` | Random alphanumeric string |

## Examples

```versscript
import random

println(random.int(1, 100))
println(random.float())
println(random.bool())
println(random.choice(["red", "green", "blue"]))
println(random.shuffle([1, 2, 3, 4, 5]))
println(random.string(16))
```
