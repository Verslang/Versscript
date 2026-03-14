<settings: commentMode=javascript>
// Project 45: Event System
import string as str
import time
import json

// EventEmitter implementation
func createEmitter() {
    return {
        listeners: {},
        onceFlags: {},
        maxListeners: 10,
        history: []
    }
}

func on(emitter, event, callback) {
    if (emitter.listeners[event] == null) {
        emitter.listeners[event] = []
    }
    emitter.listeners[event] = emitter.listeners[event].concat([callback])
    return emitter
}

func once(emitter, event, callback) {
    if (emitter.onceFlags[event] == null) {
        emitter.onceFlags[event] = []
    }
    emitter.onceFlags[event] = emitter.onceFlags[event].concat([length(emitter.listeners[event] || [])])
    on(emitter, event, callback)
    return emitter
}

func off(emitter, event, index) {
    if (emitter.listeners[event] != null) {
        emitter.listeners[event] = emitter.listeners[event].filter(func(_, i) { return i != index })
    }
    return emitter
}

func emit(emitter, event, data) {
    var entry = {
        event: event,
        data: data,
        timestamp: time.format(time.now(), "HH:mm:ss.SSS"),
        listeners: 0
    }

    if (emitter.listeners[event] != null) {
        var toRemove = []
        for (var i = 0; i < length(emitter.listeners[event]); i++) {
            emitter.listeners[event][i](data)
            entry.listeners = entry.listeners + 1

            // Check if this was a once listener
            if (emitter.onceFlags[event] != null && emitter.onceFlags[event].indexOf(i) >= 0) {
                toRemove = toRemove.concat([i])
            }
        }

        // Remove once listeners (in reverse to maintain indices)
        for (var i = length(toRemove) - 1; i >= 0; i--) {
            off(emitter, event, toRemove[i])
        }
    }

    // Wildcard listeners
    if (emitter.listeners["*"] != null) {
        foreach (cb in emitter.listeners["*"]) {
            cb({ event: event, data: data })
            entry.listeners = entry.listeners + 1
        }
    }

    emitter.history = emitter.history.concat([entry])
    return emitter
}

func listenerCount(emitter, event) {
    if (emitter.listeners[event] == null) { return 0 }
    return length(emitter.listeners[event])
}

func eventNames(emitter) {
    return object.keys(emitter.listeners)
}

// Pipeline: chain events
func pipe(source, sourceEvent, target, targetEvent) {
    on(source, sourceEvent, func(data) {
        emit(target, targetEvent, data)
    })
}

// Debounce: delay emission until quiet period
func debounce(emitter, event, delayMs) {
    var timer = null
    var original = emitter.listeners[event] || []
    emitter.listeners[event] = []

    return func(data) {
        // In a real implementation, this would use setTimeout
        // For demo, we just add a delay marker
        foreach (cb in original) {
            cb(data)
        }
    }
}

// Demo Application: Order Processing System
println("╔═══════════════════════════════╗")
println("║        Event System           ║")
println("╚═══════════════════════════════╝")
println("")

var bus = createEmitter()
var orderSystem = createEmitter()

// Register handlers
on(orderSystem, "order:created", func(order) {
    println("  [OrderService] New order #" + toString(order.id) + " - $" + toString(order.total))
})

on(orderSystem, "order:created", func(order) {
    println("  [InventoryService] Checking stock for " + toString(length(order.items)) + " items...")
    emit(orderSystem, "inventory:checked", { orderId: order.id, inStock: true })
})

on(orderSystem, "inventory:checked", func(data) {
    if (data.inStock) {
        println("  [PaymentService] Processing payment for order #" + toString(data.orderId))
        emit(orderSystem, "payment:processed", { orderId: data.orderId, success: true })
    }
})

on(orderSystem, "payment:processed", func(data) {
    if (data.success) {
        println("  [ShippingService] Scheduling shipment for order #" + toString(data.orderId))
        emit(orderSystem, "order:shipped", { orderId: data.orderId })
    }
})

on(orderSystem, "order:shipped", func(data) {
    println("  [NotificationService] Email sent: Order #" + toString(data.orderId) + " shipped!")
})

// Wildcard logger
on(orderSystem, "*", func(data) {
    // Silent audit log
})

println("Order Processing Event System")
println("Events flow: created → inventory → payment → shipping → notification")
println("")

var orderCount = 0

forever {
    var input = prompt("events> ")
    if (input == "exit") { break }

    var parts = str.split(input, " ")
    var cmd = parts[0]

    if (cmd == "order") {
        orderCount = orderCount + 1
        var total = random.int(10, 200)
        println("\n--- Order #" + toString(orderCount) + " Processing ---")
        emit(orderSystem, "order:created", {
            id: orderCount,
            items: [{ name: "Widget", qty: random.int(1, 5) }],
            total: total
        })
        println("--- Done ---\n")
    }
    else if (cmd == "emit") {
        var event = parts[1]
        var data = str.join(parts.slice(2), " ")
        try {
            emit(bus, event, json.parse(data))
        } catch(e) {
            emit(bus, event, data)
        }
        println("Emitted: " + event)
    }
    else if (cmd == "on") {
        var event = parts[1]
        on(bus, event, func(data) {
            println("  [" + event + "] received: " + json.stringify(data))
        })
        println("Listening on: " + event)
    }
    else if (cmd == "events") {
        var names = eventNames(orderSystem)
        println("Registered events:")
        foreach (name in names) {
            println("  " + string.padEnd(name, 25) + toString(listenerCount(orderSystem, name)) + " listener(s)")
        }
    }
    else if (cmd == "history") {
        var hist = orderSystem.history
        var start = math.max(0, length(hist) - 10)
        println("Recent events:")
        for (var i = start; i < length(hist); i++) {
            var h = hist[i]
            println("  [" + h.timestamp + "] " + string.padEnd(h.event, 22) + "→ " + toString(h.listeners) + " handler(s)")
        }
    }
    else if (cmd == "help") {
        println("  order       Place a new order (triggers event chain)")
        println("  emit <evt> <data>  Emit custom event")
        println("  on <event>  Register listener on custom bus")
        println("  events      List all registered events")
        println("  history     Show recent event history")
    }
}
