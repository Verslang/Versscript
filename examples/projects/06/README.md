# Project 06: REST API

## What You'll Learn
- Building RESTful endpoints (GET, POST, DELETE)
- JSON request/response handling
- UUID generation for unique IDs
- In-memory data storage with arrays

## How to Run
```bash
verss main.vs
```

## Test with curl
```bash
# Create item
curl -X POST http://localhost:3001/api/items -d '{"name":"Widget","description":"A cool widget"}'

# List items
curl http://localhost:3001/api/items

# Delete item
curl -X DELETE http://localhost:3001/api/items/<uuid>
```

## Step-by-Step
1. Create a helper function `jsonResponse()` for consistent JSON output
2. Define CRUD routes matching REST conventions
3. Use `crypto.uuid()` for unique identifiers
4. Parse request body with `json.parse(req.body)`

## Challenge
- Add PUT for updates
- Add persistent storage with `db` module
- Add authentication headers
