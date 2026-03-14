<settings: commentMode=javascript>
// Project 37: Student Grade System
import file
import json
import math
import string as str

var dataFile = "grades.json"
var students = []

func loadData() {
    if (file.exists(dataFile)) {
        students = json.parse(file.read(dataFile))
    }
}

func saveData() {
    file.write(dataFile, json.stringify(students, 2))
}

func findStudent(name) {
    foreach (s in students) {
        if (str.lower(s.name) == str.lower(name)) { return s }
    }
    return null
}

func calcAverage(grades) {
    if (length(grades) == 0) { return 0 }
    var sum = 0
    foreach (g in grades) { sum = sum + g.score }
    return math.round(sum / length(grades) * 100) / 100
}

func getLetterGrade(avg) {
    if (avg >= 93) { return "A" }
    if (avg >= 90) { return "A-" }
    if (avg >= 87) { return "B+" }
    if (avg >= 83) { return "B" }
    if (avg >= 80) { return "B-" }
    if (avg >= 77) { return "C+" }
    if (avg >= 73) { return "C" }
    if (avg >= 70) { return "C-" }
    if (avg >= 67) { return "D+" }
    if (avg >= 60) { return "D" }
    return "F"
}

func getGPA(letter) {
    if (letter == "A") { return 4.0 }
    if (letter == "A-") { return 3.7 }
    if (letter == "B+") { return 3.3 }
    if (letter == "B") { return 3.0 }
    if (letter == "B-") { return 2.7 }
    if (letter == "C+") { return 2.3 }
    if (letter == "C") { return 2.0 }
    if (letter == "C-") { return 1.7 }
    if (letter == "D+") { return 1.3 }
    if (letter == "D") { return 1.0 }
    return 0.0
}

func printBar(value, max, width) {
    var filled = math.floor(value / max * width)
    var bar = str.repeat("█", filled) + str.repeat("░", width - filled)
    return bar
}

loadData()
println("╔═══════════════════════════════╗")
println("║    Student Grade System       ║")
println("╚═══════════════════════════════╝")

forever {
    var input = prompt("\ngrades> ")
    var parts = str.split(input, " ")
    var cmd = parts[0]

    if (cmd == "exit") { break }
    else if (cmd == "add") {
        var name = prompt("Student name: ")
        students = students.concat([{ name: name, grades: [] }])
        saveData()
        println("Added student: " + name)
    }
    else if (cmd == "grade") {
        var name = prompt("Student name: ")
        var student = findStudent(name)
        if (student == null) { println("Student not found."); continue }
        var subject = prompt("Subject: ")
        var score = toNumber(prompt("Score (0-100): "))
        student.grades = student.grades.concat([{ subject: subject, score: score }])
        saveData()
        println("Recorded: " + subject + " = " + toString(score))
    }
    else if (cmd == "report") {
        var name = prompt("Student name: ")
        var student = findStudent(name)
        if (student == null) { println("Student not found."); continue }
        var avg = calcAverage(student.grades)
        var letter = getLetterGrade(avg)
        var gpa = getGPA(letter)
        println("\n┌─ Report Card: " + student.name + " ─┐")
        println("│")
        foreach (g in student.grades) {
            var bar = printBar(g.score, 100, 20)
            println("│  " + string.padEnd(g.subject, 15) + toString(g.score) + "%  " + bar)
        }
        println("│")
        println("│  Average:  " + toString(avg) + "%")
        println("│  Grade:    " + letter)
        println("│  GPA:      " + toString(gpa))
        println("└─────────────────────────┘")
    }
    else if (cmd == "list") {
        println("\n  " + string.padEnd("Name", 20) + string.padEnd("Grades", 8) + string.padEnd("Avg", 10) + "Grade")
        println("  " + str.repeat("─", 50))
        foreach (s in students) {
            var avg = calcAverage(s.grades)
            var letter = getLetterGrade(avg)
            println("  " + string.padEnd(s.name, 20) + string.padEnd(toString(length(s.grades)), 8) + string.padEnd(toString(avg) + "%", 10) + letter)
        }
    }
    else if (cmd == "top") {
        var ranked = students.map(func(s) {
            return { name: s.name, avg: calcAverage(s.grades) }
        })
        // Simple sort (bubble)
        for (var i = 0; i < length(ranked); i++) {
            for (var j = i + 1; j < length(ranked); j++) {
                if (ranked[j].avg > ranked[i].avg) {
                    var temp = ranked[i]
                    ranked[i] = ranked[j]
                    ranked[j] = temp
                }
            }
        }
        println("\n  Leaderboard:")
        for (var i = 0; i < length(ranked); i++) {
            var medal = ""
            if (i == 0) { medal = " [1st]" }
            else if (i == 1) { medal = " [2nd]" }
            else if (i == 2) { medal = " [3rd]" }
            println("  " + toString(i + 1) + ". " + string.padEnd(ranked[i].name, 20) + toString(ranked[i].avg) + "%" + medal)
        }
    }
    else if (cmd == "stats") {
        var allScores = []
        foreach (s in students) {
            foreach (g in s.grades) {
                allScores = allScores.concat([g.score])
            }
        }
        if (length(allScores) == 0) { println("No grades recorded."); continue }
        var sum = 0
        var min = 100
        var max = 0
        foreach (score in allScores) {
            sum = sum + score
            if (score < min) { min = score }
            if (score > max) { max = score }
        }
        var avg = math.round(sum / length(allScores) * 100) / 100
        println("\n  Class Statistics:")
        println("  Students:     " + toString(length(students)))
        println("  Total Grades: " + toString(length(allScores)))
        println("  Class Avg:    " + toString(avg) + "%")
        println("  Highest:      " + toString(max) + "%")
        println("  Lowest:       " + toString(min) + "%")
    }
    else if (cmd == "remove") {
        var name = prompt("Student name: ")
        students = students.filter(func(s) { return str.lower(s.name) != str.lower(name) })
        saveData()
        println("Removed: " + name)
    }
    else if (cmd == "help") {
        println("  add      Add a new student")
        println("  grade    Record a grade for a student")
        println("  report   View student report card")
        println("  list     List all students with averages")
        println("  top      Show leaderboard")
        println("  stats    Class-wide statistics")
        println("  remove   Remove a student")
    }
}
