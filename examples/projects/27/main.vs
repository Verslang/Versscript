<settings: commentMode=javascript>
// Project 27: Morse Code Translator
import string as str

var charToMorse = {
    A: ".-", B: "-...", C: "-.-.", D: "-..", E: ".", F: "..-.",
    G: "--.", H: "....", I: "..", J: ".---", K: "-.-", L: ".-..",
    M: "--", N: "-.", O: "---", P: ".--.", Q: "--.-", R: ".-.",
    S: "...", T: "-", U: "..-", V: "...-", W: ".--", X: "-..-",
    Y: "-.--", Z: "--..",
    "0": "-----", "1": ".----", "2": "..---", "3": "...--", "4": "....-",
    "5": ".....", "6": "-....", "7": "--...", "8": "---..", "9": "----.",
    " ": "/", ".": ".-.-.-", ",": "--..--", "?": "..--..", "!": "-.-.--"
}

// Build reverse map
var morseToChar = {}
var keys = object.keys(charToMorse)
foreach (k in keys) {
    morseToChar[charToMorse[k]] = k
}

func textToMorse(text) {
    var upper = str.upper(text)
    var result = ""
    foreach (ch in upper) {
        if (charToMorse[ch] != null) {
            if (result != "") { result = result + " " }
            result = result + charToMorse[ch]
        }
    }
    return result
}

func morseToText(morse) {
    var words = str.split(morse, " / ")
    var result = ""
    foreach (word in words) {
        var letters = str.split(str.trim(word), " ")
        foreach (code in letters) {
            if (morseToChar[code] != null) {
                result = result + morseToChar[code]
            }
        }
        result = result + " "
    }
    return str.trim(result)
}

func visualize(morse) {
    var output = ""
    foreach (ch in morse) {
        if (ch == ".") { output = output + "● " }
        else if (ch == "-") { output = output + "▬▬ " }
        else if (ch == " ") { output = output + "  " }
        else if (ch == "/") { output = output + " ┃ " }
    }
    return output
}

println("=== Morse Code Translator ===")
println("")
println("  1. Text → Morse")
println("  2. Morse → Text")
println("  3. Interactive mode")
println("  4. Reference chart")
println("")

var choice = prompt("Choose [1-4]: ")

if (choice == "1") {
    var text = prompt("Enter text: ")
    var morse = textToMorse(text)
    println("Morse:  " + morse)
    println("Visual: " + visualize(morse))
}
else if (choice == "2") {
    var morse = prompt("Enter morse (spaces between letters, / between words): ")
    println("Text: " + morseToText(morse))
}
else if (choice == "3") {
    println("Type text or morse code. Type 'exit' to quit.")
    forever {
        var input = prompt(">> ")
        if (input == "exit") { break }
        // Auto-detect: if contains dots/dashes, decode as morse
        if (str.contains(input, ".") || str.contains(input, "-")) {
            println("   → " + morseToText(input))
        } else {
            var morse = textToMorse(input)
            println("   → " + morse)
            println("     " + visualize(morse))
        }
    }
}
else if (choice == "4") {
    println("\nMorse Code Reference:")
    println(str.repeat("-", 40))
    foreach (k in keys) {
        println("  " + string.padEnd(k, 4) + charToMorse[k])
    }
}
