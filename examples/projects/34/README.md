# Project 34: Config Manager

A configuration management system with nested dot-notation keys, multiple profiles, import/export, and profile diffing.

## What You'll Learn

- Nested object manipulation with dot notation
- Profile-based configuration management
- JSON persistence and file organization
- Object flattening and traversal

## How It Works

### Step 1: Directory Structure
The config manager creates a `.config/profiles/` directory to store profile-specific JSON files.

### Step 2: Nested Key Access
Uses dot notation (`app.database.host`) to get/set deeply nested values. `setNested()` creates intermediate objects automatically.

### Step 3: Profile System
Multiple named profiles (default, production, staging) each stored as separate JSON files. Switch between them seamlessly.

### Step 4: Object Flattening
`flattenObj()` recursively walks an object tree and produces a flat list of `key.path = value` entries for display.

## Commands

| Command | Description |
|---------|-------------|
| `set <key> <value>` | Set a config value (dot notation) |
| `get <key>` | Get a config value |
| `delete <key>` | Remove a key |
| `list` | Show all key-value pairs |
| `profile [name]` | Switch or list profiles |
| `export` | Print full config as JSON |
| `import <file>` | Import config from JSON file |
| `diff <profile>` | Compare current with another profile |

## Example Session

```
config[default]> set app.name MyApp
config[default]> set app.port 3000
config[default]> set database.host localhost
config[default]> list
  app.name                      "MyApp"
  app.port                      3000
  database.host                 "localhost"
config[default]> profile production
Switched to profile: production
config[production]> set database.host db.production.com
config[production]> diff default
  ~ database.host: "db.production.com" → "localhost"
```

## Modules Used

- **file** — Directory creation, read/write config files
- **json** — Parse and stringify configurations
- **string** — Key path splitting and manipulation

## Challenge

- Add config validation with schema definitions
- Add environment variable interpolation (`${ENV_VAR}`)
- Add config encryption for sensitive values
