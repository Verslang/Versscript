# Project 03: Todo List (CLI)

## What You'll Learn
- File I/O for persistence (`file.read`, `file.write`)
- JSON serialization (`json.parse`, `json.stringify`)
- Arrays: push, filter, iterate
- Command parsing with string operations
- REPL-style input loop with `forever`

## How to Run
```bash
verss main.vs
```

## Commands
- `list` — Show all todos
- `add Buy groceries` — Add a new todo
- `done 1` — Mark todo #1 as completed
- `remove 1` — Delete todo #1
- `quit` — Exit

## Step-by-Step

### Step 1: Load/Save with JSON
Todos are stored as a JSON array in `todos.json`. On startup, load existing data.

### Step 2: CRUD Operations
- **Create**: Push new objects to the array
- **Read**: Iterate and display with status indicators
- **Update**: Find by ID and set `done=true`
- **Delete**: Filter out the matching ID

### Step 3: Command Loop
`forever` creates an infinite loop. Parse user input to determine which action to take. `break` exits the loop.

## Challenge
- Add due dates and priority levels
- Add a `search` command with regex
