# event Module

Event emitter / pub-sub system. Also aliased as `events` and `emitter`.

```versscript
import event
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `event.on(name, handler)` | `null` | Register event listener |
| `event.off(name, handler)` | `null` | Remove event listener |
| `event.emit(name, data?)` | `null` | Fire event with optional data |
| `event.once(name, handler)` | `null` | One-time event listener |
| `event.listeners(name)` | `array` | Get all listeners for event |

## Examples

```versscript
import event

event.on("data", func(msg) {
    println("Received: " + msg)
})

event.emit("data", "hello")   § Received: hello
event.emit("data", "world")   § Received: world

event.once("init", func() {
    println("Initialized!")
})
event.emit("init")  § Initialized!
event.emit("init")  § (nothing — handler removed)
```
