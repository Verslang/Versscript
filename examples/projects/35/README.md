# Project 35: File Watcher

A real-time file system monitor that detects created, modified, and deleted files with pattern-based rules.

## What You'll Learn

- File system monitoring with polling
- Snapshot comparison algorithms
- Pattern matching and rule-based actions
- Timestamp and size-based change detection

## How It Works

### Step 1: Snapshots
`getSnapshot()` reads all files in a directory and records their size and modification time. This creates a point-in-time view of the filesystem.

### Step 2: Comparison
`compareSnapshots()` compares old and new snapshots to detect:
- **Created**: Files in new but not old snapshot
- **Modified**: Files where size or modification time changed
- **Deleted**: Files in old but not new snapshot

### Step 3: Rule Engine
Rules match filename patterns to actions. When a change matches a rule pattern, the associated action is logged alongside the change notification.

### Step 4: Polling Loop
The watcher runs in a continuous loop, taking new snapshots at configurable intervals and reporting any differences.

## Commands

| Command | Description |
|---------|-------------|
| `watch <dir>` | Set the directory to watch |
| `rule <pattern> <action>` | Add a pattern-triggered rule |
| `interval <ms>` | Set polling interval in milliseconds |
| `start` | Begin watching for changes |
| `scan` | Show current directory contents |
| `status` | Display configuration |

## Example Session

```
watcher> watch ./src
watcher> rule .vs compile project
watcher> rule .json reload config
watcher> interval 1000
watcher> start
Watching ./src (Ctrl+C to stop)...
[14:32:05] [+] created: ./src/new-file.vs
  → Rule matched: compile project
[14:32:07] [~] modified: ./src/main.vs
  → Rule matched: compile project
```

## Modules Used

- **file** — List directory, stat files, read/write/append
- **time** — Sleep for polling interval, format timestamps
- **json** — Serialize snapshot data
- **string** — Pattern matching, path manipulation

## Challenge

- Add recursive directory watching
- Add file content hashing for more accurate change detection
- Add webhook notifications on changes
