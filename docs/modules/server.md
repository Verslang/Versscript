# server Module

HTTP server creation and routing. Build web servers and APIs with a simple route-based API.

```versscript
import server
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `server.create(port?)` | `object` | Create a server on `port` (default 8080) |
| `server.route(srv, method, path, handler)` | `object` | Register a route handler |
| `server.route(srv, path, handler)` | `object` | Register a GET route (shorthand) |
| `server.start(srv)` | `none` | Start the server (blocking) |
| `server.listen(srv)` | `none` | Alias for `server.start()` |
| `server.stop(srv)` | `bool` | Stop a running server |

## Route Handlers

Route handlers receive `(req, res)` arguments:

**Request object (`req`):**
| Property | Description |
|----------|-------------|
| `req.method` | HTTP method (GET, POST, etc.) |
| `req.path` | Request path |
| `req.raw` | Raw HTTP request string |

**Response object (`res`):**
| Method | Description |
|--------|-------------|
| `res.send(body)` | Send string response |
| `res.json(data)` | Send JSON response |
| `res.status(code)` | Set status code (chainable) |

Handlers can also return `{status: number, body: string}`.

## Examples

### Basic web server
```versscript
import server

var app = server.create(3000)

server.route(app, "GET", "/", func(req, res) {
    res.send("<h1>Hello World!</h1>")
})

server.route(app, "GET", "/api/time", func(req, res) {
    import time
    res.send(time.datetime())
})

server.start(app)
```

### Return-style handlers
```versscript
import server

var app = server.create(8080)

server.route(app, "GET", "/", func(req) {
    return { status: 200, body: "Welcome to my API" }
})

server.route(app, "GET", "/health", func(req) {
    return { status: 200, body: '{"status": "ok"}' }
})

server.listen(app)
```

## See Also

- [html](html.md) — Generate HTML for responses
- [http](http.md) — Make HTTP client requests
