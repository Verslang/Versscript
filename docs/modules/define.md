# define Module

Create custom types, interfaces, and type-checked structures.

```versscript
import define
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `define.function(name, params, body)` | `function` | Define a named function dynamically |
| `define.type(name, template)` | `type` | Define a custom type with field validation |
| `define.interface(name, methods)` | `interface` | Define a method interface |
| `define.module(name, members)` | `module` | Define a custom module |
| `define.create(typeName, values)` | `object` | Create an instance of a defined type |
| `define.is(value, typeName)` | `bool` | Check if value matches a type |
| `define.keys(typeName)` | `array` | Get field names of a type |
| `define.validate(value, typeName)` | `bool` | Validate an object against type template |
| `define.listAll()` | `array` | List all defined types |
| `define.typeof(value)` | `string` | Get Versscript type name |

## Examples

### Defining types
```versscript
import define

define.type("User", {
    name: "string",
    age: "int",
    email: "string"
})

var user = define.create("User", {
    name: "Alice",
    age: 30,
    email: "alice@example.com"
})
println(user.name)
```

### Type checking
```versscript
import define

define.type("Point", { x: "float", y: "float" })

var p = define.create("Point", { x: 1.5, y: 2.5 })
println(define.is(p, "Point"))       § true
println(define.keys("Point"))        § ["x", "y"]
println(define.validate(p, "Point")) § true
```

### Custom modules
```versscript
import define

define.module("utils", {
    greet: func(name) { return "Hello, " + name },
    add: func(a, b) { return a + b }
})

println(utils.greet("World"))
println(utils.add(2, 3))
```

### Interfaces
```versscript
import define

define.interface("Drawable", ["draw", "resize"])

§ Check if objects implement the interface
println(define.typeof(42))       § int
println(define.typeof("hello"))  § string
println(define.listAll())        § lists all defined types
```

## See Also

- [assert](assert.md) — Type assertions and testing
