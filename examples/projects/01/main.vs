§ Project 01: Hello World & Basics
§ Learn variables, functions, and I/O

§ 1. Variables
var name = input("What's your name? ")
var age = toInt(input("How old are you? "))

§ 2. Output
println("Hello, " + name + "!")
println("You are " + toString(age) + " years old.")

§ 3. Conditionals
if (age >= 18) {
    println("You're an adult!")
} else {
    println("You're " + toString(18 - age) + " years away from adulthood.")
}

§ 4. Functions
func greet(person, greeting) {
    return greeting + ", " + person + "!"
}

println(greet(name, "Welcome"))

§ 5. Arrays
var hobbies = ["coding", "gaming", "reading"]
println("My hobbies:")
foreach (hobby in hobbies) {
    println("  - " + hobby)
}

§ 6. Objects
var profile = {
    name: name,
    age: age,
    language: "Versscript"
}
println("Profile: " + toString(profile))

§ 7. Loops
for (var i = 1; i <= 5; i = i + 1) {
    println("Count: " + toString(i))
}

§ 8. Constants
const PI = 3.14159
println("PI = " + toString(PI))
