<settings: commentMode=javascript>
// A return inside try still runs finally and still returns its value.
// expect-output: finally
// expect-output: 42
// expect-output: caught boom
function f() {
    try { return 42 } finally { println("finally") }
}
println(f())
try { throw "boom" } catch (e) { println("caught " + e) }
