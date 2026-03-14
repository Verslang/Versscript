# Project 36: Fibonacci Art

Generate beautiful ASCII art patterns based on the Fibonacci sequence and the golden ratio.

## What You'll Learn

- Fibonacci sequence generation
- Mathematical art with trigonometry
- Grid-based ASCII rendering
- Golden angle and spiral mathematics

## How It Works

### Step 1: Fibonacci Generator
The `fibonacci(n)` function builds the sequence iteratively: each number is the sum of the two preceding ones (0, 1, 1, 2, 3, 5, 8, 13...).

### Step 2: Golden Spiral
Uses the golden angle (≈2.399 radians) to place points in a spiral pattern. Points are plotted on a 2D grid with different characters based on distance from center.

### Step 3: Pattern Variety
Each pattern uses Fibonacci numbers differently:
- **Triangle**: Modular arithmetic creates cellular automaton-like patterns
- **Wave**: Fibonacci modulates sine wave amplitude
- **Diamond**: Manhattan distance combined with Fibonacci parity
- **Tree**: Branch width determined by Fibonacci values

## Patterns Available

| Pattern | Description |
|---------|-------------|
| Golden Spiral | Points placed at golden angle intervals |
| Fibonacci Triangle | Pascal-like triangle with Fibonacci modulation |
| Wave Pattern | Sine waves modulated by Fibonacci values |
| Diamond Mosaic | Diamond shape with Fibonacci-based fill |
| Fibonacci Tree | Branching tree with Fibonacci-width branches |
| Number Sequence | Plain Fibonacci number output |

## Modules Used

- **math** — Trigonometric functions, floor, abs
- **string** — Character manipulation, repeat, join

## Challenge

- Add color support using ANSI escape codes
- Create a Fibonacci rectangle spiral with actual rectangles
- Add animation by shifting phase over time
