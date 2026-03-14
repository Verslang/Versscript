# Project 01: Hello World & Basics

## What You'll Learn
- Variables (`var`, `const`)
- Functions (`func`)
- Input/Output (`println`, `input`)
- Conditionals (`if`/`else`)
- Loops (`for`, `foreach`)
- Arrays and objects

## How to Run
```bash
verss main.vs
```

## Step-by-Step

### Step 1: Variables
Versscript uses `var` for mutable variables and `const` for constants:
```versscript
var name = "Alice"
const PI = 3.14159
```

### Step 2: User Input
`input()` reads a line from the terminal and returns a string:
```versscript
var name = input("What's your name? ")
```

### Step 3: Functions
Declare functions with `func`. They can return values:
```versscript
func greet(person, greeting) {
    return greeting + ", " + person + "!"
}
```

### Step 4: Arrays & Loops
Arrays are created with `[]` and iterated with `foreach`:
```versscript
var items = ["a", "b", "c"]
foreach (item in items) {
    println(item)
}
```

## Key Concepts
- `toString()` converts any value to a string
- `toInt()` converts a string to an integer
- String concatenation uses `+`
- Comments use `§` (default mode) or `//` (javascript mode)
