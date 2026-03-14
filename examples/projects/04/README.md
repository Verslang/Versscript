# Project 04: Calculator App

## What You'll Learn
- Expression parsing with `string.split`
- Type conversion (`toFloat`)
- Error handling with `try`/`catch`
- Math module functions (`math.pow`)

## How to Run
```bash
verss main.vs
```

## Usage
```
Calc> 10 + 5
  = 15
Calc> 2 ^ 8
  = 256
Calc> 100 / 3
  = 33.333333
```

## Step-by-Step
1. Read an expression string from the user
2. Split by spaces into `[operand, operator, operand]`
3. Convert operands to numbers with `toFloat()`
4. Apply the operator and return the result
5. Handle errors (division by zero, bad input)

## Challenge
- Support multi-operator expressions (order of operations)
- Add functions like `sqrt`, `sin`, `cos`
- Create a GUI version with `window.app()`
