// Calculator - CLI version
// A basic calculator that runs in the terminal

<settings:
  CommentMode: "double-slash"
  StrictMode: true
>

func calculate(a, op, b) {
    if (op == "+") {
        return a + b
    }
    if (op == "-") {
        return a - b
    }
    if (op == "*") {
        return a * b
    }
    if (op == "/") {
        if (b == 0) {
            println("Error: Division by zero!")
            return 0
        }
        return a / b
    }
    if (op == "%" || op == "mod") {
        return a % b
    }
    if (op == "^" || op == "**") {
        var result = 1
        var i = 0
        while (i < b) {
            result = result * a
            i = i + 1
        }
        return result
    }
    println("Unknown operator: " + op)
    return 0
}

println("=============================")
println("  Versscript CLI Calculator  ")
println("=============================")
println("")
println("Operators: + - * / % ^ (power)")
println("Type 'quit' to exit")
println("")

var running = true
while (running) {
    var line = input.read("calc> ")
    
    if (line == "quit" || line == "exit" || line == "q") {
        println("Goodbye!")
        running = false
    } else if (line == "help") {
        println("Enter expressions like: 5 + 3")
        println("Operators: + - * / % ^ (power)")
        println("Type 'quit' to exit")
    } else if (line != "") {
        // Parse: number operator number
        var parts = line.split(" ")
        if (len(parts) == 3) {
            var a = toFloat(parts[0])
            var op = parts[1]
            var b = toFloat(parts[2])
            var result = calculate(a, op, b)
            println("  = " + toString(result))
        } else {
            println("  Usage: <number> <operator> <number>")
            println("  Example: 5 + 3")
        }
    }
}
