<settings: commentMode=javascript>
// Project 50: Full-Stack Application
// A complete task management app with web frontend, REST API, and persistent storage
import server
import html
import css
import json
import file
import crypto
import time
import string as str

var port = 3009
var dataFile = "fullstack-data.json"
var data = { users: [], tasks: [], sessions: {} }

func loadData() {
    if (file.exists(dataFile)) { data = json.parse(file.read(dataFile)) }
}

func saveData() {
    file.write(dataFile, json.stringify(data, 2))
}

func hashPassword(pw) {
    return crypto.sha256(pw + "versscript-salt-2024")
}

func createSession(userId) {
    var token = crypto.randomHex(24)
    data.sessions[token] = { userId: userId, created: time.now() }
    saveData()
    return token
}

func getSession(token) {
    if (data.sessions[token] == null) { return null }
    return data.sessions[token]
}

func findUser(username) {
    foreach (u in data.users) {
        if (u.username == username) { return u }
    }
    return null
}

func findUserById(id) {
    foreach (u in data.users) {
        if (u.id == id) { return u }
    }
    return null
}

func getUserFromReq(req) {
    var cookie = req.headers["cookie"] || ""
    var parts = str.split(cookie, "session=")
    if (length(parts) < 2) { return null }
    var token = str.split(parts[1], ";")[0]
    var session = getSession(token)
    if (session == null) { return null }
    return findUserById(session.userId)
}

loadData()

// ========== STYLES ==========
var styles = css.create({
    "*": { margin: "0", padding: "0", boxSizing: "border-box" },
    body: {
        fontFamily: "'Inter', -apple-system, sans-serif",
        background: "#0a0a1a",
        color: "#e0e0e0",
        minHeight: "100vh"
    },
    ".navbar": {
        background: "#12122a",
        padding: "15px 30px",
        display: "flex",
        justifyContent: "space-between",
        alignItems: "center",
        borderBottom: "1px solid #222"
    },
    ".navbar h1": { color: "#7c6cf0", fontSize: "20px" },
    ".navbar a": { color: "#888", textDecoration: "none", marginLeft: "20px" },
    ".navbar a:hover": { color: "#7c6cf0" },
    ".container": { maxWidth: "900px", margin: "30px auto", padding: "0 20px" },
    ".card": {
        background: "#12122a", borderRadius: "12px", padding: "24px",
        marginBottom: "16px", border: "1px solid #222"
    },
    ".card h2": { color: "#7c6cf0", marginBottom: "15px", fontSize: "18px" },
    "input, textarea, select": {
        width: "100%", padding: "12px 16px",
        background: "#0a0a1a", border: "1px solid #333",
        borderRadius: "8px", color: "#fff", fontSize: "14px",
        marginBottom: "12px", outline: "none"
    },
    "input:focus, textarea:focus": { borderColor: "#7c6cf0" },
    ".btn": {
        background: "#7c6cf0", color: "#fff", border: "none",
        padding: "12px 24px", borderRadius: "8px", cursor: "pointer",
        fontSize: "14px", fontWeight: "600"
    },
    ".btn:hover": { background: "#6b5cd0" },
    ".btn-danger": { background: "#ff4757" },
    ".btn-danger:hover": { background: "#ff3344" },
    ".btn-small": { padding: "6px 14px", fontSize: "12px" },
    ".task-item": {
        display: "flex", alignItems: "center", justifyContent: "space-between",
        padding: "14px 16px", background: "#0a0a1a", borderRadius: "8px",
        marginBottom: "8px", border: "1px solid #1a1a3a"
    },
    ".task-item.done": { opacity: "0.5" },
    ".task-item .title": { flex: "1", marginLeft: "12px" },
    ".task-item .title.done-text": { textDecoration: "line-through" },
    ".priority-high": { borderLeft: "3px solid #ff4757" },
    ".priority-medium": { borderLeft: "3px solid #ffa502" },
    ".priority-low": { borderLeft: "3px solid #2ed573" },
    ".stats": { display: "grid", gridTemplateColumns: "repeat(3, 1fr)", gap: "16px", marginBottom: "24px" },
    ".stat-card": {
        background: "#12122a", borderRadius: "12px", padding: "20px",
        textAlign: "center", border: "1px solid #222"
    },
    ".stat-card .number": { fontSize: "32px", fontWeight: "700", color: "#7c6cf0" },
    ".stat-card .label": { color: "#888", fontSize: "13px", marginTop: "5px" },
    ".auth-form": { maxWidth: "400px", margin: "80px auto" },
    ".filter-bar": { display: "flex", gap: "10px", marginBottom: "20px" },
    ".filter-bar select": { width: "auto", marginBottom: "0" },
    ".badge": {
        display: "inline-block", padding: "3px 10px", borderRadius: "12px",
        fontSize: "11px", fontWeight: "600", marginLeft: "8px"
    },
    ".badge-high": { background: "#ff475733", color: "#ff4757" },
    ".badge-medium": { background: "#ffa50233", color: "#ffa502" },
    ".badge-low": { background: "#2ed57333", color: "#2ed573" }
})

// ========== CLIENT-SIDE JAVASCRIPT ==========
var clientScript = "
async function api(method, path, body) {
    const opts = { method, headers: { 'Content-Type': 'application/json' } };
    if (body) opts.body = JSON.stringify(body);
    const res = await fetch(path, opts);
    return res.json();
}

async function addTask(e) {
    e.preventDefault();
    const title = document.getElementById('title').value;
    const priority = document.getElementById('priority').value;
    if (!title) return;
    await api('POST', '/api/tasks', { title, priority });
    location.reload();
}

async function toggleTask(id) {
    await api('PUT', '/api/tasks/' + id + '/toggle');
    location.reload();
}

async function deleteTask(id) {
    await api('DELETE', '/api/tasks/' + id);
    location.reload();
}

async function logout() {
    await api('POST', '/api/logout');
    location.href = '/login';
}

function filterTasks() {
    const filter = document.getElementById('filter').value;
    const items = document.querySelectorAll('.task-item');
    items.forEach(item => {
        if (filter === 'all') { item.style.display = 'flex'; }
        else if (filter === 'done' && item.classList.contains('done')) { item.style.display = 'flex'; }
        else if (filter === 'active' && !item.classList.contains('done')) { item.style.display = 'flex'; }
        else { item.style.display = 'none'; }
    });
}
"

// ========== PAGE BUILDERS ==========
func buildLoginPage(error) {
    var errorHtml = error ? "<p style='color:#ff4757;margin-bottom:15px'>" + error + "</p>" : ""
    return html.doc("TaskFlow - Login",
        html.style(styles) +
        html.div({ class: "auth-form" },
            html.div({ class: "card" },
                html.h2("TaskFlow Login") +
                errorHtml +
                "<form method='POST' action='/login'>" +
                "<input name='username' placeholder='Username' required>" +
                "<input name='password' type='password' placeholder='Password' required>" +
                "<button class='btn' style='width:100%'>Login</button>" +
                "</form>" +
                "<p style='text-align:center;margin-top:15px;color:#888'>Don't have an account? <a href='/register' style='color:#7c6cf0'>Register</a></p>"
            )
        )
    )
}

func buildRegisterPage(error) {
    var errorHtml = error ? "<p style='color:#ff4757;margin-bottom:15px'>" + error + "</p>" : ""
    return html.doc("TaskFlow - Register",
        html.style(styles) +
        html.div({ class: "auth-form" },
            html.div({ class: "card" },
                html.h2("Create Account") +
                errorHtml +
                "<form method='POST' action='/register'>" +
                "<input name='username' placeholder='Username' required>" +
                "<input name='password' type='password' placeholder='Password' required>" +
                "<button class='btn' style='width:100%'>Register</button>" +
                "</form>" +
                "<p style='text-align:center;margin-top:15px;color:#888'>Already have an account? <a href='/login' style='color:#7c6cf0'>Login</a></p>"
            )
        )
    )
}

func buildDashboard(user) {
    var userTasks = data.tasks.filter(func(t) { return t.userId == user.id })
    var totalTasks = length(userTasks)
    var doneTasks = length(userTasks.filter(func(t) { return t.done }))
    var activeTasks = totalTasks - doneTasks

    var taskListHtml = ""
    foreach (task in userTasks) {
        var doneClass = task.done ? " done" : ""
        var textClass = task.done ? " done-text" : ""
        var priorityClass = "priority-" + task.priority
        var badge = "<span class='badge badge-" + task.priority + "'>" + task.priority + "</span>"
        var checkIcon = task.done ? "☑" : "☐"

        taskListHtml = taskListHtml + "<div class='task-item " + priorityClass + doneClass + "'>" +
            "<span style='cursor:pointer;font-size:20px' onclick='toggleTask(\"" + task.id + "\")'>" + checkIcon + "</span>" +
            "<span class='title" + textClass + "'>" + task.title + badge + "</span>" +
            "<span style='color:#666;font-size:12px;margin-right:10px'>" + task.created + "</span>" +
            "<button class='btn btn-danger btn-small' onclick='deleteTask(\"" + task.id + "\")'>Delete</button>" +
            "</div>"
    }

    if (totalTasks == 0) {
        taskListHtml = "<p style='text-align:center;color:#666;padding:30px'>No tasks yet. Create your first task above!</p>"
    }

    return html.doc("TaskFlow - Dashboard",
        html.style(styles) +
        html.div({ class: "navbar" },
            html.h1("TaskFlow") +
            "<div><span style='color:#aaa'>Hello, " + user.username + "</span><a href='#' onclick='logout()'>Logout</a></div>"
        ) +
        html.div({ class: "container" },
            // Stats
            html.div({ class: "stats" },
                "<div class='stat-card'><div class='number'>" + toString(totalTasks) + "</div><div class='label'>Total Tasks</div></div>" +
                "<div class='stat-card'><div class='number'>" + toString(activeTasks) + "</div><div class='label'>Active</div></div>" +
                "<div class='stat-card'><div class='number'>" + toString(doneTasks) + "</div><div class='label'>Completed</div></div>"
            ) +
            // Add task form
            html.div({ class: "card" },
                html.h2("New Task") +
                "<form onsubmit='addTask(event)'>" +
                "<div style='display:flex;gap:10px'>" +
                "<input id='title' placeholder='What needs to be done?' style='flex:1;margin-bottom:0'>" +
                "<select id='priority' style='width:130px;margin-bottom:0'><option value='low'>Low</option><option value='medium' selected>Medium</option><option value='high'>High</option></select>" +
                "<button class='btn' type='submit'>Add Task</button>" +
                "</div></form>"
            ) +
            // Filter + Task list
            html.div({ class: "card" },
                "<div style='display:flex;justify-content:space-between;align-items:center;margin-bottom:15px'>" +
                html.h2("Tasks") +
                "<select id='filter' onchange='filterTasks()' style='width:120px;margin-bottom:0'><option value='all'>All</option><option value='active'>Active</option><option value='done'>Done</option></select>" +
                "</div>" +
                taskListHtml
            )
        ) +
        html.tag("script", {}, clientScript)
    )
}

// ========== ROUTES ==========
var app = server.create(port)

// Auth pages
app.get("/login", func(req, res) { res.html(buildLoginPage(null)) })
app.get("/register", func(req, res) { res.html(buildRegisterPage(null)) })

app.post("/login", func(req, res) {
    var user = findUser(req.body.username)
    if (user == null || user.passwordHash != hashPassword(req.body.password)) {
        res.html(buildLoginPage("Invalid username or password"))
        return
    }
    var token = createSession(user.id)
    res.setHeader("Set-Cookie", "session=" + token + "; Path=/; HttpOnly")
    res.redirect("/")
})

app.post("/register", func(req, res) {
    if (findUser(req.body.username) != null) {
        res.html(buildRegisterPage("Username already taken"))
        return
    }
    var user = {
        id: crypto.randomHex(8),
        username: req.body.username,
        passwordHash: hashPassword(req.body.password),
        created: time.format(time.now(), "YYYY-MM-DD")
    }
    data.users = data.users.concat([user])
    saveData()
    var token = createSession(user.id)
    res.setHeader("Set-Cookie", "session=" + token + "; Path=/; HttpOnly")
    res.redirect("/")
})

app.post("/api/logout", func(req, res) {
    res.setHeader("Set-Cookie", "session=; Path=/; HttpOnly; Max-Age=0")
    res.json({ ok: true })
})

// Dashboard
app.get("/", func(req, res) {
    var user = getUserFromReq(req)
    if (user == null) { res.redirect("/login"); return }
    res.html(buildDashboard(user))
})

// Task API
app.post("/api/tasks", func(req, res) {
    var user = getUserFromReq(req)
    if (user == null) { res.status(401); res.json({ error: "Unauthorized" }); return }

    var task = {
        id: crypto.randomHex(8),
        userId: user.id,
        title: req.body.title,
        priority: req.body.priority || "medium",
        done: false,
        created: time.format(time.now(), "YYYY-MM-DD HH:mm")
    }
    data.tasks = data.tasks.concat([task])
    saveData()
    res.json(task)
})

app.put("/api/tasks/:id/toggle", func(req, res) {
    var user = getUserFromReq(req)
    if (user == null) { res.status(401); res.json({ error: "Unauthorized" }); return }

    foreach (task in data.tasks) {
        if (task.id == req.params.id && task.userId == user.id) {
            task.done = !task.done
            saveData()
            res.json(task)
            return
        }
    }
    res.status(404)
    res.json({ error: "Task not found" })
})

app.delete("/api/tasks/:id", func(req, res) {
    var user = getUserFromReq(req)
    if (user == null) { res.status(401); res.json({ error: "Unauthorized" }); return }

    data.tasks = data.tasks.filter(func(t) {
        return !(t.id == req.params.id && t.userId == user.id)
    })
    saveData()
    res.json({ ok: true })
})

app.get("/api/tasks", func(req, res) {
    var user = getUserFromReq(req)
    if (user == null) { res.status(401); res.json({ error: "Unauthorized" }); return }

    var userTasks = data.tasks.filter(func(t) { return t.userId == user.id })
    res.json({ tasks: userTasks })
})

println("╔═══════════════════════════════╗")
println("║    TaskFlow - Full Stack App  ║")
println("╚═══════════════════════════════╝")
println("")
println("Running at http://localhost:" + toString(port))
println("")
println("Features:")
println("  • User registration & login")
println("  • Cookie-based sessions")
println("  • Task CRUD with priorities")
println("  • Filter tasks (All/Active/Done)")
println("  • Stats dashboard")
println("  • Persistent storage")
app.listen()
