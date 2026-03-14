# Project 27 — Morse Code Translator

**Difficulty:** Advanced  
**Skills:** Character mapping, bidirectional translation, auto-detection

## What You'll Build
A Morse code encoder/decoder with visual output, auto-detection, and reference chart.

## Modes
1. **Text → Morse** — Convert text to dots and dashes
2. **Morse → Text** — Decode morse back to text
3. **Interactive** — Auto-detects input type and translates
4. **Reference Chart** — Display full A-Z, 0-9 mapping

## How It Works

### Bidirectional Mapping
Build forward map manually, then create reverse map programmatically:
```vs
var morseToChar = {}
foreach (k in keys) {
    morseToChar[charToMorse[k]] = k
}
```

### Visual Output
`● ` for dots, `▬▬ ` for dashes, `┃` for word separators.

## Running
```bash
verss run main.vs
```

## Challenge
- Add audio output (beep for dots, longer beep for dashes)
- Add timing-based input (tap to enter morse)
- Support international morse code extensions
