<settings: commentMode=javascript>
// Project 32: Color Palette Generator
import math
import random
import string as str

func hslToRgb(h, s, l) {
    var c = (1 - math.abs(2 * l - 1)) * s
    var x = c * (1 - math.abs(((h / 60) % 2) - 1))
    var m = l - c / 2
    var r = 0; var g = 0; var b = 0
    if (h < 60) { r = c; g = x }
    else if (h < 120) { r = x; g = c }
    else if (h < 180) { g = c; b = x }
    else if (h < 240) { g = x; b = c }
    else if (h < 300) { r = x; b = c }
    else { r = c; b = x }
    return {
        r: math.round((r + m) * 255),
        g: math.round((g + m) * 255),
        b: math.round((b + m) * 255)
    }
}

func rgbToHex(r, g, b) {
    func toHex(n) {
        var chars = "0123456789abcdef"
        return chars[math.floor(n / 16)] + chars[n % 16]
    }
    return "#" + toHex(r) + toHex(g) + toHex(b)
}

func showColor(hex, name) {
    println("  " + string.padEnd(hex, 10) + string.padEnd(name, 20))
}

println("=== Color Palette Generator ===")
println("")
println("Schemes:")
println("  1. Complementary (2 colors)")
println("  2. Analogous (5 colors)")
println("  3. Triadic (3 colors)")
println("  4. Monochromatic (5 shades)")
println("  5. Random palette (5 colors)")
println("  6. Warm palette")
println("  7. Cool palette")
println("")

var choice = prompt("Choose [1-7]: ")
var baseHue = random.int(0, 359)

println("\nBase hue: " + toString(baseHue) + "°\n")

if (choice == "1") {
    var c1 = hslToRgb(baseHue, 0.7, 0.5)
    var c2 = hslToRgb((baseHue + 180) % 360, 0.7, 0.5)
    showColor(rgbToHex(c1.r, c1.g, c1.b), "Primary")
    showColor(rgbToHex(c2.r, c2.g, c2.b), "Complement")
}
else if (choice == "2") {
    for (var i = -2; i <= 2; i++) {
        var hue = (baseHue + i * 30 + 360) % 360
        var c = hslToRgb(hue, 0.65, 0.5)
        showColor(rgbToHex(c.r, c.g, c.b), "Hue " + toString(hue) + "°")
    }
}
else if (choice == "3") {
    for (var i = 0; i < 3; i++) {
        var hue = (baseHue + i * 120) % 360
        var c = hslToRgb(hue, 0.7, 0.5)
        showColor(rgbToHex(c.r, c.g, c.b), "Triad " + toString(i + 1))
    }
}
else if (choice == "4") {
    for (var i = 0; i < 5; i++) {
        var lightness = 0.2 + i * 0.15
        var c = hslToRgb(baseHue, 0.6, lightness)
        showColor(rgbToHex(c.r, c.g, c.b), toString(math.round(lightness * 100)) + "% lightness")
    }
}
else if (choice == "5") {
    for (var i = 0; i < 5; i++) {
        var hue = random.int(0, 359)
        var sat = 0.5 + random.int(0, 30) / 100
        var lit = 0.4 + random.int(0, 20) / 100
        var c = hslToRgb(hue, sat, lit)
        showColor(rgbToHex(c.r, c.g, c.b), "Random " + toString(i + 1))
    }
}
else if (choice == "6") {
    var warmHues = [0, 15, 30, 45, 60]
    foreach (h in warmHues) {
        var c = hslToRgb(h, 0.7, 0.5)
        showColor(rgbToHex(c.r, c.g, c.b), "Warm " + toString(h) + "°")
    }
}
else if (choice == "7") {
    var coolHues = [180, 200, 220, 240, 260]
    foreach (h in coolHues) {
        var c = hslToRgb(h, 0.65, 0.5)
        showColor(rgbToHex(c.r, c.g, c.b), "Cool " + toString(h) + "°")
    }
}

println("\nCSS Variables:")
println(":root {")
println("  --primary: " + rgbToHex(hslToRgb(baseHue, 0.7, 0.5).r, hslToRgb(baseHue, 0.7, 0.5).g, hslToRgb(baseHue, 0.7, 0.5).b) + ";")
println("}")
