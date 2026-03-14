# Project 17 — Log Analyzer

**Difficulty:** Intermediate  
**Skills:** String parsing, statistics, file I/O, data visualization

## What You'll Build
A log file analyzer that parses log entries, categorizes by level, builds an activity timeline, and generates a JSON report.

## Features
- Counts INFO, WARN, ERROR, DEBUG entries
- Extracts and displays all errors and warnings
- Builds hourly activity timeline with bar chart
- Exports JSON report
- Built-in demo data for testing

## How It Works

### Step 1: Parse Each Line
Checks for `[INFO]`, `[WARN]`, `[ERROR]`, `[DEBUG]` markers.

### Step 2: Build Timeline
Extracts the hour from timestamps and counts entries per hour.

### Step 3: Visualize
```vs
var bar = str.repeat("█", timeline[h])
println("  " + h + ":00  " + bar)
```

## Running
```bash
verss run main.vs
```
Type `demo` to use built-in sample data, or provide a log file path.

## Challenge
- Add regex pattern matching for custom log formats
- Add error grouping (cluster similar errors)
- Add real-time log tailing with `file.watch()`
