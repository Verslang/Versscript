<settings: commentMode=javascript>
// A failing call statement is reported on its own line, not the next one.
// expect-exit: 1
// expect-error: 24_call_error_line.vs:6
println("one")
println(missing_name)
println("never")
