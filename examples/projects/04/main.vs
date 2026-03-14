<settings: commentMode=javascript>

// Project 04: Calculator App (GUI)
// A graphical calculator using the window module

import window
import math

func calculate(expression) {
    // Simple expression evaluator
    var result = ""
    try {
        // Split by operators, evaluate left-to-right with precedence
        var parts = string.split(expression, " ")
        if (length(parts) == 3) {
            var a = toFloat(parts[0])
            var op = parts[1]
            var b = toFloat(parts[2])

            if (op == "+") { result = toString(a + b) }
            elseif (op == "-") { result = toString(a - b) }
            elseif (op == "*") { result = toString(a * b) }
            elseif (op == "/") {
                if (b == 0) { result = "Error: Division by zero" }
                else { result = toString(a / b) }
            }
            elseif (op == "^") { result = toString(math.pow(a, b)) }
            elseif (op == "%") { result = toString(a % b) }
            else { result = "Unknown operator: " + op }
        } else {
            result = "Format: number operator number (e.g. 5 + 3)"
        }
    } catch (e) {
        result = "Error: " + e
    }
    return result
}

// GUI mode — use form dialog
println("=== Calculator ===")
println("")

forever {
    var expr = input("Calc> ")
    if (expr == "quit" or expr == "exit") { break }
    if (expr == "help") {
        println("  Operators: + - * / ^ %")
        println("  Format:    5 + 3")
        println("  Type 'quit' to exit")
        continue
    }
    var result = calculate(expr)
    println("  = " + result)
}
