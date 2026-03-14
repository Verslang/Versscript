// @versscript:collections - Data Structure Module
// Written entirely in Versscript - no C++ needed!

<settings: commentMode=javascript>

// ===== Stack =====

exports.createStack = func() {
    var data = []
    return {
        push: func(val) { data.push(val) },
        pop: func() { return data.pop() },
        peek: func() { return data[data.length() - 1] },
        size: func() { return data.length() },
        isEmpty: func() { return data.length() == 0 },
        toArray: func() { return data }
    }
}

// ===== Queue =====

exports.createQueue = func() {
    var data = []
    return {
        enqueue: func(val) { data.push(val) },
        dequeue: func() { return data.shift() },
        front: func() { return data[0] },
        size: func() { return data.length() },
        isEmpty: func() { return data.length() == 0 },
        toArray: func() { return data }
    }
}

// ===== LinkedList =====

exports.createLinkedList = func() {
    var head = null
    var length = 0

    var makeNode = func(val) {
        return {value: val, next: null}
    }

    return {
        add: func(val) {
            var node = makeNode(val)
            if (head == null) {
                head = node
            } else {
                var current = head
                while (current.next != null) {
                    current = current.next
                }
                current.next = node
            }
            length = length + 1
        },
        size: func() { return length },
        toArray: func() {
            var result = []
            var current = head
            while (current != null) {
                result.push(current.value)
                current = current.next
            }
            return result
        }
    }
}

// ===== HashMap =====

exports.createHashMap = func() {
    var data = {}
    var count = 0
    return {
        set: func(key, val) {
            if (!hasProperty(data, toString(key))) { count = count + 1 }
            data[toString(key)] = val
        },
        get: func(key) { return data[toString(key)] },
        has: func(key) { return hasProperty(data, toString(key)) },
        delete: func(key) {
            if (hasProperty(data, toString(key))) {
                deleteProperty(data, toString(key))
                count = count - 1
                return true
            }
            return false
        },
        size: func() { return count },
        keys: func() { return keys(data) },
        values: func() { return values(data) },
        entries: func() { return entries(data) }
    }
}

exports.version = "1.0.0"
exports.name = "collections"
