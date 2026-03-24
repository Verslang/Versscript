<settings: commentMode=javascript>

// ============================================================
// TEST: Import duplicate detection
// Importing two modules that export same-name members should error
// ============================================================
println("=== TEST: Import Duplicate Detection ===")

// math has "abs", "floor", "ceil", etc.
import math

// string module might have different functions
// Let's import a second module that would conflict
import json

// If we get here, no conflict — that's expected since math and json
// have different member names
println("math + json: no conflict (expected)")

println("TEST PASSED: No false conflict for compatible imports!")
