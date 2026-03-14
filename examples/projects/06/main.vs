<settings: commentMode=javascript>

// Project 06: REST API
// Build a complete CRUD REST API with JSON

import server
import json
import crypto

var app = server.create(3001)
var items = []

func findItem(id) {
    foreach (item in items) {
        if (item.id == id) { return item }
    }
    return null
}

func jsonResponse(data, status) {
    return {
        status: status,
        body: json.stringify(data, 2),
        headers: {"Content-Type": "application/json"}
    }
}

// GET /api/items — List all items
server.route(app, "GET", "/api/items", func(req) {
    return jsonResponse({count: length(items), items: items}, 200)
})

// POST /api/items — Create item
server.route(app, "POST", "/api/items", func(req) {
    var body = json.parse(req.body)
    var item = {
        id: crypto.uuid(),
        name: body.name,
        description: body.description,
        createdAt: time.now()
    }
    items.push(item)
    return jsonResponse(item, 201)
})

// GET /api/items/:id — Get single item
server.route(app, "GET", "/api/items/:id", func(req) {
    var item = findItem(req.params.id)
    if (item == null) {
        return jsonResponse({error: "Not found"}, 404)
    }
    return jsonResponse(item, 200)
})

// DELETE /api/items/:id — Delete item
server.route(app, "DELETE", "/api/items/:id", func(req) {
    var newItems = []
    foreach (item in items) {
        if (item.id != req.params.id) { newItems.push(item) }
    }
    items = newItems
    return jsonResponse({deleted: true}, 200)
})

println("REST API running at http://localhost:3001")
println("  GET    /api/items")
println("  POST   /api/items")
println("  GET    /api/items/:id")
println("  DELETE /api/items/:id")
server.listen(app)
