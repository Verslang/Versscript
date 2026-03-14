# Data Structure Modules

Versscript includes built-in data structure modules for common computer science patterns.

---

## stack

Last-in, first-out (LIFO) data structure.

```versscript
import stack

var s = stack.create()
stack.push(s, "a")
stack.push(s, "b")
println(stack.peek(s))    § b
println(stack.pop(s))     § b
println(stack.size(s))    § 1
println(stack.isEmpty(s)) § false
```

| Function | Returns | Description |
|----------|---------|-------------|
| `stack.create()` | `object` | New empty stack |
| `stack.push(s, value)` | `null` | Push value onto stack |
| `stack.pop(s)` | `any` | Pop top value |
| `stack.peek(s)` | `any` | View top value without removing |
| `stack.size(s)` | `int` | Number of elements |
| `stack.isEmpty(s)` | `bool` | Check if empty |

---

## queue

First-in, first-out (FIFO) data structure.

```versscript
import queue

var q = queue.create()
queue.enqueue(q, "first")
queue.enqueue(q, "second")
println(queue.front(q))     § first
println(queue.dequeue(q))   § first
println(queue.size(q))      § 1
```

| Function | Returns | Description |
|----------|---------|-------------|
| `queue.create()` | `object` | New empty queue |
| `queue.enqueue(q, value)` | `null` | Add to back |
| `queue.dequeue(q)` | `any` | Remove from front |
| `queue.front(q)` | `any` | View front value |
| `queue.size(q)` | `int` | Number of elements |

---

## set

Unique value collection.

```versscript
import set

var s = set.create()
set.add(s, "apple")
set.add(s, "banana")
set.add(s, "apple")         § duplicate — ignored
println(set.size(s))         § 2
println(set.has(s, "apple")) § true
set.remove(s, "banana")
println(set.toArray(s))      § ["apple"]
```

| Function | Returns | Description |
|----------|---------|-------------|
| `set.create()` | `object` | New empty set |
| `set.add(s, value)` | `null` | Add value (ignored if duplicate) |
| `set.has(s, value)` | `bool` | Check membership |
| `set.remove(s, value)` | `null` | Remove value |
| `set.size(s)` | `int` | Number of elements |
| `set.toArray(s)` | `array` | Convert to array |

---

## hashmap

Key-value dictionary. Also aliased as `dict`.

```versscript
import hashmap

var m = hashmap.create()
hashmap.set(m, "name", "Alice")
hashmap.set(m, "age", 30)
println(hashmap.get(m, "name"))  § Alice
println(hashmap.keys(m))         § ["name", "age"]
println(hashmap.values(m))       § ["Alice", 30]
```

| Function | Returns | Description |
|----------|---------|-------------|
| `hashmap.create()` | `object` | New empty hashmap |
| `hashmap.set(m, key, value)` | `null` | Set key-value pair |
| `hashmap.get(m, key)` | `any` | Get value by key |
| `hashmap.keys(m)` | `array` | All keys |
| `hashmap.values(m)` | `array` | All values |

---

## graph

Node-and-edge graph structure.

```versscript
import graph

var g = graph.create()
graph.addNode(g, "A")
graph.addNode(g, "B")
graph.addEdge(g, "A", "B")
```

| Function | Returns | Description |
|----------|---------|-------------|
| `graph.create()` | `object` | New empty graph |
| `graph.addNode(g, id)` | `null` | Add node |
| `graph.addEdge(g, from, to)` | `null` | Add edge between nodes |

---

## tree

Hierarchical tree structure.

```versscript
import tree

var t = tree.create("root")
tree.addChild(t, "root", "child1")
tree.addChild(t, "root", "child2")
tree.addChild(t, "child1", "leaf")
```

| Function | Returns | Description |
|----------|---------|-------------|
| `tree.create(rootValue)` | `object` | New tree with root |
| `tree.addChild(t, parent, child)` | `null` | Add child to node |

---

## heap

Priority queue / min-heap. Also aliased as `priorityqueue`.

```versscript
import heap

var h = heap.create()
heap.push(h, 10)
heap.push(h, 5)
heap.push(h, 20)
println(heap.pop(h))  § 5 (smallest)
println(heap.pop(h))  § 10
```

| Function | Returns | Description |
|----------|---------|-------------|
| `heap.create()` | `object` | New empty min-heap |
| `heap.push(h, value)` | `null` | Insert value |
| `heap.pop(h)` | `any` | Remove and return smallest value |
