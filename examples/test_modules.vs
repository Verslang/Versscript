// Test: Importing community modules written in pure Versscript

<settings: commentMode=javascript>

import @versscript:utils -as utils
import @versscript:collections -as col

// Test string utilities
println("=== String Utils ===")
println(utils.capitalize("hello world"))
println(utils.titleCase("the quick brown fox"))
println(utils.repeat("abc", 3))
println(utils.pad("42", 5, "0"))

// Test array utilities
println("\n=== Array Utils ===")
var nums = utils.range(1, 6)
println(nums)
println(utils.chunk([1,2,3,4,5,6,7], 3))
println(utils.flatten([1, [2, 3], [4, [5, 6]]]))
println(utils.unique([1, 2, 2, 3, 3, 3, 4]))
println(utils.zip(["a","b","c"], [1,2,3]))

// Test object utilities
println("\n=== Object Utils ===")
var obj = {name: "Alice", age: 30, city: "Berlin", email: "alice@test.com"}
println(utils.pick(obj, ["name", "age"]))
println(utils.omit(obj, ["email"]))

// Test math utilities
println("\n=== Math Utils ===")
println("clamp(15, 0, 10) = " + toString(utils.clamp(15, 0, 10)))
println("lerp(0, 100, 0.5) = " + toString(utils.lerp(0, 100, 0.5)))
println("isPrime(17) = " + toString(utils.isPrime(17)))
println("isPrime(18) = " + toString(utils.isPrime(18)))

// Test collections
println("\n=== Collections ===")
var stack = col.createStack()
stack.push(1)
stack.push(2)
stack.push(3)
println("Stack peek: " + toString(stack.peek()))
println("Stack pop: " + toString(stack.pop()))
println("Stack size: " + toString(stack.size()))

var queue = col.createQueue()
queue.enqueue("first")
queue.enqueue("second")
queue.enqueue("third")
println("Queue front: " + queue.front())
println("Queue dequeue: " + queue.dequeue())

var map = col.createHashMap()
map.set("greeting", "hello")
map.set("farewell", "goodbye")
println("Map get: " + map.get("greeting"))
println("Map has 'farewell': " + toString(map.has("farewell")))
println("Map size: " + toString(map.size()))

println("\n=== All Tests Passed! ===")
