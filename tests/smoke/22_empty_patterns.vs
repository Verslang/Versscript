<settings: commentMode=javascript>
// Empty separators / patterns must never loop forever (this used to eat all memory).
// expect-output: ["a", "b", "c"]
// expect-output: cba
// expect-output: ["x", "y"]
// expect-output: abc
// expect-output: 0
// expect-output: hi {{name}}
println(toString(split("abc", "")))
println(join(reverse(split("abc", "")), ""))
println(toString("xy".split("")))
println(replace("abc", "", "-"))
import module:string
println(toString(string.count("abc", "")))
println(string.template("hi {{name}}", {"name": "{{name}}"}))
