# Project 18 — CSV Processor

**Difficulty:** Intermediate  
**Skills:** String parsing, data structures, sorting, statistics

## What You'll Build
An interactive CSV processor with table display, sorting, filtering, statistics, and export.

## Commands
| Command | Description |
|---------|------------|
| `show` | Display data as formatted table |
| `sort <col>` | Sort by column |
| `filter <col> <val>` | Filter rows containing value |
| `stats <col>` | Show numeric statistics (sum, mean, min, max) |
| `add` | Add a new row interactively |
| `export` | Export to CSV file |

## How It Works

### CSV Parsing
Splits by newlines, then commas. First row becomes headers, remaining become row objects.

### Table Formatting
Calculates max width per column, pads with `string.padEnd()` for aligned output.

### Statistics
Extracts numeric values with `toNumber()`, calculates sum/mean/min/max.

## Running
```bash
verss run main.vs
```

## Challenge
- Add `group <col>` to group and count by column values
- Support quoted CSV fields with commas inside
- Add chart visualization with bar graphs
