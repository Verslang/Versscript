<settings: commentMode=javascript>
// expect-output: 12
// expect-output: found 7
// expect-output: B
// expect-output: done
let s = 0
for (let i = 0; i < 10; i++) {
    if (i % 2 == 1) { continue }
    if (i > 6) { break }
    s += i
}
println(s)
function findFirst(arr, want) {
    foreach (x in arr) {
        if (x == want) { return "found " + x }
    }
    return "missing"
}
println(findFirst([3, 5, 7, 9], 7))
let g = "B"
switch (g) {
    case "A":
        println("A")
        break
    case "B":
        println("B")
        break
}
let w = 0
while (true) { w++; if (w >= 3) { break } }
println("done")
