<settings: commentMode=javascript>
// Arithmetic stays integer unless a float is involved (was: everything became float).
// expect-output: 10
// expect-output: 7
// expect-output: -5
// expect-output: 2.5
// expect-output: 3
// expect-output: 1024
// expect-output: 6
let t = 0
t += 10
println(t)
t -= 3
println(t)
println(-5)
println(5 / 2)
println(7 % 4)
println(2 ** 10)
let k = 5
k++
println(k)
