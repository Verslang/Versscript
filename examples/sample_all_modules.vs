// Comprehensive Module Test - Versscript
// Tests: math.solve, crypt, ram, database (alias), net, file

import module:crypto -as crypt
import module:db -as database
import module:math
import module:net
import module:file

println("=== Versscript Module Test ===")
println("")

// ------- Crypt (alias for crypto) -------
println("--- Crypt Module ---")
var hash = crypt.sha256("hello world")
println("SHA-256 of 'hello world': " + hash)
var id = crypt.uuid()
println("UUID: " + id)
println("")

// ------- Math Module (with solve) -------
println("--- Math Module ---")
println("PI: " + math.PI)
println("E: " + math.E)
println("sin(PI/2): " + math.sin(math.PI / 2))
println("sqrt(144): " + math.sqrt(144))
println("pow(2, 10): " + math.pow(2, 10))
var solution = math.solve("2x^2 + 4x - 6 = 0")
println("Solving 2x^2 + 4x - 6 = 0: " + solution)
println("")

// ------- RAM Module -------
println("--- RAM Module ---")
ram.allocate("myblock", 1024)
println("Allocated block: myblock")
ram.store("myblock", "key1", "Hello from RAM!")
var val = ram.get("myblock", "key1")
println("Stored and retrieved: " + val)
println("Block size: " + ram.size("myblock"))
println("Block keys: " + ram.keys("myblock"))
ram.free("myblock")
println("Block freed")
println("")

// ------- Database Module (aliased from db) -------
println("--- Database Module ---")
database.set("test:1", "value one")
database.set("test:2", "value two")
println("test:1 = " + database.get("test:1"))
println("test:2 = " + database.get("test:2"))
println("has test:1: " + database.has("test:1"))
println("keys: " + database.keys())
database.delete("test:1")
println("After delete: " + database.keys())
println("")

// ------- File Module -------
println("--- File Module ---")
println("Script path: " + file.self())
println("File exists (this script): " + file.exists(file.self()))
println("")

// ------- Net Module -------
println("--- Net Module ---")
println("Net module loaded successfully")
println("")

println("=== All Module Tests Complete ===")
