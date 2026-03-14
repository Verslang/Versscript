// Classes Example - Versscript
// Demonstrates OOP features: classes, inheritance, methods

println("=== Versscript Classes Example ===")
println("")

// ============================================
// Basic Class
// ============================================
class Shape {
    func constructor(type) {
        this.type = type
    }
    
    func describe() {
        return "I am a " + this.type
    }
}

var shape = new Shape("shape")
println("Basic Class:")
println("  " + shape.describe())
println("")

// ============================================
// Inheritance
// ============================================
class Circle extends Shape {
    func constructor(radius) {
        super.constructor("circle")
        this.radius = radius
    }
    
    func area() {
        return 3.14159 * this.radius * this.radius
    }
    
    func circumference() {
        return 2 * 3.14159 * this.radius
    }
    
    func describe() {
        return "Circle with radius " + this.radius
    }
}

class Rectangle extends Shape {
    func constructor(width, height) {
        super.constructor("rectangle")
        this.width = width
        this.height = height
    }
    
    func area() {
        return this.width * this.height
    }
    
    func perimeter() {
        return 2 * (this.width + this.height)
    }
    
    func describe() {
        return "Rectangle " + this.width + "x" + this.height
    }
}

var circle = new Circle(5)
var rect = new Rectangle(4, 6)

println("Inheritance:")
println("  " + circle.describe())
println("  Area: " + circle.area())
println("  Circumference: " + circle.circumference())
println("")
println("  " + rect.describe())
println("  Area: " + rect.area())
println("  Perimeter: " + rect.perimeter())
println("")

// ============================================
// Complex Class with Methods
// ============================================
class TodoList {
    func constructor(name) {
        this.name = name
        this.items = []
    }
    
    func add(task) {
        this.items.push({
            task: task,
            done: false
        })
    }
    
    func complete(index) {
        if (index >= 0 and index < this.items.length()) {
            this.items[index].done = true
        }
    }
    
    func count() {
        return this.items.length()
    }
    
    func summary() {
        var done = 0
        for (var i = 0; i < this.items.length(); i = i + 1) {
            if (this.items[i].done) {
                done = done + 1
            }
        }
        return this.name + ": " + done + "/" + this.count() + " completed"
    }
}

var todo = new TodoList("My Tasks")
todo.add("Learn Versscript")
todo.add("Build a project")
todo.add("Write documentation")
todo.complete(0)

println("Complex Class:")
println("  " + todo.summary())
println("  Total items: " + todo.count())
println("")

println("=== Classes Demo Complete ===")
