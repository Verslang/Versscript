# Project 50: Full-Stack Task Management App (TaskFlow)

The capstone project — a complete full-stack web application with user authentication, a REST API, persistent JSON storage, and a beautiful dark-themed dashboard.

## What You'll Learn

- Full-stack architecture (frontend + backend + data layer)
- User authentication with password hashing and cookie sessions
- RESTful API design with CRUD operations
- Server-side HTML rendering with CSS modules
- Client-side JavaScript for interactivity
- Persistent data storage with JSON files
- Security best practices (HttpOnly cookies, password hashing)

## Prerequisites

```
verss main.vs
```

Then open `http://localhost:3009` in your browser.

## Architecture Overview

```
┌────────────────────────────────────────────┐
│              Browser (Client)               │
│  ┌──────────────┐  ┌────────────────────┐  │
│  │  HTML/CSS UI  │  │ Client JavaScript  │  │
│  └──────────────┘  └────────────────────┘  │
└─────────────────────┬──────────────────────┘
                      │ HTTP
┌─────────────────────▼──────────────────────┐
│             Versscript Server               │
│  ┌──────────┐ ┌──────┐ ┌───────────────┐  │
│  │  Router   │ │ Auth │ │ HTML Builder  │  │
│  └──────────┘ └──────┘ └───────────────┘  │
│  ┌──────────────────────────────────────┐  │
│  │          REST API (/api/*)            │  │
│  └──────────────────────────────────────┘  │
└─────────────────────┬──────────────────────┘
                      │
┌─────────────────────▼──────────────────────┐
│           JSON File Storage                 │
│   fullstack-data.json                       │
│   { users: [...], tasks: [...],             │
│     sessions: {...} }                       │
└────────────────────────────────────────────┘
```

## How It Works — Step by Step

### Step 1: Data Layer

The app uses a simple but effective JSON file as its database:

```
var dataFile = "fullstack-data.json"
var data = { users: [], tasks: [], sessions: {} }

func loadData() {
    if (file.exists(dataFile)) { data = json.parse(file.read(dataFile)) }
}

func saveData() {
    file.write(dataFile, json.stringify(data, 2))
}
```

- On startup, `loadData()` reads existing data from disk
- After every mutation, `saveData()` writes the entire state back
- This gives you persistence without needing a database

### Step 2: Authentication System

Passwords are never stored in plain text. They're hashed with SHA-256 plus a salt:

```
func hashPassword(pw) {
    return crypto.sha256(pw + "versscript-salt-2024")
}
```

Sessions use random tokens stored in cookies:

```
func createSession(userId) {
    var token = crypto.randomHex(24)
    data.sessions[token] = { userId: userId, created: time.now() }
    saveData()
    return token
}
```

The `getUserFromReq()` function extracts the session cookie, looks up the token, and returns the authenticated user — or `null` if not logged in.

### Step 3: CSS Styling with css.create()

The entire UI is styled using Versscript's `css` module, which generates a proper CSS stylesheet from a dictionary:

```
var styles = css.create({
    body: { background: "#0a0a1a", color: "#e0e0e0" },
    ".card": { background: "#12122a", borderRadius: "12px", padding: "24px" },
    ".btn": { background: "#7c6cf0", color: "#fff", borderRadius: "8px" }
})
```

This is injected into every page with `html.style(styles)`.

### Step 4: Server-Side Rendering

Pages are built with Versscript's `html` module. Each page builder function returns a complete HTML document:

```
func buildDashboard(user) {
    var userTasks = data.tasks.filter(func(t) { return t.userId == user.id })
    // ... build stats, task list, forms ...
    return html.doc("TaskFlow", navbarHtml + contentHtml + scriptHtml)
}
```

Server-side rendering means the browser gets a fully-formed HTML page — no SPA framework needed.

### Step 5: RESTful API

The API follows REST conventions:

| Method | Endpoint              | Action                   |
|--------|-----------------------|--------------------------|
| GET    | `/`                   | Dashboard (HTML)         |
| GET    | `/login`              | Login page               |
| POST   | `/login`              | Authenticate user        |
| GET    | `/register`           | Register page            |
| POST   | `/register`           | Create account           |
| POST   | `/api/tasks`          | Create a task            |
| GET    | `/api/tasks`          | List user's tasks        |
| PUT    | `/api/tasks/:id/toggle` | Toggle task done/undone |
| DELETE | `/api/tasks/:id`      | Delete a task            |
| POST   | `/api/logout`         | End session              |

### Step 6: Client-Side Interactivity

The embedded JavaScript handles actions without full page reloads for toggle and delete:

```javascript
async function api(method, path, body) {
    const opts = { method, headers: { 'Content-Type': 'application/json' } };
    if (body) opts.body = JSON.stringify(body);
    const res = await fetch(path, opts);
    return res.json();
}

async function toggleTask(id) {
    await api('PUT', '/api/tasks/' + id + '/toggle');
    location.reload();
}
```

New tasks are submitted via the form's `onsubmit` handler, which calls the API and reloads.

### Step 7: Route Protection

Every API endpoint and the dashboard check for authentication:

```
app.get("/", func(req, res) {
    var user = getUserFromReq(req)
    if (user == null) { res.redirect("/login"); return }
    res.html(buildDashboard(user))
})
```

Unauthenticated requests to API endpoints return a 401 status.

## Key Concepts

### Full-Stack Architecture
A full-stack app has three layers:
1. **Frontend**: What the user sees (HTML, CSS, client JS)
2. **Backend**: Server logic (routes, auth, business logic)
3. **Data Layer**: Persistent storage (JSON file in our case)

### Authentication Flow
```
Register → Hash password → Store user → Create session → Set cookie
Login → Find user → Verify hash → Create session → Set cookie
Request → Read cookie → Lookup session → Identify user
Logout → Clear cookie → User redirected to login
```

### Security Practices Used
- **Password hashing**: Never store plain text passwords
- **HttpOnly cookies**: JavaScript can't read the session cookie
- **Session tokens**: Random hex strings that are hard to guess
- **Authorization checks**: Every API call verifies the user

## Challenges

1. **Add task categories**: Let users organize tasks into projects/categories
2. **Due dates**: Add due dates and sort tasks by urgency
3. **Search**: Add a search bar that filters tasks by title
4. **API pagination**: Return tasks in pages of 10 with `?page=1`
5. **User profiles**: Let users change their username or password
6. **Task sharing**: Allow users to share tasks with other users
7. **Real-time updates**: Use WebSocket polling for live task updates
8. **Export**: Add CSV/JSON export of all tasks
