# Project 12 — JSON Database

**Difficulty:** Intermediate  
**Skills:** JSON manipulation, file persistence, CRUD operations, CLI interface

## What You'll Build
A file-backed NoSQL database with tables, records, queries, and persistence — all stored in a single JSON file.

## Commands
| Command | Description |
|---------|------------|
| `create <table>` | Create a new table |
| `insert <table>` | Insert a record (interactive fields) |
| `show <table>` | Display all records |
| `find <table>` | Count and list all records |
| `where <table> <key> <value>` | Query by field value |
| `delete <table> <key> <value>` | Delete matching records |
| `drop <table>` | Remove entire table |
| `tables` | List all tables |

## How It Works

### Step 1: Storage
The database is a JSON file with a `tables` object. Each table is an array of records.

### Step 2: Auto-Generated Fields
Every inserted record gets:
- `id` — UUID from `crypto.uuid()`
- `createdAt` — timestamp from `time.format()`

### Step 3: Querying
`findWhere()` iterates all records and filters by key/value match.

## Running
```bash
verss run main.vs
```
Data persists in `database.json` between runs.

## Challenge
- Add `update` command to modify existing records
- Add `count` command
- Add indexing for faster queries
