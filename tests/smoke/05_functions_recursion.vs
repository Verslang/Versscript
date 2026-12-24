<settings: commentMode=javascript>
// expect-output: 6765
// expect-output: 120
// expect-output: 9
function fib(n) { if (n < 2) { return n } return fib(n - 1) + fib(n - 2) }
println(fib(20))
function fact(n) { if (n <= 1) { return 1 } return n * fact(n - 1) }
println(fact(5))
let sq = (x) => x * x
println(sq(3))
