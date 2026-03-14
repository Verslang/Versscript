// Server Example - Versscript
// Demonstrates HTTP server creation and routing

import server

println("=== Versscript Server Example ===")
println("")

// Create a simple HTTP server
var app = server.create(8080)

// Define routes
server.route(app, "GET", "/", func(req) {
    return {
        status: 200,
        body: "Welcome to Versscript Server!"
    }
})

server.route(app, "GET", "/api/hello", func(req) {
    return {
        status: 200,
        body: '{"message": "Hello from Versscript!", "version": "1.0"}'
    }
})

server.route(app, "GET", "/api/time", func(req) {
    return {
        status: 200,
        body: '{"time": "' + time.now() + '"}'
    }
})

println("Server configured on port 8080")
println("Routes:")
println("  GET /           - Welcome page")
println("  GET /api/hello  - Hello API")
println("  GET /api/time   - Current time API")
println("")
println("To start: server.listen(app)")
println("(Not starting to avoid blocking this demo)")