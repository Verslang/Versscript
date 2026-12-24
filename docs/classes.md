# Classes

```versscript
class Point {
    func constructor(x, y) {
        this.x = x
        this.y = y
    }
    func length() {
        return Math.sqrt(this.x * this.x + this.y * this.y)
    }
    func toString() {
        return "(" + this.x + ", " + this.y + ")"
    }
}

var p = new Point(3, 4)
println(p.toString() + " has length " + p.length())
```

```text
(3, 4) has length 5
```

- `func constructor(...)` runs on `new`. `func init(...)` is accepted as another name for it.
- Fields are created by assigning to `this.name`.
- Methods returning `this` can be chained: `acc.deposit(5).deposit(10)`.

## Inheritance

`extends` inherits fields and methods; `super.method(...)` calls the parent's version:

```versscript
class Animal {
    func constructor(name, sound) {
        this.name = name
        this.sound = sound
    }
    func speak() { return this.name + " says " + this.sound }
}

class Dog extends Animal {
    func constructor(name) {
        super.constructor(name, "Woof")
        this.tricks = []
    }
    func learn(trick) {
        this.tricks.push(trick)
        return this
    }
}

var d = new Dog("Rex")
d.learn("sit").learn("roll")
println(d.speak())
println(d.tricks.join(", "))
println(instanceof(d, Animal))
```

```text
Rex says Woof
sit, roll
true
```

`instanceof(value, Class)` (or `instance(value, Class)`) follows the whole inheritance chain.

## Default parameters in methods

Methods support the same default and rest parameters as functions:

```versscript
class Greeter {
    func constructor(greeting = "Hello") { this.greeting = greeting }
    func greet(name = "world") { return this.greeting + ", " + name }
}
println(new Greeter().greet())
println(new Greeter("Hi").greet("Ada"))
```

```text
Hello, world
Hi, Ada
```

## Objects without classes

For simple data, an object literal is often enough; see [Arrays, objects and maps](collections.md).
