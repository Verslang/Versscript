# Project 10 — Password Generator

**Difficulty:** Beginner  
**Skills:** Random generation, string manipulation, user input, security concepts

## What You'll Build
A CLI tool that generates random passwords, checks password strength, and creates word-based passphrases.

## Features
- Quick 16-character passwords
- Custom length and character set selection
- Batch generation (10 at once)
- Strength checker (Weak → Very Strong)
- NATO phonetic alphabet passphrases

## How It Works

### Step 1: Define Character Sets
```vs
var lowercase = "abcdefghijklmnopqrstuvwxyz"
var uppercase = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
var digits = "0123456789"
var symbols = "!@#$%^&*()-_=+[]{}|;:,.<>?"
```

### Step 2: Generate by Random Index
```vs
func generatePassword(len, useUpper, useDigits, useSymbols) {
    var charset = lowercase
    if (useUpper) { charset = charset + uppercase }
    ...
    for (var i = 0; i < len; i++) {
        password = password + charset[random.int(0, length(charset) - 1)]
    }
}
```

### Step 3: Strength Scoring
Awards points for length thresholds and character variety. Maps total score to a label.

## Running
```bash
verss run main.vs
```

## Challenge
- Add clipboard copy support
- Save generated passwords to an encrypted file
- Add dictionary-based passphrase with custom word lists
