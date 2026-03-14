# Project 25 — Task Scheduler

**Difficulty:** Intermediate  
**Skills:** Time handling, persistence, daemon loops, scheduling

## What You'll Build
A cron-like task scheduler that runs tasks at specified times with repeat and one-shot modes.

## Commands
| Command | Description |
|---------|------------|
| `add` | Schedule a new task |
| `list` | View all scheduled tasks |
| `run` | Start the scheduler daemon |
| `now` | Execute all tasks immediately |
| `remove` | Delete a task by number |

## Task Types
- **command** — Display a command to run
- **script** — Execute a Versscript file
- **message** — Display a notification message

## How It Works

### Scheduler Loop
```vs
forever {
    var now = currentTime()
    foreach (t in tasks) {
        if (t.enabled && t.time == now) { runTask(t) }
    }
    time.sleep(30000)
}
```
Checks every 30 seconds if any task matches the current time.

## Running
```bash
verss run main.vs
```

## Challenge
- Add cron-style schedules (every N minutes)
- Add task dependencies (run B after A completes)
- Add email/Discord notifications when tasks run
