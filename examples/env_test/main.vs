// Test .env and verscript_config.json loading

println("=== Environment & Config Test ===")
println("")

// Test .env variables
println("--- .env Variables ---")
println("APP_NAME: " + env.get("APP_NAME"))
println("APP_ENV: " + env.get("APP_ENV"))
println("API_KEY: " + env.get("API_KEY"))
println("PORT: " + env.get("PORT"))
println("DEBUG: " + env.get("DEBUG"))
println("DATABASE_URL: " + env.get("DATABASE_URL"))
println("Has APP_NAME: " + env.has("APP_NAME"))
println("Has NONEXISTENT: " + env.has("NONEXISTENT"))
println("All .env keys: " + env.keys())
println("")

// Test project config
println("--- Project Config ---")
println("Project name: " + project.name)
println("Project version: " + project.version)
println("Project main: " + project.main)
println("Config path: " + project.configPath)
println("")

println("=== All Tests Passed ===")
