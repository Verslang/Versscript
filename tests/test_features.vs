<settings: commentMode=javascript>

Permissions: * allow

// ============================================================
// TEST 1: Import spreading — functions available directly
// ============================================================
println("=== TEST 1: Import Spreading ===")

import math

// Should work as namespace
var nsResult = math.floor(3.7)
println("math.floor(3.7) = " + nsResult)
assert.equal(nsResult, 3)

// Should also work directly (spread into scope)
var directResult = floor(3.7)
println("floor(3.7) = " + directResult)
assert.equal(directResult, 3)

var ceilResult = ceil(2.1)
println("ceil(2.1) = " + ceilResult)
assert.equal(ceilResult, 3)

var absResult = abs(-42)
println("abs(-42) = " + absResult)
assert.equal(absResult, 42)

println("TEST 1 PASSED: Import spreading works!")
println("")

// ============================================================
// TEST 2: Compression — deflate/inflate roundtrip
// ============================================================
println("=== TEST 2: Compression Roundtrip ===")

import compress

// Test with a string that has lots of repetition (good for compression)
var testData = ""
for (var i = 0; i < 100; i = i + 1) {
    testData = testData + "Hello, this is a repeated test string for compression! "
}
println("Original size: " + length(testData) + " bytes")

var compressed = compress.deflate(testData)
println("Compressed size: " + length(compressed) + " bytes")

var ratio = compress.ratio(testData, compressed)
println("Compression ratio: " + ratio + "%")

var decompressed = compress.inflate(compressed)
println("Decompressed size: " + length(decompressed) + " bytes")

assert.equal(decompressed, testData)
println("Data integrity: VERIFIED (decompressed matches original)")
println("TEST 2 PASSED: Compression roundtrip works!")
println("")

// ============================================================
// TEST 3: Compression info
// ============================================================
println("=== TEST 3: Compression Info ===")

var info = compress.info(compressed)
println("Format: " + info.format)
println("Version: " + info.version)
println("Method: " + info.method)
println("Original Size: " + info.originalSize)
println("Compressed Size: " + info.compressedSize)

assert.equal(info.format, "VersCompress")
assert.equal(info.originalSize, length(testData))
println("TEST 3 PASSED: Compression info works!")
println("")

// ============================================================
// TEST 4: RLE backward compatibility
// ============================================================
println("=== TEST 4: RLE Backward Compatibility ===")

var rleData = "AAAAAABBBBCCCDDE"
var rleCompressed = compress.rle(rleData)
println("RLE input: " + rleData)
println("RLE output: " + rleCompressed)

var rleDecompressed = compress.unrle(rleCompressed)
println("RLE decompressed: " + rleDecompressed)
assert.equal(rleDecompressed, rleData)
println("TEST 4 PASSED: RLE backward compatibility works!")
println("")

// ============================================================
// TEST 5: File compression/decompression
// ============================================================
println("=== TEST 5: File Compression ===")

// Write test data to a file
var testContent = ""
for (var j = 0; j < 200; j = j + 1) {
    testContent = testContent + "Line " + j + ": This is test data for file compression testing. The more repetitive, the better!\n"
}
fs.write("test_compress_input.txt", testContent)
println("Created test file: " + length(testContent) + " bytes")

var compResult = compress.compressFile("test_compress_input.txt", "test_compress_output.vcmp")
println("Compressed file: " + compResult.compressedSize + " bytes (" + compResult.ratio + "% ratio)")

var decompResult = compress.decompressFile("test_compress_output.vcmp", "test_compress_restored.txt")
println("Decompressed file: " + decompResult.originalSize + " bytes")

var restored = fs.read("test_compress_restored.txt")
assert.equal(restored, testContent)
println("File data integrity: VERIFIED")

// Cleanup
fs.remove("test_compress_input.txt")
fs.remove("test_compress_output.vcmp")
fs.remove("test_compress_restored.txt")
println("TEST 5 PASSED: File compression works!")
println("")

// ============================================================
// TEST 6: Direct access to compress functions (from spreading)
// ============================================================
println("=== TEST 6: Spread Compress Functions ===")

// After import compress, deflate/inflate should be available directly
var smallData = "ABCABCABCABCABCABCABCABCABCABC"
var smallComp = deflate(smallData)
var smallDecomp = inflate(smallComp)
assert.equal(smallDecomp, smallData)
println("Direct deflate/inflate roundtrip: PASSED")
println("TEST 6 PASSED: Spread compress functions work!")
println("")

// ============================================================
// SUMMARY
// ============================================================
println("=============================================")
println("ALL TESTS PASSED!")
println("=============================================")
