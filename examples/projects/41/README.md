# Project 41: RPG Battle System

A turn-based RPG combat system with 4 character classes, skills, status effects, leveling, and progressive enemies.

## What You'll Learn

- Game state management
- Turn-based combat mechanics
- Status effect systems (stun, poison, evade)
- Experience and leveling systems
- Damage calculation with variance and criticals

## How It Works

### Step 1: Class System
Four classes with different stat distributions:
- **Warrior**: High HP/DEF, Slash/Shield Bash/War Cry
- **Mage**: High ATK, Fireball/Ice Shard/Heal
- **Rogue**: High SPD, Backstab/Poison/Evade
- **Paladin**: Balanced, Smite/Holy Shield/Restore

### Step 2: Combat Loop
Each turn: display HP bars → player chooses action → enemy responds. Speed determines turn order. Damage = ATK × multiplier - DEF × 0.5, with ±20% variance.

### Step 3: Status Effects
- **Stunned**: Skip next turn
- **Poisoned**: 5% max HP damage per turn
- **Evading**: 60% chance to dodge next attack

### Step 4: Progression
7 enemies of increasing difficulty. XP earned per kill, level-ups boost all stats.

## Modules Used

- **random** — Damage variance, critical hits, evasion rolls
- **math** — Damage calculations, stat scaling
- **string** — HP bar rendering, formatting

## Challenge

- Add an equipment/loot system
- Add party-based combat (multiple characters)
- Add boss mechanics with multi-phase fights
