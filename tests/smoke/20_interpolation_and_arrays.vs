<settings: commentMode=javascript>
// expect-output: Hello, World! (2 items)
// expect-output: ${PATH} stays literal
// expect-output: [3, 1, 2] -> [1, 2, 3]
// expect-output: 2 true -1
// expect-output: sum=10 rest=[2, 3]
let name = "World"
let list = { count: 2 }
println("Hello, ${name}! (${list.count} items)")
println("${PATH} stays literal")
let a = [3, 1]
push(a, 2)
println(toString(a) + " -> " + toString(sort(a)))
println(toString(indexOf(a, 2)) + " " + toString(includes(a, 3)) + " " + toString(indexOf(a, 9)))
func total(first, ...rest) {
    return "sum=" + toString(first + reduce(rest, (acc, x) => acc + x, 0)) + " rest=" + toString(rest)
}
println(total(5, 2, 3))
