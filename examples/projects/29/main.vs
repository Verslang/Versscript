<settings: commentMode=javascript>
// Project 29: Hash Cracker (Educational)
import crypto
import string as str
import time
import math

println("=== Hash Cracker (Educational) ===")
println("⚠️  This is for educational purposes only.")
println("")
println("Modes:")
println("  1. Dictionary attack")
println("  2. Brute force (short passwords)")
println("  3. Hash a password")
println("  4. Compare two hashes")
println("")

var choice = prompt("Choose [1-4]: ")

if (choice == "1") {
    var targetHash = prompt("Target hash (SHA-256): ")
    var algorithm = "sha256"

    // Common passwords dictionary
    var dictionary = [
        "password", "123456", "password1", "qwerty", "abc123",
        "monkey", "master", "dragon", "111111", "baseball",
        "letmein", "trustno1", "sunshine", "iloveyou", "princess",
        "football", "shadow", "superman", "michael", "admin",
        "welcome", "hello", "charlie", "donald", "ninja",
        "mustang", "access", "batman", "matrix", "whatever",
        "1234", "12345", "123456789", "1234567890", "0000",
        "test", "pass", "root", "server", "guest"
    ]

    println("Trying " + toString(length(dictionary)) + " common passwords...")
    var startTime = time.now()
    var found = false

    foreach (word in dictionary) {
        var hash = crypto.hash(word, algorithm)
        if (hash == targetHash) {
            var elapsed = time.now() - startTime
            println("✅ FOUND: " + word)
            println("Time: " + toString(elapsed) + "ms")
            found = true
            break
        }
    }

    // Try with common variations
    if (!found) {
        println("Trying variations...")
        foreach (word in dictionary) {
            var variations = [
                str.upper(word),
                word + "1",
                word + "123",
                word + "!",
                str.upper(str.slice(word, 0, 1)) + str.slice(word, 1)
            ]
            foreach (v in variations) {
                var hash = crypto.hash(v, algorithm)
                if (hash == targetHash) {
                    println("✅ FOUND: " + v)
                    found = true
                    break
                }
            }
            if (found) { break }
        }
    }

    if (!found) {
        println("❌ Not found in dictionary.")
    }
}
else if (choice == "2") {
    var targetHash = prompt("Target hash (SHA-256): ")
    var charset = "abcdefghijklmnopqrstuvwxyz0123456789"
    var maxLen = toNumber(prompt("Max password length (1-4 recommended): "))

    println("Brute forcing up to " + toString(maxLen) + " characters...")
    var startTime = time.now()
    var found = false
    var attempts = 0

    // Length 1
    for (var a = 0; a < length(charset); a++) {
        var guess = charset[a]
        attempts = attempts + 1
        if (crypto.hash(guess, "sha256") == targetHash) {
            println("✅ FOUND: " + guess + " (in " + toString(attempts) + " attempts)")
            found = true
            break
        }
    }

    // Length 2
    if (!found && maxLen >= 2) {
        for (var a = 0; a < length(charset); a++) {
            for (var b = 0; b < length(charset); b++) {
                var guess = charset[a] + charset[b]
                attempts = attempts + 1
                if (crypto.hash(guess, "sha256") == targetHash) {
                    println("✅ FOUND: " + guess + " (" + toString(attempts) + " attempts)")
                    found = true
                    break
                }
            }
            if (found) { break }
        }
    }

    // Length 3
    if (!found && maxLen >= 3) {
        for (var a = 0; a < length(charset); a++) {
            for (var b = 0; b < length(charset); b++) {
                for (var c = 0; c < length(charset); c++) {
                    var guess = charset[a] + charset[b] + charset[c]
                    attempts = attempts + 1
                    if (crypto.hash(guess, "sha256") == targetHash) {
                        println("✅ FOUND: " + guess + " (" + toString(attempts) + " attempts)")
                        found = true
                        break
                    }
                }
                if (found) { break }
            }
            if (found) { break }
        }
    }

    var elapsed = time.now() - startTime
    if (!found) { println("❌ Not found.") }
    println("Total attempts: " + toString(attempts) + " in " + toString(elapsed) + "ms")
}
else if (choice == "3") {
    var pw = prompt("Password to hash: ")
    println("SHA-256: " + crypto.hash(pw, "sha256"))
    println("MD5:     " + crypto.hash(pw, "md5"))
}
else if (choice == "4") {
    var h1 = prompt("Hash 1: ")
    var h2 = prompt("Hash 2: ")
    println(h1 == h2 ? "✅ Hashes match!" : "❌ Hashes do NOT match.")
}
