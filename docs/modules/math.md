# math Module

Mathematical functions and constants. Available globally — no import needed. Extended functions from the `mathx` module are merged automatically.

## Constants

| Constant | Value | Description |
|----------|-------|-------------|
| `math.PI` | 3.14159... | Pi |
| `math.E` | 2.71828... | Euler's number |
| `math.TAU` | 6.28318... | Tau (2π) |
| `math.PHI` | 1.61803... | Golden ratio |
| `math.SQRT2` | 1.41421... | Square root of 2 |
| `math.INF` | ∞ | Infinity |

## Basic Math

| Function | Returns | Description |
|----------|---------|-------------|
| `math.abs(x)` | `float` | Absolute value |
| `math.ceil(x)` | `float` | Round up |
| `math.floor(x)` | `float` | Round down |
| `math.round(x, precision?)` | `float` | Round to precision |
| `math.sqrt(x)` | `float` | Square root |
| `math.cbrt(x)` | `float` | Cube root |
| `math.pow(base, exp)` | `float` | Exponentiation |
| `math.exp(x)` | `float` | e^x |
| `math.log(x)` | `float` | Natural logarithm |
| `math.log2(x)` | `float` | Base-2 logarithm |
| `math.log10(x)` | `float` | Base-10 logarithm |
| `math.sign(x)` | `float` | Sign (-1, 0, or 1) |

## Trigonometry

| Function | Returns | Description |
|----------|---------|-------------|
| `math.sin(x)` | `float` | Sine (radians) |
| `math.cos(x)` | `float` | Cosine (radians) |
| `math.tan(x)` | `float` | Tangent (radians) |
| `math.asin(x)` | `float` | Arc sine |
| `math.acos(x)` | `float` | Arc cosine |
| `math.atan(x)` | `float` | Arc tangent |
| `math.atan2(y, x)` | `float` | Two-argument arc tangent |
| `math.radians(deg)` | `float` | Degrees to radians |
| `math.degrees(rad)` | `float` | Radians to degrees |

## Interpolation & Clamping

| Function | Returns | Description |
|----------|---------|-------------|
| `math.lerp(a, b, t)` | `float` | Linear interpolation |
| `math.clamp(val, lo, hi)` | `float` | Clamp to range |
| `math.map(v, inMin, inMax, outMin, outMax)` | `float` | Map value from one range to another |
| `math.distance(x1, y1, x2, y2)` | `float` | 2D Euclidean distance |

## Statistics

| Function | Returns | Description |
|----------|---------|-------------|
| `math.sum(arr)` | `float` | Sum of array values |
| `math.avg(arr)` | `float` | Mean of array values |
| `math.min(arr)` | `float` | Minimum value |
| `math.max(arr)` | `float` | Maximum value |
| `math.median(arr)` | `float` | Median of array |
| `math.stddev(arr)` | `float` | Standard deviation |

## Number Theory

| Function | Returns | Description |
|----------|---------|-------------|
| `math.isPrime(n)` | `bool` | Check if prime |
| `math.factorial(n)` | `int` | Factorial |
| `math.fibonacci(n)` | `int` | Nth Fibonacci number |
| `math.gcd(a, b)` | `int` | Greatest common divisor |
| `math.lcm(a, b)` | `int` | Least common multiple |

## Advanced

| Function | Returns | Description |
|----------|---------|-------------|
| `math.solve(equation)` | `object` | Solve quadratic equation string |
| `math.matrix(rows, cols)` | `array` | Create zero-filled matrix |
| `math.random()` | `float` | Random float in [0, 1) |

## Examples

### Basic operations
```versscript
println(math.sqrt(144))        § 12
println(math.pow(2, 10))       § 1024
println(math.clamp(15, 0, 10)) § 10
```

### Solving quadratic equations
```versscript
var result = math.solve("2x^2 + 5x - 3 = 0")
println("x1 = " + result.x1)
println("x2 = " + result.x2)
```

### Statistics on data
```versscript
var data = [85, 90, 78, 92, 88]
println("Average: " + math.avg(data))
println("Median: " + math.median(data))
println("Std Dev: " + math.stddev(data))
```

### Animation interpolation
```versscript
for (var t = 0; t <= 1; t = t + 0.1) {
    var x = math.lerp(0, 100, t)
    var y = math.lerp(0, 50, t)
    println("t=" + t + " → (" + x + ", " + y + ")")
}
```
