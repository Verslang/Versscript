<settings: commentMode=javascript>
// Project 36: Fibonacci Art
import math
import string as str

func fibonacci(n) {
    var seq = [0, 1]
    for (var i = 2; i < n; i++) {
        seq = seq.concat([seq[i - 1] + seq[i - 2]])
    }
    return seq
}

func drawSpiral(size) {
    var grid = []
    for (var y = 0; y < size; y++) {
        var row = []
        for (var x = 0; x < size; x++) {
            row = row.concat([" "])
        }
        grid = grid.concat([row])
    }

    var cx = math.floor(size / 2)
    var cy = math.floor(size / 2)
    var angle = 0
    var chars = "·∘○◎●"

    for (var i = 0; i < 200; i++) {
        var r = 0.1 * i
        var x = math.floor(cx + r * math.cos(angle))
        var y = math.floor(cy + r * math.sin(angle))
        angle = angle + 2.399  // Golden angle in radians

        if (x >= 0 && x < size && y >= 0 && y < size) {
            var ci = math.floor(i / 40) % length(chars)
            grid[y][x] = str.charAt(chars, ci)
        }
    }

    foreach (row in grid) {
        println(str.join(row, ""))
    }
}

func drawTriangle(rows) {
    var fib = fibonacci(rows + 2)
    for (var i = 0; i < rows; i++) {
        var spaces = str.repeat(" ", rows - i - 1)
        var line = ""
        for (var j = 0; j <= i; j++) {
            var val = fib[(i + j) % length(fib)] % 2
            line = line + (val == 0 ? "█ " : "  ")
        }
        println(spaces + line)
    }
}

func drawWave(width, height) {
    var fib = fibonacci(20)
    for (var y = 0; y < height; y++) {
        var line = ""
        for (var x = 0; x < width; x++) {
            var fi = fib[x % length(fib)]
            var wave = math.sin(x * 0.3 + y * 0.5) * (fi % 5 + 1)
            if (math.abs(wave) < 0.5) { line = line + "█" }
            else if (math.abs(wave) < 1.5) { line = line + "▓" }
            else if (math.abs(wave) < 2.5) { line = line + "▒" }
            else if (math.abs(wave) < 3.5) { line = line + "░" }
            else { line = line + " " }
        }
        println(line)
    }
}

func drawDiamond(size) {
    var fib = fibonacci(30)
    for (var y = -size; y <= size; y++) {
        var line = ""
        for (var x = -size; x <= size; x++) {
            var dist = math.abs(x) + math.abs(y)
            if (dist <= size) {
                var fi = fib[dist % length(fib)]
                line = line + (fi % 2 == 0 ? "◆ " : "◇ ")
            } else {
                line = line + "  "
            }
        }
        println(line)
    }
}

func drawTree(depth) {
    var fib = fibonacci(depth + 5)
    for (var i = 0; i < depth; i++) {
        var w = fib[(i + 2) % length(fib)] % (i + 3) + i + 1
        var padding = str.repeat(" ", depth - i)
        var branch = ""
        for (var j = 0; j < w; j++) {
            branch = branch + (j % 2 == 0 ? "╱" : "╲")
        }
        println(padding + branch)
    }
    // Trunk
    for (var t = 0; t < 3; t++) {
        println(str.repeat(" ", depth) + "║")
    }
}

println("╔══════════════════════════════╗")
println("║     Fibonacci Art Generator  ║")
println("╚══════════════════════════════╝")
println("")
println("1. Golden Spiral")
println("2. Fibonacci Triangle")
println("3. Wave Pattern")
println("4. Diamond Mosaic")
println("5. Fibonacci Tree")
println("6. Number Sequence")
println("")

forever {
    var choice = prompt("Select pattern (1-6, exit): ")
    if (choice == "exit") { break }

    if (choice == "1") {
        println("\n--- Golden Spiral ---")
        drawSpiral(30)
    }
    else if (choice == "2") {
        println("\n--- Fibonacci Triangle ---")
        drawTriangle(15)
    }
    else if (choice == "3") {
        println("\n--- Wave Pattern ---")
        drawWave(60, 20)
    }
    else if (choice == "4") {
        println("\n--- Diamond Mosaic ---")
        drawDiamond(8)
    }
    else if (choice == "5") {
        println("\n--- Fibonacci Tree ---")
        drawTree(10)
    }
    else if (choice == "6") {
        var n = toNumber(prompt("How many numbers? "))
        var seq = fibonacci(n)
        println("Fibonacci sequence: " + str.join(seq.map(func(x) { return toString(x) }), ", "))
    }
    println("")
}
