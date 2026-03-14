<settings: commentMode=javascript>
// Project 18: CSV Processor
import file
import string as str
import json
import math

func parseCSV(content) {
    var lines = str.split(content, "\n")
    var headers = str.split(str.trim(lines[0]), ",")
    var rows = []
    for (var i = 1; i < length(lines); i++) {
        var line = str.trim(lines[i])
        if (line == "") { continue }
        var values = str.split(line, ",")
        var row = {}
        for (var j = 0; j < length(headers); j++) {
            row[str.trim(headers[j])] = str.trim(values[j])
        }
        rows = rows.concat([row])
    }
    return { headers: headers, rows: rows }
}

func toCSV(headers, rows) {
    var output = str.join(headers, ",") + "\n"
    foreach (row in rows) {
        var vals = []
        foreach (h in headers) {
            vals = vals.concat([toString(row[h])])
        }
        output = output + str.join(vals, ",") + "\n"
    }
    return output
}

func printTable(headers, rows) {
    // Calculate column widths
    var widths = []
    foreach (h in headers) { widths = widths.concat([length(h)]) }
    foreach (row in rows) {
        for (var i = 0; i < length(headers); i++) {
            var val = toString(row[headers[i]])
            if (length(val) > widths[i]) { widths[i] = length(val) }
        }
    }

    // Print header
    var headerLine = "  "
    var separator = "  "
    for (var i = 0; i < length(headers); i++) {
        headerLine = headerLine + string.padEnd(headers[i], widths[i] + 2)
        separator = separator + str.repeat("-", widths[i] + 2)
    }
    println(headerLine)
    println(separator)

    // Print rows
    foreach (row in rows) {
        var line = "  "
        for (var i = 0; i < length(headers); i++) {
            line = line + string.padEnd(toString(row[headers[i]]), widths[i] + 2)
        }
        println(line)
    }
}

// Demo data
var demoCSV = "name,age,city,salary\nAlice,30,New York,75000\nBob,25,London,62000\nCharlie,35,Tokyo,85000\nDiana,28,Paris,70000\nEve,32,Berlin,78000\nFrank,40,Sydney,92000\nGrace,27,Toronto,65000"

println("=== CSV Processor ===")
println("  1. Load CSV file")
println("  2. Use demo data")
var choice = prompt("Choose: ")

var data = null
if (choice == "1") {
    var filePath = prompt("CSV file path: ")
    data = parseCSV(file.read(filePath))
} else {
    data = parseCSV(demoCSV)
}

println("")
println("Loaded " + toString(length(data.rows)) + " rows, " + toString(length(data.headers)) + " columns")
println("Columns: " + str.join(data.headers, ", "))
println("")

forever {
    println("Commands: show, sort <col>, filter <col> <val>, stats <col>, add, export, exit")
    var input = prompt("csv> ")
    var parts = str.split(input, " ")
    var cmd = parts[0]

    if (cmd == "exit") { break }
    else if (cmd == "show") {
        printTable(data.headers, data.rows)
    }
    else if (cmd == "sort") {
        var col = parts[1]
        // Simple bubble sort
        var sorted = data.rows
        for (var i = 0; i < length(sorted) - 1; i++) {
            for (var j = 0; j < length(sorted) - i - 1; j++) {
                if (toString(sorted[j][col]) > toString(sorted[j + 1][col])) {
                    var temp = sorted[j]
                    sorted[j] = sorted[j + 1]
                    sorted[j + 1] = temp
                }
            }
        }
        data.rows = sorted
        println("Sorted by " + col)
        printTable(data.headers, data.rows)
    }
    else if (cmd == "filter") {
        var col = parts[1]
        var val = parts[2]
        var filtered = []
        foreach (row in data.rows) {
            if (str.contains(toString(row[col]), val)) {
                filtered = filtered.concat([row])
            }
        }
        println("Found " + toString(length(filtered)) + " matching rows:")
        printTable(data.headers, filtered)
    }
    else if (cmd == "stats") {
        var col = parts[1]
        var nums = []
        foreach (row in data.rows) {
            var val = toNumber(row[col])
            if (!isNaN(val)) { nums = nums.concat([val]) }
        }
        if (length(nums) == 0) { println("No numeric values in column " + col) }
        else {
            var sum = 0
            var min = nums[0]
            var max = nums[0]
            foreach (n in nums) {
                sum = sum + n
                if (n < min) { min = n }
                if (n > max) { max = n }
            }
            println("  Count: " + toString(length(nums)))
            println("  Sum:   " + toString(sum))
            println("  Mean:  " + toString(math.round(sum / length(nums))))
            println("  Min:   " + toString(min))
            println("  Max:   " + toString(max))
        }
    }
    else if (cmd == "add") {
        var row = {}
        foreach (h in data.headers) {
            row[h] = prompt("  " + h + ": ")
        }
        data.rows = data.rows.concat([row])
        println("Row added.")
    }
    else if (cmd == "export") {
        var outPath = prompt("Output file: ")
        file.write(outPath, toCSV(data.headers, data.rows))
        println("Exported to " + outPath)
    }
}
