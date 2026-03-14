// ===================================
// Custom Module Definitions in Versscript
// ===================================
// Two ways to define custom modules:
//   1. module keyword (inline module blocks)
//   2. define module (type system with interfaces)

// ─── 1. Module Block Syntax ───
// Define custom modules inline with: module name { ... }

module MathUtils {
    var PI = 3.14159265
    var E = 2.71828182

    func circleArea(radius) {
        return PI * radius * radius
    }

    func factorial(n) {
        if (n <= 1) {
            return 1
        }
        return n * factorial(n - 1)
    }

    func clamp(value, minVal, maxVal) {
        if (value < minVal) { return minVal }
        if (value > maxVal) { return maxVal }
        return value
    }
}

// Use it like any imported module
println("=== Module Block Demo ===")
println("PI: " + toString(MathUtils.PI))
println("Circle area (r=5): " + toString(MathUtils.circleArea(5)))
println("Factorial 6: " + toString(MathUtils.factorial(6)))
println("Clamp 15 to [0,10]: " + toString(MathUtils.clamp(15, 0, 10)))
println("")

// ─── Nested modules ───
module Game {
    var title = "My Game"

    module Physics {
        var gravity = 9.81

        func fall(time) {
            return 0.5 * gravity * time * time
        }
    }

    module Score {
        var highScore = 0

        func update(points) {
            if (points > highScore) {
                highScore = points
            }
            return highScore
        }
    }
}

println("=== Nested Modules ===")
println("Game: " + Game.title)
println("Gravity: " + toString(Game.Physics.gravity))
println("Fall distance (3s): " + toString(Game.Physics.fall(3)))
println("")

// ─── 2. Define Module (Type System) ───
import define

println("=== Type Definitions ===")

// Define a Point type (template format — values are defaults)
define.type("Point", { x: 0, y: 0 })

// Define a Player type (schema format with field types)
define.type("Player", {
    fields: {
        name: "string",
        health: "int",
        score: "int",
        level: "int"
    }
})

// Create instances
var p1 = define.create("Point", { x: 10, y: 20 })
var p2 = define.create("Point", { x: 5, y: -3 })

println("Point 1: (" + toString(p1.x) + ", " + toString(p1.y) + ")")
println("Point 2: (" + toString(p2.x) + ", " + toString(p2.y) + ")")
println("Type of p1: " + define.typeof(p1))
println("Is p1 a Point? " + toString(define.is(p1, "Point")))
println("Is p1 a string? " + toString(define.is(p1, "string")))
println("")

// Player instances
var hero = define.create("Player", { name: "Hero", health: 150, level: 5 })
println("Player: " + hero.name + " (HP: " + toString(hero.health) + ", Lv: " + toString(hero.level) + ")")
println("")

// ─── Interfaces ───
println("=== Interfaces ===")

// Define an interface (uses methods object format)
define.interface("Drawable", {
    methods: {
        draw: {},
        getColor: {}
    }
})

// An object that implements the interface
var circle = {
    x: 0,
    y: 0,
    radius: 10,
    draw: func() { println("Drawing circle") },
    getColor: func() { return "red" }
}

// An object that doesn't
var point = { x: 5, y: 10 }

println("Circle implements Drawable? " + toString(define.implements(circle, "Drawable")))
println("Point implements Drawable? " + toString(define.implements(point, "Drawable")))
println("")

// ─── Type Introspection ───
println("=== Type Introspection ===")
var all = define.listAll()
println("Registered types: " + toString(all.types))
println("Point fields: " + toString(define.keys("Point")))
println("Player fields: " + toString(define.keys("Player")))
println("")

// typeof for primitives
println("typeof 42: " + define.typeof(42))
println("typeof 3.14: " + define.typeof(3.14))
println("typeof 'hello': " + define.typeof("hello"))
println("typeof true: " + define.typeof(true))
println("typeof [1,2]: " + define.typeof([1, 2]))
println("")

// ─── Validate ───
println("=== Validation ===")
var validPoint = { x: 10, y: 20 }
var invalidPoint = { x: 10 }
println("Valid point? " + toString(define.validate(validPoint, "Point")))
println("Invalid point? " + toString(define.validate(invalidPoint, "Point")))
