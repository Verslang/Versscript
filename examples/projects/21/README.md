# Project 21 — Quiz App (GUI)

**Difficulty:** Intermediate  
**Skills:** GUI programming, arrays, shuffling, event handling

## What You'll Build
A graphical quiz application about Versscript with 10 questions, scoring, and feedback.

## Features
- 10 multiple-choice questions about Versscript
- Randomized question order
- Visual feedback (correct/incorrect)
- Running score and progress display
- Final grade assessment

## How It Works

### Step 1: Define Questions
```vs
var questions = [
    { q: "...", options: ["a","b","c","d"], answer: 1 },
    ...
]
```

### Step 2: Fisher-Yates Shuffle
```vs
for (var i = length(shuffled) - 1; i > 0; i--) {
    var j = random.int(0, i)
    var temp = shuffled[i]
    shuffled[i] = shuffled[j]
    shuffled[j] = temp
}
```

### Step 3: GUI with Window Module
```vs
window.create("Versscript Quiz", 500, 400)
window.addButton("btn1", "1", 20, 280, func() { checkAnswer(0) })
```

## Running
```bash
verss run main.vs
```

## Challenge
- Load questions from a JSON file
- Add difficulty levels
- Add a timer per question
