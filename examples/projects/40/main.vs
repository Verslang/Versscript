<settings: commentMode=javascript>
// Project 40: Binary/Hex Converter
import math
import string as str

func decToBin(n) {
    if (n == 0) { return "0" }
    var result = ""
    var num = math.abs(n)
    while (num > 0) {
        result = toString(num % 2) + result
        num = math.floor(num / 2)
    }
    if (n < 0) { result = "-" + result }
    return result
}

func decToHex(n) {
    var hexChars = "0123456789ABCDEF"
    if (n == 0) { return "0" }
    var result = ""
    var num = math.abs(n)
    while (num > 0) {
        result = str.charAt(hexChars, num % 16) + result
        num = math.floor(num / 16)
    }
    if (n < 0) { result = "-" + result }
    return result
}

func decToOct(n) {
    if (n == 0) { return "0" }
    var result = ""
    var num = math.abs(n)
    while (num > 0) {
        result = toString(num % 8) + result
        num = math.floor(num / 8)
    }
    if (n < 0) { result = "-" + result }
    return result
}

func binToDec(s) {
    var result = 0
    for (var i = 0; i < length(s); i++) {
        result = result * 2 + toNumber(str.charAt(s, i))
    }
    return result
}

func hexToDec(s) {
    var hexChars = "0123456789ABCDEF"
    s = str.upper(s)
    var result = 0
    for (var i = 0; i < length(s); i++) {
        var c = str.charAt(s, i)
        var val = str.indexOf(hexChars, c)
        result = result * 16 + val
    }
    return result
}

func octToDec(s) {
    var result = 0
    for (var i = 0; i < length(s); i++) {
        result = result * 8 + toNumber(str.charAt(s, i))
    }
    return result
}

func formatBinary(bin) {
    // Add spaces every 4 bits
    var padded = bin
    while (length(padded) % 4 != 0) { padded = "0" + padded }
    var result = ""
    for (var i = 0; i < length(padded); i++) {
        if (i > 0 && i % 4 == 0) { result = result + " " }
        result = result + str.charAt(padded, i)
    }
    return result
}

func textToAscii(text) {
    var result = []
    for (var i = 0; i < length(text); i++) {
        var code = charCodeAt(text, i)
        result = result.concat([toString(code)])
    }
    return str.join(result, " ")
}

func textToBinary(text) {
    var result = []
    for (var i = 0; i < length(text); i++) {
        var code = charCodeAt(text, i)
        var bin = decToBin(code)
        while (length(bin) < 8) { bin = "0" + bin }
        result = result.concat([bin])
    }
    return str.join(result, " ")
}

func textToHex(text) {
    var result = []
    for (var i = 0; i < length(text); i++) {
        var code = charCodeAt(text, i)
        var hex = decToHex(code)
        while (length(hex) < 2) { hex = "0" + hex }
        result = result.concat([hex])
    }
    return str.join(result, " ")
}

println("╔══════════════════════════════╗")
println("║    Binary/Hex Converter      ║")
println("╚══════════════════════════════╝")
println("")
println("Modes:")
println("  1. Decimal → All bases")
println("  2. Binary → Decimal/Hex/Oct")
println("  3. Hex → Decimal/Binary/Oct")
println("  4. Octal → Decimal/Binary/Hex")
println("  5. Text → ASCII/Binary/Hex")
println("  6. Interactive calculator")
println("")

forever {
    var input = prompt("convert> ")
    if (input == "exit") { break }

    var parts = str.split(input, " ")
    var cmd = parts[0]

    if (cmd == "1" || cmd == "dec") {
        var num = toNumber(prompt("Decimal number: "))
        println("  Binary:  " + formatBinary(decToBin(num)))
        println("  Hex:     0x" + decToHex(num))
        println("  Octal:   0o" + decToOct(num))
        println("  Bits:    " + toString(length(decToBin(num))))
    }
    else if (cmd == "2" || cmd == "bin") {
        var bin = prompt("Binary number: ")
        var dec = binToDec(bin)
        println("  Decimal: " + toString(dec))
        println("  Hex:     0x" + decToHex(dec))
        println("  Octal:   0o" + decToOct(dec))
    }
    else if (cmd == "3" || cmd == "hex") {
        var hex = prompt("Hex number: ")
        hex = str.replace(hex, "0x", "")
        hex = str.replace(hex, "0X", "")
        var dec = hexToDec(hex)
        println("  Decimal: " + toString(dec))
        println("  Binary:  " + formatBinary(decToBin(dec)))
        println("  Octal:   0o" + decToOct(dec))
    }
    else if (cmd == "4" || cmd == "oct") {
        var oct = prompt("Octal number: ")
        oct = str.replace(oct, "0o", "")
        var dec = octToDec(oct)
        println("  Decimal: " + toString(dec))
        println("  Binary:  " + formatBinary(decToBin(dec)))
        println("  Hex:     0x" + decToHex(dec))
    }
    else if (cmd == "5" || cmd == "text") {
        var text = prompt("Text: ")
        println("  ASCII:   " + textToAscii(text))
        println("  Binary:  " + textToBinary(text))
        println("  Hex:     " + textToHex(text))
    }
    else if (cmd == "6" || cmd == "calc") {
        println("Binary calculator (enter two binary numbers)")
        var a = prompt("First:  ")
        var b = prompt("Second: ")
        var da = binToDec(a)
        var db = binToDec(b)
        println("  " + a + " + " + b + " = " + decToBin(da + db) + " (" + toString(da + db) + ")")
        println("  " + a + " - " + b + " = " + decToBin(da - db) + " (" + toString(da - db) + ")")
        println("  " + a + " × " + b + " = " + decToBin(da * db) + " (" + toString(da * db) + ")")
        if (db != 0) {
            println("  " + a + " ÷ " + b + " = " + decToBin(math.floor(da / db)) + " (" + toString(math.floor(da / db)) + ")")
        }
    }
    else if (cmd == "table") {
        println("\n  Dec   Bin        Hex    Oct")
        println("  " + str.repeat("─", 40))
        for (var i = 0; i <= 255; i = i + (length(parts) > 1 ? toNumber(parts[1]) : 16)) {
            var bin = decToBin(i)
            while (length(bin) < 8) { bin = "0" + bin }
            println("  " + string.padEnd(toString(i), 6) + string.padEnd(bin, 11) + string.padEnd("0x" + decToHex(i), 7) + "0o" + decToOct(i))
        }
    }
    else if (cmd == "help") {
        println("  1/dec    Decimal to all bases")
        println("  2/bin    Binary to other bases")
        println("  3/hex    Hex to other bases")
        println("  4/oct    Octal to other bases")
        println("  5/text   Text to ASCII/Bin/Hex")
        println("  6/calc   Binary calculator")
        println("  table    Show conversion table")
    }
    println("")
}
