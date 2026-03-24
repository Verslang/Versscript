// Test: In-Memory File Opening (Safe)
// Reads file bytes into memory, writes to temp, opens, waits for close, deletes temp

// Use the README as our source file
let sourcePath = "README.md"
print("=== In-Memory File Opening Test ===\n")

// Step 1: Check source file exists
if !file.exists(sourcePath) {
    print("ERROR: Source file not found: " + sourcePath)
    exit(1)
}
let sourceSize = file.size(sourcePath)
print("Source file: " + sourcePath)
print("Source size: " + toString(sourceSize) + " bytes")

// Step 2: Read file bytes into memory
print("\nReading file into memory...")
let bytes = file.readBytes(sourcePath)
let memSize = len(bytes)
print("Bytes in memory: " + toString(memSize))
print("Memory matches file size: " + toString(memSize == sourceSize))

// Step 3: Write bytes to a temp file
let tmpDir = env.get("TEMP")
let tempPath = tmpDir + "\\versscript_inmemory_test_README.md"
print("\nWriting from memory to temp file: " + tempPath)
let writeOk = file.writeBytes(tempPath, bytes)
print("Write successful: " + toString(writeOk))

// Step 4: Verify temp file
if !file.exists(tempPath) {
    print("ERROR: Temp file was not created!")
    exit(1)
}
let tempSize = file.size(tempPath)
print("Temp file size: " + toString(tempSize) + " bytes")
print("Sizes match: " + toString(tempSize == sourceSize))

// Step 5: Open the temp file (async so we can clean up after)
print("\nOpening temp file...")
let handle = window.openAsync(tempPath)
print("Opened with PID: " + toString(handle.pid))

sleep(1000)
print("Process running: " + toString(handle.isRunning()))

// Step 6: Wait for user to close
print("\n--- Close the opened file to continue ---")
let exitCode = handle.waitClose()
print("\nFile viewer closed! Exit code: " + toString(exitCode))

// Step 7: Safe cleanup - delete temp file
print("\nCleaning up temp file...")
if file.exists(tempPath) {
    let removed = file.remove(tempPath)
    print("Temp file deleted: " + toString(removed))
    print("Temp file still exists: " + toString(file.exists(tempPath)))
} else {
    print("Temp file already gone (cleaned up by OS or user)")
}

// Step 8: Verify original is untouched
print("\nOriginal file still intact: " + toString(file.exists(sourcePath)))
print("Original size unchanged: " + toString(file.size(sourcePath) == sourceSize))

print("\n=== In-Memory File Test Complete ===")
