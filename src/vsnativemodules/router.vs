// ============================================================================
// Versscript Native Module — router
// HTTP Router & Web Framework — build REST APIs and web servers
//
// Usage:
//   import router
//
//   var app = router.create()
//   app.get("/", func(req, res) {
//       res.json({ message: "Hello World" })
//   })
//   app.get("/users/:id", func(req, res) {
//       res.json({ id: req.params.id })
//   })
//   app.listen(3000)
// ============================================================================

<settings: commentMode=javascript>

// ---- Route class ----
class Route {
    init(method, path, handler) {
        this.method = method
        this.path = path
        this.handler = handler
        this.paramNames = []
        this.pattern = this._compile(path)
    }

    _compile(path) {
        var parts = path.split("/")
        var regex = "^"
        for (var i = 0; i < length(parts); i++) {
            var p = parts[i]
            if (length(p) == 0) { continue }
            regex = regex + "/"
            if (p[0] == ":") {
                this.paramNames.push(p.slice(1))
                regex = regex + "([^/]+)"
            } else if (p == "*") {
                this.paramNames.push("wildcard")
                regex = regex + "(.*)"
            } else {
                regex = regex + p
            }
        }
        if (regex == "^") { regex = regex + "/" }
        regex = regex + "$"
        return regex
    }

    match(method, url) {
        if (this.method != "ALL" && this.method != method) { return null }
        // Strip query string
        var path = url
        var qIdx = url.indexOf("?")
        if (qIdx >= 0) { path = url.slice(0, qIdx) }
        
        var re = regex.compile(this.pattern)
        var m = regex.match(re, path)
        if (m == null) { return null }

        var params = {}
        for (var i = 0; i < length(this.paramNames); i++) {
            if (i + 1 < length(m)) {
                params[this.paramNames[i]] = m[i + 1]
            }
        }
        return params
    }
}

// ---- Middleware chain ----
class MiddlewareChain {
    init() {
        this.middlewares = []
    }

    use(fn) {
        this.middlewares.push(fn)
    }

    run(req, res) {
        var idx = 0
        var self = this
        var next = func() {
            if (idx < length(self.middlewares)) {
                var mw = self.middlewares[idx]
                idx = idx + 1
                mw(req, res, next)
            }
        }
        next()
    }
}

// ---- Request object builder ----
var _parseRequest = func(raw) {
    var lines = raw.split("\r\n")
    if (length(lines) == 0) { return null }
    
    var firstLine = lines[0].split(" ")
    if (length(firstLine) < 3) { return null }

    var req = {
        method: firstLine[0],
        url: firstLine[1],
        httpVersion: firstLine[2],
        headers: {},
        body: "",
        params: {},
        query: {}
    }

    // Parse headers
    var bodyStart = -1
    for (var i = 1; i < length(lines); i++) {
        if (lines[i] == "") {
            bodyStart = i + 1
            break
        }
        var colonIdx = lines[i].indexOf(":")
        if (colonIdx > 0) {
            var key = lines[i].slice(0, colonIdx).trim().toLowerCase()
            var val = lines[i].slice(colonIdx + 1).trim()
            req.headers[key] = val
        }
    }

    // Parse body
    if (bodyStart > 0) {
        for (var i = bodyStart; i < length(lines); i++) {
            req.body = req.body + lines[i]
        }
    }

    // Parse query string
    var qIdx = req.url.indexOf("?")
    if (qIdx >= 0) {
        var qs = req.url.slice(qIdx + 1)
        req.url = req.url.slice(0, qIdx)
        var pairs = qs.split("&")
        for (var i = 0; i < length(pairs); i++) {
            var eqIdx = pairs[i].indexOf("=")
            if (eqIdx > 0) {
                req.query[pairs[i].slice(0, eqIdx)] = pairs[i].slice(eqIdx + 1)
            }
        }
    }

    return req
}

// ---- Response object builder ----
var _createResponse = func(conn) {
    var res = {
        statusCode: 200,
        headers: { "Content-Type": "text/html" },
        _sent: false
    }

    res.status = func(code) {
        res.statusCode = code
        return res
    }

    res.header = func(key, val) {
        res.headers[key] = val
        return res
    }

    res.send = func(body) {
        if (res._sent) { return }
        res._sent = true
        var resp = "HTTP/1.1 " + toString(res.statusCode) + " OK\r\n"
        foreach (key in keys(res.headers)) {
            resp = resp + key + ": " + res.headers[key] + "\r\n"
        }
        resp = resp + "Content-Length: " + toString(length(body)) + "\r\n"
        resp = resp + "\r\n"
        resp = resp + body
        conn.send(resp)
    }

    res.json = func(data) {
        res.headers["Content-Type"] = "application/json"
        res.send(json.stringify(data))
    }

    res.html = func(content) {
        res.headers["Content-Type"] = "text/html"
        res.send(content)
    }

    res.text = func(content) {
        res.headers["Content-Type"] = "text/plain"
        res.send(content)
    }

    res.redirect = func(url) {
        res.statusCode = 302
        res.headers["Location"] = url
        res.send("")
    }

    res.file = func(path) {
        var content = file.read(path)
        // Detect content type
        if (path.endsWith(".html")) { res.headers["Content-Type"] = "text/html" }
        else if (path.endsWith(".css")) { res.headers["Content-Type"] = "text/css" }
        else if (path.endsWith(".js")) { res.headers["Content-Type"] = "application/javascript" }
        else if (path.endsWith(".json")) { res.headers["Content-Type"] = "application/json" }
        else if (path.endsWith(".png")) { res.headers["Content-Type"] = "image/png" }
        else if (path.endsWith(".jpg")) { res.headers["Content-Type"] = "image/jpeg" }
        else { res.headers["Content-Type"] = "application/octet-stream" }
        res.send(content)
    }

    return res
}

// ---- Router class ----
class Router {
    init() {
        this.routes = []
        this.middleware = new MiddlewareChain()
        this.errorHandler = null
        this._groups = []
        this._prefix = ""
    }

    use(fn) {
        this.middleware.use(fn)
    }

    // Route registration
    _addRoute(method, path, handler) {
        var fullPath = this._prefix + path
        this.routes.push(new Route(method, fullPath, handler))
    }

    get(path, handler) { this._addRoute("GET", path, handler) }
    post(path, handler) { this._addRoute("POST", path, handler) }
    put(path, handler) { this._addRoute("PUT", path, handler) }
    del(path, handler) { this._addRoute("DELETE", path, handler) }
    patch(path, handler) { this._addRoute("PATCH", path, handler) }
    all(path, handler) { this._addRoute("ALL", path, handler) }
    options(path, handler) { this._addRoute("OPTIONS", path, handler) }
    head(path, handler) { this._addRoute("HEAD", path, handler) }

    // Route groups with prefix
    group(prefix, fn) {
        var oldPrefix = this._prefix
        this._prefix = this._prefix + prefix
        fn(this)
        this._prefix = oldPrefix
    }

    // Error handler
    onError(handler) {
        this.errorHandler = handler
    }

    // Handle a request
    _handle(req, res) {
        // Run middleware
        this.middleware.run(req, res)
        if (res._sent) { return }

        // Find matching route
        for (var i = 0; i < length(this.routes); i++) {
            var route = this.routes[i]
            var params = route.match(req.method, req.url)
            if (params != null) {
                req.params = params
                try {
                    route.handler(req, res)
                } catch (e) {
                    if (this.errorHandler != null) {
                        this.errorHandler(e, req, res)
                    } else {
                        res.status(500).json({ error: toString(e) })
                    }
                }
                return
            }
        }

        // 404
        res.status(404).json({ error: "Not Found", path: req.url })
    }

    // Start listening on a port
    listen(port, callback) {
        var self = this
        var server = net.tcpServer(port, func(conn) {
            var raw = conn.receive(8192)
            if (raw == null) { conn.close(); return }

            var req = _parseRequest(raw)
            if (req == null) { conn.close(); return }

            var res = _createResponse(conn)

            self._handle(req, res)

            if (!res._sent) {
                res.send("")
            }
            conn.close()
        })

        if (callback != null) { callback(port) }
        print("🌐 Server listening on port " + toString(port))
        return server
    }
}

// ---- Built-in middleware ----

// Logger middleware
var logger = func() {
    return func(req, res, next) {
        print("[" + req.method + "] " + req.url)
        next()
    }
}

// CORS middleware
var cors = func(options) {
    if (options == null) { options = {} }
    var origin = options.origin != null ? options.origin : "*"
    var methods = options.methods != null ? options.methods : "GET,POST,PUT,DELETE,PATCH,OPTIONS"
    return func(req, res, next) {
        res.header("Access-Control-Allow-Origin", origin)
        res.header("Access-Control-Allow-Methods", methods)
        res.header("Access-Control-Allow-Headers", "Content-Type, Authorization")
        if (req.method == "OPTIONS") {
            res.status(204).send("")
            return
        }
        next()
    }
}

// JSON body parser
var jsonParser = func() {
    return func(req, res, next) {
        if (req.headers["content-type"] == "application/json" && length(req.body) > 0) {
            try {
                req.body = json.parse(req.body)
            } catch (e) {
                // Leave as string
            }
        }
        next()
    }
}

// Static file serving
var static = func(directory) {
    return func(req, res, next) {
        var filePath = directory + req.url
        if (file.exists(filePath) && !file.isDirectory(filePath)) {
            res.file(filePath)
            return
        }
        next()
    }
}

// Rate limiter
var rateLimit = func(options) {
    var windowMs = options.windowMs != null ? options.windowMs : 60000
    var max = options.max != null ? options.max : 100
    var requests = {}

    return func(req, res, next) {
        var ip = req.headers["x-forwarded-for"]
        if (ip == null) { ip = "unknown" }
        var now = time.now()

        if (!hasProperty(requests, ip)) {
            requests[ip] = { count: 0, start: now }
        }

        var entry = requests[ip]
        if (now - entry.start > windowMs) {
            entry.count = 0
            entry.start = now
        }

        entry.count = entry.count + 1
        if (entry.count > max) {
            res.status(429).json({ error: "Too Many Requests" })
            return
        }
        next()
    }
}

// ---- Factory ----
var create = func() {
    return new Router()
}
