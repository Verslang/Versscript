<settings: commentMode=javascript>
Permissions: * allow

// ============================================================
// Additional compression stress tests
// ============================================================
println("=== Compression Stress Tests ===")

import compress

// TEST A: Empty string
println("Test A: Empty string...")
var emptyComp = compress.deflate("")
var emptyDecomp = compress.inflate(emptyComp)
assert.equal(emptyDecomp, "")
println("  Empty string roundtrip: PASSED")

// TEST B: Single character
println("Test B: Single character...")
var singleComp = compress.deflate("X")
var singleDecomp = compress.inflate(singleComp)
assert.equal(singleDecomp, "X")
println("  Single char roundtrip: PASSED")

// TEST C: Already random/incompressible data
println("Test C: Random-like data...")
var randomish = ""
for (var i = 0; i < 500; i = i + 1) {
    // Build pseudo-random string from char codes
    var ch = string.fromCharCode(65 + (i * 7 + 13) % 58)
    randomish = randomish + ch
}
var randComp = compress.deflate(randomish)
var randDecomp = compress.inflate(randComp)
assert.equal(randDecomp, randomish)
println("  Random-like data roundtrip: PASSED (size: " + length(randomish) + " -> " + length(randComp) + ")")

// TEST D: Very repetitive (should get very high ratio)
println("Test D: Highly repetitive data...")
var rep = ""
for (var j = 0; j < 10000; j = j + 1) {
    rep = rep + "A"
}
var repComp = compress.deflate(rep)
var repDecomp = compress.inflate(repComp)
assert.equal(repDecomp, rep)
var repRatio = compress.ratio(rep, repComp)
println("  10000 x 'A' roundtrip: PASSED (ratio: " + repRatio + "%)")

// TEST E: Binary-like data (all byte values)
println("Test E: Binary-like data...")
var binData = ""
for (var k = 0; k < 256; k = k + 1) {
    binData = binData + string.fromCharCode(k)
}
// Repeat it 10 times
var binRepeated = ""
for (var l = 0; l < 10; l = l + 1) {
    binRepeated = binRepeated + binData
}
var binComp = compress.deflate(binRepeated)
var binDecomp = compress.inflate(binComp)
assert.equal(binDecomp, binRepeated)
println("  Binary-like roundtrip: PASSED (size: " + length(binRepeated) + " -> " + length(binComp) + ")")

println("")
println("=============================================")
println("ALL STRESS TESTS PASSED!")
println("=============================================")
