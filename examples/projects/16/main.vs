<settings: commentMode=javascript>
// Project 16: Encryption Tool
import crypto
import file
import string as str

println("=== Encryption Tool ===")
println("  1. Encrypt text (AES)")
println("  2. Decrypt text (AES)")
println("  3. Hash text (SHA-256)")
println("  4. Encrypt file")
println("  5. Decrypt file")
println("  6. Generate key pair")
println("")

var choice = prompt("Choose [1-6]: ")

if (choice == "1") {
    var text = prompt("Text to encrypt: ")
    var key = prompt("Encryption key: ")
    var encrypted = crypto.encrypt(text, key)
    println("Encrypted: " + encrypted)
}
else if (choice == "2") {
    var text = prompt("Encrypted text: ")
    var key = prompt("Decryption key: ")
    try {
        var decrypted = crypto.decrypt(text, key)
        println("Decrypted: " + decrypted)
    } catch (e) {
        println("Error: Invalid key or corrupted data.")
    }
}
else if (choice == "3") {
    var text = prompt("Text to hash: ")
    println("SHA-256:   " + crypto.hash(text, "sha256"))
    println("MD5:       " + crypto.hash(text, "md5"))
    println("SHA-512:   " + crypto.hash(text, "sha512"))
}
else if (choice == "4") {
    var filePath = prompt("File to encrypt: ")
    var key = prompt("Encryption key: ")
    var content = file.read(filePath)
    var encrypted = crypto.encrypt(content, key)
    var outPath = filePath + ".enc"
    file.write(outPath, encrypted)
    println("Encrypted file saved to: " + outPath)
}
else if (choice == "5") {
    var filePath = prompt("File to decrypt (.enc): ")
    var key = prompt("Decryption key: ")
    try {
        var content = file.read(filePath)
        var decrypted = crypto.decrypt(content, key)
        var outPath = str.replace(filePath, ".enc", "")
        file.write(outPath, decrypted)
        println("Decrypted file saved to: " + outPath)
    } catch (e) {
        println("Error: Invalid key or corrupted file.")
    }
}
else if (choice == "6") {
    var key1 = crypto.randomBytes(32)
    var key2 = crypto.randomBytes(16)
    println("256-bit key: " + key1)
    println("128-bit key: " + key2)
    println("UUID token:  " + crypto.uuid())
}
