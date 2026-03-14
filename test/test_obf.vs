// Test script for obfuscation
var greeting = "Hello World"
var count = 10

func sum(a, b) {
    return a + b
}

func sayHello(name) {
    var message = greeting + ", " + name + "!"
    println(message)
    return message
}

// Main logic
var result = sum(count, 5)
println("Result: " + toString(result))
sayHello("Versscript")

for (var i = 0; i < 3; i = i + 1) {
    println("Loop " + toString(i))
}
