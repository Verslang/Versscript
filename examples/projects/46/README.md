# Project 46: Plugin Loader

A modular plugin system with hook-based architecture, runtime loading/unloading, and a transformation pipeline.

## What You'll Learn

- Plugin architecture design
- Hook-based extension points
- Runtime module loading and unloading
- Pipeline processing pattern

## How It Works

### Step 1: Hook Registry
Core hooks (`onInit`, `onMessage`, `onTransform`, `onShutdown`, `onCommand`) are registered. Plugins add handlers to hooks they want to extend.

### Step 2: Plugin Registration
Each plugin provides metadata (name, version, description) and a map of hook handlers. `loadPlugin()` registers all handlers.

### Step 3: Hook Execution
`runHook()` runs all handlers for a hook in order, passing data through the pipeline. Each handler receives the output of the previous one.

### Step 4: Runtime Management
Plugins can be loaded, unloaded, enabled, and disabled at runtime. Unloading removes all associated hook handlers.

## Built-in Plugins

| Plugin | Description |
|--------|-------------|
| `greeter` | Greets on init, responds to "hello" |
| `uppercaser` | Transforms text to UPPERCASE |
| `word-counter` | Counts words in messages |
| `timestamper` | Prefixes text with timestamps |
| `reverser` | Reverses text |

## Commands

| Command | Description |
|---------|-------------|
| `list` | Show all loaded plugins |
| `hooks` | Display registered hooks and handlers |
| `message <text>` | Run text through message hooks |
| `transform <text>` | Run text through transform pipeline |
| `unload <id>` | Remove a plugin |
| `info <id>` | Show plugin details |
| `debug` | Toggle debug mode |

## Modules Used

- **file** — Plugin file loading
- **json** — Plugin configuration
- **string** — Text processing, formatting

## Challenge

- Add plugin dependency resolution
- Add plugin configuration files
- Add a web API for plugin management
