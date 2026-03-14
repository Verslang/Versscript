<settings: commentMode=javascript>
// Project 20: Unit Converter
import math
import string as str

var conversions = {
    length: {
        units: ["m", "km", "cm", "mm", "mi", "yd", "ft", "in"],
        toBase: {
            m: 1, km: 1000, cm: 0.01, mm: 0.001,
            mi: 1609.344, yd: 0.9144, ft: 0.3048, in: 0.0254
        }
    },
    weight: {
        units: ["kg", "g", "mg", "lb", "oz", "ton"],
        toBase: {
            kg: 1, g: 0.001, mg: 0.000001,
            lb: 0.453592, oz: 0.0283495, ton: 907.185
        }
    },
    temperature: {
        units: ["C", "F", "K"],
        special: true
    },
    volume: {
        units: ["L", "mL", "gal", "qt", "cup", "floz"],
        toBase: {
            L: 1, mL: 0.001, gal: 3.78541,
            qt: 0.946353, cup: 0.236588, floz: 0.0295735
        }
    },
    speed: {
        units: ["ms", "kmh", "mph", "knot"],
        toBase: { ms: 1, kmh: 0.277778, mph: 0.44704, knot: 0.514444 }
    },
    data: {
        units: ["B", "KB", "MB", "GB", "TB"],
        toBase: { B: 1, KB: 1024, MB: 1048576, GB: 1073741824, TB: 1099511627776 }
    }
}

func convertTemp(value, from, to) {
    // Convert to Celsius first
    var celsius = value
    if (from == "F") { celsius = (value - 32) * 5 / 9 }
    if (from == "K") { celsius = value - 273.15 }

    // Convert from Celsius to target
    if (to == "C") { return celsius }
    if (to == "F") { return celsius * 9 / 5 + 32 }
    if (to == "K") { return celsius + 273.15 }
    return celsius
}

func convert(category, value, from, to) {
    var cat = conversions[category]
    if (cat.special) {
        return convertTemp(value, from, to)
    }
    var baseValue = value * cat.toBase[from]
    return baseValue / cat.toBase[to]
}

func roundTo(num, places) {
    var factor = math.pow(10, places)
    return math.round(num * factor) / factor
}

println("=== Unit Converter ===")
println("")
println("Categories:")
println("  1. Length    (m, km, cm, mm, mi, yd, ft, in)")
println("  2. Weight    (kg, g, mg, lb, oz, ton)")
println("  3. Temperature (C, F, K)")
println("  4. Volume    (L, mL, gal, qt, cup, floz)")
println("  5. Speed     (ms, kmh, mph, knot)")
println("  6. Data      (B, KB, MB, GB, TB)")
println("")

var categories = ["length", "weight", "temperature", "volume", "speed", "data"]

forever {
    var catChoice = prompt("Category [1-6] (or 'exit'): ")
    if (catChoice == "exit") { break }

    var catIdx = toNumber(catChoice) - 1
    var category = categories[catIdx]
    var cat = conversions[category]

    println("Units: " + str.join(cat.units, ", "))

    var value = toNumber(prompt("Value: "))
    var from = prompt("From unit: ")
    var to = prompt("To unit: ")

    var result = convert(category, value, from, to)
    println("")
    println("  " + toString(value) + " " + from + " = " + toString(roundTo(result, 6)) + " " + to)
    println("")

    // Show all conversions
    println("  All conversions from " + toString(value) + " " + from + ":")
    foreach (unit in cat.units) {
        if (unit != from) {
            var r = convert(category, value, from, unit)
            println("    → " + toString(roundTo(r, 4)) + " " + unit)
        }
    }
    println("")
}
