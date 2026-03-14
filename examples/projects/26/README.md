# Project 26 — Text Adventure Game

**Difficulty:** Advanced  
**Skills:** Game design, state machines, combat systems, data structures

## What You'll Build
A text adventure with 6 rooms, combat, inventory, items, shops, and a dragon boss fight.

## Features
- 6 interconnected rooms with descriptions
- Turn-based combat system with damage ranges
- Inventory management (sword, shield, potion, treasure)
- Shop system (blacksmith sells shields)
- Rest mechanic (tavern restores HP)
- Score system based on gold collected

## Commands
| Command | Description |
|---------|------------|
| `go <dir>` / `north/south/east/west` | Move between rooms |
| `take <item>` | Pick up an item |
| `use <item>` | Use an item (potion, treasure) |
| `look` | Describe current room |
| `inventory` | Show items and stats |
| `buy` | Buy from shop (at blacksmith) |
| `rest` | Restore HP (at tavern) |

## Running
```bash
verss run main.vs
```

## Challenge
- Add save/load game with JSON persistence
- Add more rooms, NPCs, and quests
- Add magic spells and mana system
