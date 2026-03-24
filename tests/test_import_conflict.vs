<settings: commentMode=javascript>

// ============================================================
// TEST: Import conflict detection
// Two modules both export "shared" — should cause an error
// ============================================================
println("=== TEST: Import Conflict Detection ===")

import module_a
println("module_a imported: hello = " + module_a.hello())

import module_b
// This should throw: Import conflict: 'shared' is exported by both 'module_a' and 'module_b'
println("ERROR: Should have thrown a conflict error before reaching here!")
