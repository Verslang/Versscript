// Crypto Example - Versscript
// Demonstrates cryptographic functions

import crypto

println("=== Versscript Crypto Example ===")
println("")

// SHA-256 hashing
var message = "Hello, Versscript!"
var hash = crypto.sha256(message)
println("SHA-256:")
println("  Message: " + message)
println("  Hash: " + hash)
println("")

// MD5 hashing
var md5hash = crypto.md5(message)
println("MD5:")
println("  Hash: " + md5hash)
println("")

// UUID generation
var id1 = crypto.uuid()
var id2 = crypto.uuid()
println("UUIDs:")
println("  " + id1)
println("  " + id2)
println("")

// Random bytes
var bytes = crypto.randomBytes(16)
println("Random Bytes (16): " + bytes)
println("")

// Password hashing example
var password = "mySecurePassword123"
var hashed = crypto.sha256(password + "salt_value")
println("Password Hashing:")
println("  Password: ****")
println("  Salt: salt_value")
println("  Hash: " + hashed)
println("")

// Verify password
var verify = crypto.sha256("mySecurePassword123" + "salt_value")
println("  Verify: " + (verify == hashed))
