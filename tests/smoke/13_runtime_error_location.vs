<settings: commentMode=javascript>
// expect-exit: 1
// expect-error: 13_runtime_error_location.vs:9
// expect-error: at inner
function inner(n) {
    return n / 0
}
function outer() {
    return inner(1)
}
outer()
