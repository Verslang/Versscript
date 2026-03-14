# Project 02: Number Guessing Game

## What You'll Learn
- `while` loops, `break` statements
- Random number generation with `random` module
- Integer conversion with `toInt()`
- Game logic with conditionals

## How to Run
```bash
verss main.vs
```

## Step-by-Step

### Step 1: Generate a random number
```versscript
import random
import math
var secret = math.floor(random.int(1, 100))
```

### Step 2: Create the game loop
Use `while` to keep asking until the player wins or runs out of attempts.

### Step 3: Compare guess to secret
Use `if`/`elseif`/`else` to give "too high" or "too low" hints.

### Step 4: Track attempts
Increment a counter each round and `break` on correct guess.

## Challenge
- Add difficulty levels (easy=15 attempts, hard=5)
- Add a high-score system using `db` module
