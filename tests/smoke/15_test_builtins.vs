<settings: commentMode=javascript>
// expect-output:   PASS adds
// expect-output:   PASS throws
// expect-output: 2 passed, 0 failed
test("adds", () => { assertEqual(1 + 2, 3) })
test("throws", () => { assertThrows(() => { throw "x" }) })
