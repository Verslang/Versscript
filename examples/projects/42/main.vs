<settings: commentMode=javascript>
// Project 42: API Gateway
import server
import json
import time
import crypto
import string as str

var port = 3008
var app = server.create(port)

// Configuration
var services = {
    users: { base: "http://localhost:4001", prefix: "/api/users" },
    posts: { base: "http://localhost:4002", prefix: "/api/posts" },
    auth: { base: "http://localhost:4003", prefix: "/api/auth" }
}

// In-memory stores
var tokens = {}
var rateLimits = {}
var requestLog = []
var cache = {}

// Rate limiting config
var rateLimitWindow = 60000   // 1 minute
var rateLimitMax = 30         // 30 requests per window

func generateToken(userId) {
    var token = crypto.randomHex(32)
    tokens[token] = {
        userId: userId,
        created: time.now(),
        expires: time.now() + 3600000  // 1 hour
    }
    return token
}

func validateToken(token) {
    if (tokens[token] == null) { return null }
    if (time.now() > tokens[token].expires) {
        tokens[token] = null
        return null
    }
    return tokens[token]
}

func checkRateLimit(ip) {
    var now = time.now()
    if (rateLimits[ip] == null) {
        rateLimits[ip] = { count: 1, windowStart: now }
        return true
    }
    if (now - rateLimits[ip].windowStart > rateLimitWindow) {
        rateLimits[ip] = { count: 1, windowStart: now }
        return true
    }
    rateLimits[ip].count = rateLimits[ip].count + 1
    return rateLimits[ip].count <= rateLimitMax
}

func logRequest(req, status, duration) {
    requestLog = requestLog.concat([{
        method: req.method,
        path: req.path,
        status: status,
        duration: duration,
        timestamp: time.format(time.now(), "HH:mm:ss")
    }])
    // Keep last 1000
    if (length(requestLog) > 1000) {
        requestLog = requestLog.slice(length(requestLog) - 1000)
    }
}

func getCacheKey(method, path) {
    return method + ":" + path
}

// Mock service responses (simulating microservices)
var mockUsers = [
    { id: 1, name: "Alice", email: "alice@example.com" },
    { id: 2, name: "Bob", email: "bob@example.com" },
    { id: 3, name: "Charlie", email: "charlie@example.com" }
]

var mockPosts = [
    { id: 1, title: "Getting Started with Versscript", author: 1 },
    { id: 2, title: "Building APIs", author: 2 },
    { id: 3, title: "Advanced Patterns", author: 1 }
]

// Auth endpoint
app.post("/api/auth/login", func(req, res) {
    var body = req.body
    if (body.username == "admin" && body.password == "secret") {
        var token = generateToken("admin")
        res.json({ token: token, expiresIn: 3600 })
    } else {
        res.status(401)
        res.json({ error: "Invalid credentials" })
    }
})

// Gateway middleware simulation
func gateway(req, res, handler) {
    var start = time.now()

    // Rate limiting check
    var ip = req.ip || "127.0.0.1"
    if (!checkRateLimit(ip)) {
        res.status(429)
        res.json({ error: "Rate limit exceeded", retryAfter: 60 })
        logRequest(req, 429, time.now() - start)
        return
    }

    // Auth check (skip for auth endpoints and health)
    if (!str.includes(req.path, "/auth/") && req.path != "/health") {
        var authHeader = req.headers["authorization"] || ""
        var token = str.replace(authHeader, "Bearer ", "")
        if (!validateToken(token)) {
            res.status(401)
            res.json({ error: "Unauthorized" })
            logRequest(req, 401, time.now() - start)
            return
        }
    }

    // Check cache for GET requests
    if (req.method == "GET") {
        var cacheKey = getCacheKey(req.method, req.path)
        if (cache[cacheKey] != null) {
            var age = time.now() - cache[cacheKey].timestamp
            if (age < 30000) {  // 30 second cache
                res.json(cache[cacheKey].data)
                logRequest(req, 200, time.now() - start)
                return
            }
        }
    }

    // Execute handler
    var result = handler(req)

    // Cache GET responses
    if (req.method == "GET") {
        cache[getCacheKey(req.method, req.path)] = {
            data: result, timestamp: time.now()
        }
    }

    res.json(result)
    logRequest(req, 200, time.now() - start)
}

// Users service routes
app.get("/api/users", func(req, res) {
    gateway(req, res, func(r) { return { users: mockUsers } })
})

app.get("/api/users/:id", func(req, res) {
    gateway(req, res, func(r) {
        var id = toNumber(req.params.id)
        foreach (u in mockUsers) {
            if (u.id == id) { return u }
        }
        return { error: "User not found" }
    })
})

// Posts service routes
app.get("/api/posts", func(req, res) {
    gateway(req, res, func(r) { return { posts: mockPosts } })
})

app.get("/api/posts/:id", func(req, res) {
    gateway(req, res, func(r) {
        var id = toNumber(req.params.id)
        foreach (p in mockPosts) {
            if (p.id == id) { return p }
        }
        return { error: "Post not found" }
    })
})

// Health & metrics
app.get("/health", func(req, res) {
    res.json({ status: "healthy", uptime: time.now(), services: object.keys(services) })
})

app.get("/metrics", func(req, res) {
    var totalReqs = length(requestLog)
    var errors = requestLog.filter(func(r) { return r.status >= 400 })
    res.json({
        totalRequests: totalReqs,
        errorRate: totalReqs > 0 ? toString(math.round(length(errors) / totalReqs * 100)) + "%" : "0%",
        activeTokens: length(object.keys(tokens)),
        cacheSize: length(object.keys(cache)),
        recentRequests: requestLog.slice(math.max(0, totalReqs - 10))
    })
})

println("╔═══════════════════════════════╗")
println("║       API Gateway             ║")
println("╚═══════════════════════════════╝")
println("")
println("Endpoints:")
println("  POST /api/auth/login    Login (username: admin, password: secret)")
println("  GET  /api/users         List users (requires token)")
println("  GET  /api/users/:id     Get user (requires token)")
println("  GET  /api/posts         List posts (requires token)")
println("  GET  /api/posts/:id     Get post (requires token)")
println("  GET  /health            Health check")
println("  GET  /metrics           Request metrics")
println("")
println("Running at http://localhost:" + toString(port))
app.listen()
