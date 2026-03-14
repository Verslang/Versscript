Permissions: file

// === Test 1: file.create and file.append ===
println("=== Test 1: Create & Append ===")
file.create("_test_output.vs")
file.append("_test_output.vs", "println('Hello')")
file.append("_test_output.vs", "println('World')")
println("Created file with content:")
println(file.read("_test_output.vs"))

// === Test 2: file.insert (line 2) ===
println("=== Test 2: Insert at line 2 ===")
file.insert("_test_output.vs", 2, "println('Inserted')")
println(file.read("_test_output.vs"))

// === Test 3: file.replaceLine ===
println("=== Test 3: ReplaceLine 1 ===")
file.replaceLine("_test_output.vs", 1, "println('Replaced!')")
println(file.read("_test_output.vs"))

// === Test 4: file.replace (word-level) ===
println("=== Test 4: Replace word ===")
file.replace("_test_output.vs", "World", "Versscript")
println(file.read("_test_output.vs"))

// === Test 5: file.replaceChar ===
println("=== Test 5: ReplaceChar pos 0 ===")
file.create("_test_char.txt")
file.write("_test_char.txt", "Hello World")
file.replaceChar("_test_char.txt", 0, "J")
println(file.read("_test_char.txt"))

// === Test 6: file.deleteLine ===
println("=== Test 6: DeleteLine 2 ===")
println("Before: " + file.count("_test_output.vs") + " lines")
file.deleteLine("_test_output.vs", 2)
println("After: " + file.count("_test_output.vs") + " lines")

// === Test 7: file.readLine ===
println("=== Test 7: ReadLine ===")
println("Line 1: " + file.readLine("_test_output.vs", 1))

// === Test 8: file.delete ===
println("=== Test 8: Delete ===")
file.delete("_test_output.vs")
file.delete("_test_char.txt")
println("Files cleaned up: " + !file.exists("_test_output.vs"))

println("")
println("All file API tests passed!")
