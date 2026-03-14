# Project 20 — Unit Converter

**Difficulty:** Intermediate  
**Skills:** Math operations, data structures, user interaction

## What You'll Build
A comprehensive unit converter supporting 6 categories and 30+ units.

## Categories
| Category | Units |
|----------|-------|
| Length | m, km, cm, mm, mi, yd, ft, in |
| Weight | kg, g, mg, lb, oz, ton |
| Temperature | °C, °F, K |
| Volume | L, mL, gal, qt, cup, fl oz |
| Speed | m/s, km/h, mph, knot |
| Data | B, KB, MB, GB, TB |

## How It Works

### Base Unit Conversion
Each category uses a base unit. Convert from source → base → target:
```vs
var baseValue = value * cat.toBase[from]
return baseValue / cat.toBase[to]
```

### Temperature Special Case
Temperature requires formulas, not simple multiplication:
```vs
func convertTemp(value, from, to) {
    var celsius = value
    if (from == "F") { celsius = (value - 32) * 5 / 9 }
    ...
}
```

## Running
```bash
verss run main.vs
```

## Challenge
- Add time conversion (seconds, minutes, hours, days, weeks)
- Add area and pressure categories
- Build a web UI version with the `server` module
