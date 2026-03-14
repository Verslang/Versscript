// Instances Example - Versscript
// Demonstrates multi-instance threading

println("=== Versscript Instances Example ===")
println("")

// Shared counter using variables
var counter = 0

// Create an instance (runs in its own thread)
println("Creating worker instances...")
println("")

// Instance 1: Counter
instance worker1 {
    for (var i = 0; i < 5; i = i + 1) {
        println("[Worker 1] Count: " + i)
    }
}

// Instance 2: Different task
instance worker2 {
    var items = ["apple", "banana", "cherry"]
    foreach (item in items) {
        println("[Worker 2] Processing: " + item)
    }
}

println("")
println("Instances created and running.")
println("Use instance.join() to wait for completion.")
println("")
println("=== Instances Demo Complete ===")
