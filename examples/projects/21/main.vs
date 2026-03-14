<settings: commentMode=javascript>
// Project 21: Quiz App (GUI)
import window
import json
import file
import math
import random

var questions = [
    { q: "What keyword declares a variable in Versscript?", options: ["let", "var", "dim", "def"], answer: 1 },
    { q: "Which module handles HTTP servers?", options: ["http", "server", "web", "net"], answer: 1 },
    { q: "What is the output of: typeof(42)?", options: ["int", "number", "integer", "float"], answer: 1 },
    { q: "Which loop runs forever until break?", options: ["while(true)", "forever", "loop", "repeat"], answer: 1 },
    { q: "How do you import a module?", options: ["require()", "import", "include", "use"], answer: 1 },
    { q: "What does crypto.uuid() return?", options: ["Random number", "Hash", "UUID string", "Encryption key"], answer: 2 },
    { q: "Which comment style does Versscript use by default?", options: ["//", "#", "-- ", "/* */"], answer: 1 },
    { q: "What does the 'func' keyword do?", options: ["Declares variable", "Defines function", "Imports module", "Creates class"], answer: 1 },
    { q: "Which module provides file.read()?", options: ["io", "fs", "file", "disk"], answer: 2 },
    { q: "What is <settings:> used for?", options: ["Comments", "Imports", "Script configuration", "Variable types"], answer: 2 }
]

var score = 0
var current = 0
var shuffled = questions

// Shuffle
for (var i = length(shuffled) - 1; i > 0; i--) {
    var j = random.int(0, i)
    var temp = shuffled[i]
    shuffled[i] = shuffled[j]
    shuffled[j] = temp
}

func showQuestion() {
    if (current >= length(shuffled)) {
        window.setText("question", "Quiz Complete!")
        window.setText("options", "Score: " + toString(score) + "/" + toString(length(shuffled)) + " (" + toString(math.round(score / length(shuffled) * 100)) + "%)")
        window.setText("feedback", score >= 7 ? "Excellent! 🎉" : score >= 5 ? "Good job! 👍" : "Keep studying! 📚")
        return null
    }
    var q = shuffled[current]
    window.setText("question", "Q" + toString(current + 1) + ": " + q.q)
    var optText = ""
    for (var i = 0; i < length(q.options); i++) {
        optText = optText + toString(i + 1) + ". " + q.options[i] + "\n"
    }
    window.setText("options", optText)
    window.setText("feedback", "")
    window.setText("progress", toString(current + 1) + "/" + toString(length(shuffled)) + "  Score: " + toString(score))
}

func checkAnswer(choice) {
    var q = shuffled[current]
    if (choice == q.answer) {
        score = score + 1
        window.setText("feedback", "✅ Correct!")
    } else {
        window.setText("feedback", "❌ Wrong! Answer: " + q.options[q.answer])
    }
    current = current + 1
    // Show next question after brief delay
    time.sleep(1500)
    showQuestion()
}

window.create("Versscript Quiz", 500, 400)
window.addText("progress", "1/" + toString(length(shuffled)), 20, 20)
window.addText("question", "", 20, 60)
window.addText("options", "", 20, 120)
window.addButton("btn1", "1", 20, 280, func() { checkAnswer(0) })
window.addButton("btn2", "2", 120, 280, func() { checkAnswer(1) })
window.addButton("btn3", "3", 220, 280, func() { checkAnswer(2) })
window.addButton("btn4", "4", 320, 280, func() { checkAnswer(3) })
window.addText("feedback", "", 20, 340)

showQuestion()
window.show()
