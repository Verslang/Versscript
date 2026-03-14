// Test community module import (@author:module)

import @lonidev:greeter -as greet_mod

println("=== Community Module Test ===")
println("")
println("Module version: " + greet_mod.version)
println("Module author: " + greet_mod.author)
println(greet_mod.greet("World"))
println(greet_mod.farewell("World"))
println("")
println("=== Community Module Test Complete ===")