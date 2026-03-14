# Project 28 — Matrix Rain Effect

**Difficulty:** Advanced  
**Skills:** Terminal animation, ANSI escape codes, frame buffering

## What You'll Build
A Matrix-style digital rain animation in the terminal with falling character columns.

## How It Works

### Step 1: Column State
Each column has:
- `y` — vertical position (starts off-screen)
- `speed` — how fast it falls
- `length` — trail length

### Step 2: Frame Rendering
Each frame builds a screen buffer character by character:
- Characters at the head of a trail are "bright"
- Characters in the tail are "dim"
- Empty positions are spaces

### Step 3: ANSI Cursor Reset
```vs
print("\x1b[H" + screen)
```
`\x1b[H` moves cursor to top-left, overwriting the previous frame.

### Step 4: Column Recycling
When a column falls below the screen, it resets to a random position above the viewport.

## Running
```bash
verss run main.vs
```
Best viewed in a full-screen terminal.

## Challenge
- Add green ANSI colors (`\x1b[32m` and `\x1b[92m`)
- Add variable column density
- Add Japanese katakana characters
