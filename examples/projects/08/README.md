# Project 08 — Chat Server

**Difficulty:** Beginner  
**Skills:** HTTP server, JSON, polling, HTML/CSS generation

## What You'll Build
A real-time chat application with a web interface. Users enter a name, send messages, and see others' messages via polling.

## How It Works

### Step 1: Store Messages In Memory
```vs
var messages = []
var maxHistory = 100
```
Messages are stored in an array, capped at 100 to prevent memory growth.

### Step 2: Build the UI
The CSS module styles a dark chat interface. The client-side JavaScript handles:
- Prompting for a username
- Sending messages via `POST /send`
- Polling `GET /messages` every second

### Step 3: API Endpoints
- `GET /` — Serves the HTML chat page
- `GET /messages` — Returns all messages as JSON
- `POST /send` — Accepts `{name, text}` and adds a timestamped message

### Step 4: Message Handling
```vs
server.post("/send", func(req) {
    var data = json.parse(req.body)
    var msg = { name: data.name, text: data.text, time: time.format(time.now(), "HH:mm:ss") }
    messages = messages.concat([msg])
})
```

## Running
```bash
verss run main.vs
```
Open http://localhost:3002 in multiple browser tabs to chat.

## Challenge
- Add message persistence with `file` module
- Add user colors (hash the username to a color)
- Add `/users` endpoint to show active users
