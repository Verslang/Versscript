# Project 19 — Countdown Timer

**Difficulty:** Intermediate  
**Skills:** Time management, progress visualization, string formatting

## What You'll Build
A versatile timer with quick countdown, custom duration, Pomodoro mode, and stopwatch.

## Modes
1. **Quick Timer** — Enter seconds, watch it count down
2. **Custom Timer** — Enter HH:MM:SS format
3. **Pomodoro** — 25-min work + 5-min break cycles
4. **Stopwatch** — Count up from zero

## How It Works

### Progress Bar
```vs
func progressBar(current, total, width) {
    var filled = math.floor((current / total) * width)
    return "[" + str.repeat("█", filled) + str.repeat("░", empty) + "]"
}
```

### Real-Time Update
```vs
print("\r  " + progressBar(...) + "  " + formatTime(seconds))
time.sleep(1000)
```
Uses `\r` (carriage return) to overwrite the current line.

## Running
```bash
verss run main.vs
```

## Challenge
- Add sound notification when timer ends
- Add named timer presets (save/load)
- Add multiple concurrent timers
