// Test: Window Event Attacher
// Opens a file async, monitors it, waits for close, then cleans up
Permissions: file.write; 

// Step 1: Create a test file we can safely delete afterwards
let testContent = "Hello from Versscript!\nThis file was opened via window.openAsync.\nClose this window to continue the test."
let testPath = env.get("TEMP") + "\\versscript_window_test.txt"
file.create(testPath, testContent)
print("Created test file: " + testPath)
print("File size: " + toString(file.size(testPath)) + " bytes")

// Step 2: Open the file async (non-blocking)
print("\nOpening file with window.openAsync...")
let handle = window.openAsync(testPath)
print("Process PID: " + toString(handle.pid))

// Step 3: Check if it's running
sleep(1000)
let running = handle.isRunning()
print("Is running: " + toString(running))

// Step 4: List windows to find it
let windows = window.listWindows()
print("\nAll visible windows (" + toString(len(windows)) + " total):")
for (var i = 0; i < len(windows); i++) {
    let w = windows[i]
    let title = w.title
    // Show windows that might be our test file
    if contains(title, "versscript") || contains(title, "window_test") || contains(title, "Notepad") || contains(title, "txt") {
        print("  -> " + title)
    }
}

// Step 5: Try to find window by title
print("\nSearching for window by title...")
let found = window.findByTitle("versscript_window_test.txt - Notepad")
if found != null {
    print("Found window: " + found.title)
    print("Is visible: " + toString(found.isVisible()))
    
    // Focus it
    found.focus()
    print("Focused the window")
    sleep(2000)
} else {
    // Try alternative titles
    found = window.findByTitle("versscript_window_test - Notepad")
    if found != null {
        print("Found window (alt title): " + found.title)
    } else {
        print("Could not find window by title (different app may have opened it)")
    }
}

// Step 6: Wait for the user to close the window
print("\n--- Close the opened file to continue ---")
let exitCode = handle.waitClose()
print("\nWindow closed! Exit code: " + toString(exitCode))

// Step 7: Clean up - delete the test file
let deleted = file.remove(testPath)
print("Test file deleted: " + toString(deleted))
print("File still exists: " + toString(file.exists(testPath)))

print("\n=== Window Event Test Complete ===")
