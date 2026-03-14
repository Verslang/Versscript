<settings: commentMode=javascript>
// Project 10: Password Generator
import crypto
import string as str
import math
import random

var lowercase = "abcdefghijklmnopqrstuvwxyz"
var uppercase = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
var digits = "0123456789"
var symbols = "!@#$%^&*()-_=+[]{}|;:,.<>?"

func generatePassword(len, useUpper, useDigits, useSymbols) {
    var charset = lowercase
    if (useUpper) { charset = charset + uppercase }
    if (useDigits) { charset = charset + digits }
    if (useSymbols) { charset = charset + symbols }

    var password = ""
    for (var i = 0; i < len; i++) {
        var idx = random.int(0, length(charset) - 1)
        password = password + charset[idx]
    }
    return password
}

func checkStrength(pw) {
    var score = 0
    if (length(pw) >= 8) { score = score + 1 }
    if (length(pw) >= 12) { score = score + 1 }
    if (length(pw) >= 16) { score = score + 1 }

    var hasLower = false
    var hasUpper = false
    var hasDigit = false
    var hasSymbol = false
    foreach (ch in pw) {
        if (str.contains(lowercase, ch)) { hasLower = true }
        if (str.contains(uppercase, ch)) { hasUpper = true }
        if (str.contains(digits, ch)) { hasDigit = true }
        if (str.contains(symbols, ch)) { hasSymbol = true }
    }
    if (hasLower) { score = score + 1 }
    if (hasUpper) { score = score + 1 }
    if (hasDigit) { score = score + 1 }
    if (hasSymbol) { score = score + 1 }

    if (score <= 2) { return "Weak" }
    if (score <= 4) { return "Fair" }
    if (score <= 5) { return "Strong" }
    return "Very Strong"
}

println("=== Password Generator ===")
println("")
println("Options:")
println("  1. Quick password (16 chars, all types)")
println("  2. Custom password")
println("  3. Generate batch (10 passwords)")
println("  4. Check password strength")
println("  5. Passphrase (word-based)")
println("")

var choice = prompt("Choose [1-5]: ")

if (choice == "1") {
    var pw = generatePassword(16, true, true, true)
    println("Password: " + pw)
    println("Strength: " + checkStrength(pw))
}
else if (choice == "2") {
    var len = toNumber(prompt("Length (8-64): "))
    var useUpper = prompt("Uppercase? (y/n): ") == "y"
    var useDigits = prompt("Digits? (y/n): ") == "y"
    var useSymbols = prompt("Symbols? (y/n): ") == "y"
    var pw = generatePassword(len, useUpper, useDigits, useSymbols)
    println("Password: " + pw)
    println("Strength: " + checkStrength(pw))
}
else if (choice == "3") {
    println("--- Batch Passwords ---")
    for (var i = 0; i < 10; i++) {
        var pw = generatePassword(16, true, true, true)
        println("  " + toString(i + 1) + ". " + pw + "  [" + checkStrength(pw) + "]")
    }
}
else if (choice == "4") {
    var pw = prompt("Enter password: ")
    println("Strength: " + checkStrength(pw))
}
else if (choice == "5") {
    var words = ["alpha", "bravo", "charlie", "delta", "echo", "foxtrot", "golf", "hotel", "india", "juliet", "kilo", "lima", "mike", "november", "oscar", "papa", "quebec", "romeo", "sierra", "tango", "uniform", "victor", "whiskey", "xray", "yankee", "zulu"]
    var count = toNumber(prompt("Number of words (4-8): "))
    var phrase = ""
    for (var i = 0; i < count; i++) {
        if (i > 0) { phrase = phrase + "-" }
        phrase = phrase + words[random.int(0, length(words) - 1)]
    }
    phrase = phrase + toString(random.int(10, 99))
    println("Passphrase: " + phrase)
}
