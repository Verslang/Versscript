// Test let keyword (TypeScript-style alias for var)
let name = "Alice"
let age = 30
print(name + " is " + age + " years old\n")

// Test const still works
const PI = 3.14159
print("PI = " + PI + "\n")

// Test let with different types
let items = [1, 2, 3]
print("Items: " + items + "\n")

let active = true
print("Active: " + active + "\n")

// Test enum declaration
enum Color {
    Red,
    Green,
    Blue
}

print("Red = " + Color.Red + "\n")
print("Green = " + Color.Green + "\n")
print("Blue = " + Color.Blue + "\n")

// Test enum with custom values
enum HttpStatus {
    OK = 200,
    NotFound = 404,
    ServerError = 500
}

print("OK = " + HttpStatus.OK + "\n")
print("NotFound = " + HttpStatus.NotFound + "\n")
print("ServerError = " + HttpStatus.ServerError + "\n")

// Test enum with string values
enum Direction {
    Up = "UP",
    Down = "DOWN",
    Left = "LEFT",
    Right = "RIGHT"
}

print("Up = " + Direction.Up + "\n")
print("Down = " + Direction.Down + "\n")

// Test enum used in conditions
let status = HttpStatus.NotFound
if status == 404
    print("Page not found!\n")

// Test enum used in switch
switch Direction.Left {
    case "LEFT":
        print("Going left!\n")
        break
    default:
        print("Other direction\n")
}

print("All new features test passed!\n")
