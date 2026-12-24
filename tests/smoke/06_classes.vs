<settings: commentMode=javascript>
// expect-output: Rex says Woof
// expect-output: 2
class Animal {
    function constructor(name, sound) {
        this.name = name
        this.sound = sound
        this.count = 0
    }
    function speak() {
        this.count++
        return this.name + " says " + this.sound
    }
}
let d = new Animal("Rex", "Woof")
println(d.speak())
d.speak()
println(d.count)
