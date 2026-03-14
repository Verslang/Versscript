# time Module

Time and date functions. Also aliased as `datetime` and `clock`.

```versscript
import time
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `time.now()` | `int` | Current time in milliseconds since epoch |
| `time.unix()` | `int` | Current Unix timestamp (seconds) |
| `time.date()` | `string` | Current date as `YYYY-MM-DD` |
| `time.time()` | `string` | Current time as `HH:MM:SS` |
| `time.datetime()` | `string` | Current date and time `YYYY-MM-DD HH:MM:SS` |
| `time.format(fmt)` | `string` | Format current time with strftime pattern |
| `time.year()` | `int` | Current year |
| `time.month()` | `int` | Current month (1-12) |
| `time.day()` | `int` | Current day (1-31) |
| `time.hour()` | `int` | Current hour (0-23) |
| `time.minute()` | `int` | Current minute (0-59) |
| `time.second()` | `int` | Current second (0-59) |
| `time.weekday()` | `int` | Day of week (0=Sunday) |
| `time.elapsed(action?)` | `float` | Milliseconds since first call. Pass `"reset"` to reset |
| `time.measure()` | `float` | Milliseconds since last call to `measure()` |

## Format Specifiers

| Specifier | Description | Example |
|-----------|-------------|---------|
| `%Y` | Year (4 digits) | 2025 |
| `%m` | Month (01-12) | 06 |
| `%d` | Day (01-31) | 15 |
| `%H` | Hour (00-23) | 14 |
| `%M` | Minute (00-59) | 30 |
| `%S` | Second (00-59) | 45 |
| `%A` | Full weekday name | Monday |
| `%B` | Full month name | June |

## Examples

### Getting current time
```versscript
import time

println(time.datetime())  § 2025-06-15 14:30:45
println(time.date())      § 2025-06-15
println(time.time())      § 14:30:45
println(time.unix())      § 1750000245
```

### Custom formatting
```versscript
import time

println(time.format("%A, %B %d, %Y"))  § Monday, June 15, 2025
println(time.format("%H:%M"))          § 14:30
```

### Measuring performance
```versscript
import time

time.measure()
§ ... do some work ...
var elapsed = time.measure()
println("Took " + elapsed + "ms")
```

### Date components
```versscript
import time

println("Year: " + time.year())
println("Month: " + time.month())
println("Day: " + time.day())
println("Weekday: " + time.weekday())
```
