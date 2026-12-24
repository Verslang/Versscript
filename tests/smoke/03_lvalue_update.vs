<settings: commentMode=javascript>
// ++ / += must write back to object members and array elements.
// expect-output: 3
// expect-output: 15
// expect-output: 41
let o = { n: 2 }
o.n++
println(o.n)
let a = [1, 5, 9]
a[1] += 10
println(a[1])
a[2] = 40
a[2]++
println(a[2])
