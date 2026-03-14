# Project 09 — File Manager (CLI)

**Difficulty:** Beginner  
**Skills:** File I/O, path manipulation, CLI interaction, string formatting

## What You'll Build
A command-line file manager with navigation, file operations, and search.

## Commands
| Command | Description |
|---------|------------|
| `ls` | List current directory |
| `cd <dir>` | Change directory |
| `cat <file>` | Show file contents |
| `touch <file>` | Create empty file |
| `mkdir <dir>` | Create directory |
| `rm <file>` | Delete file |
| `cp <src> <dst>` | Copy file |
| `mv <src> <dst>` | Move/rename file |
| `size <file>` | Show file size |
| `find <pattern>` | Search files by name |
| `pwd` | Print working directory |

## How It Works

### Step 1: Track Current Directory
```vs
var cwd = os.cwd()
```

### Step 2: Format File Listings
```vs
func formatSize(bytes) {
    if (bytes < 1024) { return toString(bytes) + " B" }
    ...
}
```

### Step 3: Command Loop
```vs
forever {
    var input = prompt(cwd + " > ")
    var parts = string.split(input, " ")
    var cmd = parts[0]
    ...
}
```
The `forever` loop reads input, splits into command and arguments, then dispatches.

## Running
```bash
verss run main.vs
```

## Challenge
- Add `tree` command for recursive directory listing
- Add file permissions display
- Add `grep` command to search inside files
