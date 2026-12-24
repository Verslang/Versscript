<settings: commentMode=javascript>
// expect-output: Hi, Ada
// expect-output: Hello, Bob
// expect-output: true true false
// expect-output: SELECT * FROM users LIMIT 5
func greet(who, prefix = "Hello") { return prefix + ", " + who }
println(greet("Ada", "Hi"))
println(greet("Bob"))
class Animal { func init(name) { this.name = name } }
class Cat extends Animal { func speak() { return "meow" } }
class Car { func init() { this.wheels = 4 } }
let c = new Cat("Tom")
println(toString(instance(c, Cat)) + " " + toString(instance(c, Animal)) + " " + toString(instance(c, Car)))
class Q {
    func init() { this.t = ""; this.n = 0 }
    func table(x) { this.t = x; return this }
    func limit(n) { this.n = n; return this }
    func build() { return "SELECT * FROM " + this.t + " LIMIT " + toString(this.n) }
}
let q = new Q()
    .table("users")
    .limit(5)
    .build()
println(q)
