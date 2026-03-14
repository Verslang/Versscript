// Hello World in Versscript
// Demonstrates basic language features

// ============================================
// Basic Output
// ============================================
println("Hello, World!")
println("Welcome to Versscript v1.0")
println("")

// ============================================
// Variables
// ============================================
var name = "Versscript"
var version = 1.0
const AUTHOR = "Lonidev"

println("Language: " + name)
println("Version: " + version)
println("Author: " + AUTHOR)
println("")

// ============================================
// Math Operations
// ============================================
var a = 42
var b = 13
println("Math Operations:")
println("  " + a + " + " + b + " = " + (a + b))
println("  " + a + " - " + b + " = " + (a - b))
println("  " + a + " * " + b + " = " + (a * b))
println("  " + a + " / " + b + " = " + (a / b))
println("  " + a + " % " + b + " = " + (a % b))
println("  " + a + " ** 2 = " + (a ** 2))
println("")

// ============================================
// String Operations
// ============================================
var greeting = "hello, versscript world!"
println("String Operations:")
println("  Original: " + greeting)
println("  Upper: " + greeting.toUpperCase())
println("  Length: " + greeting.length())
println("  Contains 'versscript': " + greeting.contains("versscript"))
println("  Replace: " + greeting.replace("hello", "Hi"))
println("")

// ============================================
// Arrays
// ============================================
var fruits = ["apple", "banana", "cherry", "date"]
println("Array Operations:")
println("  Fruits: " + fruits.join(", "))
println("  Count: " + fruits.length())
fruits.push("elderberry")
println("  After push: " + fruits.join(", "))
println("  First: " + fruits[0])
println("  Last: " + fruits[fruits.length() - 1])
println("")

// ============================================
// Conditionals
// ============================================
var score = 85
print("Grade: ")
if (score >= 90) {
    println("A")
} else if (score >= 80) {
    println("B")  
} else if (score >= 70) {
    println("C")
} else {
    println("F")
}
println("")

// ============================================
// Loops  
// ============================================
println("For Loop (1-5):")
for (var i = 1; i <= 5; i = i + 1) {
    print("  " + i)
}
println("")

println("While Loop Countdown:")
var count = 5
while (count > 0) {
    print("  " + count)
    count = count - 1
}
println("")
println("")

// ============================================
// Functions
// ============================================
func fibonacci(n) {
    if (n <= 1) return n
    return fibonacci(n - 1) + fibonacci(n - 2)
}

func factorial(n) {
    if (n <= 1) return 1
    return n * factorial(n - 1)
}

println("Functions:")
println("  fibonacci(10) = " + fibonacci(10))
println("  factorial(10) = " + factorial(10))
println("")

// ============================================
// Objects
// ============================================
var person = {
    name: "Alice",
    age: 30,
    greet: func() {
        return "Hi, I'm " + this.name + " and I'm " + this.age + " years old"
    }
}
println("Object: " + person.name + ", age " + person.age)
println("")

// ============================================
// HashMaps
// ============================================
var config = HashMap()
config.set("theme", "dark")
config.set("language", "en")
config.set("fontSize", 14)
println("HashMap:")
println("  Theme: " + config.get("theme"))
println("  Size: " + config.size())
println("")

// ============================================
// Error Handling
// ============================================
println("Error Handling:")
try {
    var result = 10 / 0
    println("  Result: " + result)
} catch (e) {
    println("  Caught error: " + e)
}
println("")

// ============================================
// Classes
// ============================================
class Animal {
    func constructor(name, sound) {
        this.name = name
        this.sound = sound
    }
    
    func speak() {
        return this.name + " says " + this.sound + "!"
    }
}

class Dog extends Animal {
    func constructor(name) {
        super.constructor(name, "Woof")
        this.tricks = []
    }
    
    func learn(trick) {
        this.tricks.push(trick)
    }
    
    func showTricks() {
        return this.name + " knows: " + this.tricks.join(", ")
    }
}

var dog = new Dog("Rex")
println("Classes:")
println("  " + dog.speak())
dog.learn("sit")
dog.learn("shake")
dog.learn("roll over")
println("  " + dog.showTricks())
println("")

// ============================================
// Lambda Functions  
// ============================================
var numbers = [5, 2, 8, 1, 9, 3, 7, 4, 6]
var doubled = numbers.map(func(x) { return x * 2 })
var evens = numbers.filter(func(x) { return x % 2 == 0 })
var sum = numbers.reduce(func(acc, x) { return acc + x }, 0)

println("Lambda/Functional:")
println("  Numbers: " + numbers.join(", "))
println("  Doubled: " + doubled.join(", "))
println("  Evens: " + evens.join(", "))
println("  Sum: " + sum)
println("")

println("=== Versscript Demo Complete ===")
