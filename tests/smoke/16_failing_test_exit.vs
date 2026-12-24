<settings: commentMode=javascript>
// A failing test() makes the script exit with 1.
// expect-exit: 1
// expect-error: 0 passed, 1 failed
test("wrong", () => { assertEqual(2 + 2, 5) })
