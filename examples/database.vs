// Database Example - Versscript
// Demonstrates the built-in key-value database

import db

println("=== Versscript Database Example ===")
println("")

// Store data
db.set("user:1", '{"name": "Alice", "age": 30}')
db.set("user:2", '{"name": "Bob", "age": 25}')
db.set("user:3", '{"name": "Charlie", "age": 35}')
db.set("counter", "0")

println("Stored 3 users and a counter")
println("")

// Retrieve data
println("Users:")
println("  User 1: " + db.get("user:1"))
println("  User 2: " + db.get("user:2"))
println("  User 3: " + db.get("user:3"))
println("")

// Check existence
println("Exists:")
println("  user:1 exists: " + db.has("user:1"))
println("  user:99 exists: " + db.has("user:99"))
println("")

// List all keys
println("All keys: " + db.keys())
println("")

// Delete a key
db.delete("user:2")
println("After deleting user:2:")
println("  All keys: " + db.keys())
println("")

// Counter pattern
var count = toInt(db.get("counter"))
count = count + 1
db.set("counter", toString(count))
println("Counter: " + db.get("counter"))
