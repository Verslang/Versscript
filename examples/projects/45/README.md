# Project 45: Event System

A publish/subscribe event system with wildcard listeners, one-time events, event piping, and a demo order processing pipeline.

## What You'll Learn

- Event-driven architecture patterns
- Publisher/subscriber design pattern
- Event chaining and pipelines
- Decoupled service communication

## How It Works

### Step 1: EventEmitter
Core `createEmitter()` creates an object with listener maps. `on()` registers callbacks, `emit()` fires them, `once()` auto-removes after first call.

### Step 2: Wildcard Listeners
Listeners on `"*"` receive all events, useful for logging and auditing.

### Step 3: Event Pipeline
The order demo chains events: `order:created` → `inventory:checked` → `payment:processed` → `order:shipped`. Each handler emits the next event.

### Step 4: Event History
Every emission is logged with timestamp and listener count for debugging and monitoring.

## Commands

| Command | Description |
|---------|-------------|
| `order` | Place a new order (triggers full pipeline) |
| `emit <event> <data>` | Emit a custom event |
| `on <event>` | Register a listener on custom bus |
| `events` | List all registered event names |
| `history` | Show last 10 events with timestamps |

## Modules Used

- **string** — Event name handling and formatting
- **time** — Timestamps for event history
- **json** — Data serialization

## Challenge

- Add event namespacing (`order.created` with `order.*` wildcard)
- Add priority-based listener ordering
- Add async event handling with Promise-like patterns
