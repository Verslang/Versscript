println("=== Functions ===")
func fibonacci(n) {
    if (n <= 1) return n
    return fibonacci(n - 1) + fibonacci(n - 2)
}
println("fib(10) = " + fibonacci(10))

println("")
println("=== For Loop ===")
for (var i = 1; i <= 5; i = i + 1) {
    print(i + " ")
}
println("")

println("")
println("=== Arrays ===")
var nums = [5, 2, 8, 1, 9]
println("nums: " + nums.join(", "))
println("length: " + nums.length())

println("")
println("=== String Methods ===")
var s = "hello world"
println("upper: " + s.toUpperCase())
println("contains 'world': " + s.contains("world"))

println("")
println("=== Done ===")