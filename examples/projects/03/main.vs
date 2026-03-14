<settings: commentMode=javascript>

// Project 03: Todo List (CLI)
// Persistent todo list with file storage

import file
import json

var todoFile = "todos.json"
var todos = []

// Load existing todos
if (file.exists(todoFile)) {
    todos = json.parse(file.read(todoFile))
}

func save() {
    file.write(todoFile, json.stringify(todos, 2))
}

func showTodos() {
    if (length(todos) == 0) {
        println("  No todos yet! Add one with 'add <task>'")
        return null
    }
    foreach (todo in todos) {
        var status = todo.done ? "[x]" : "[ ]"
        println("  " + status + " " + toString(todo.id) + ". " + todo.text)
    }
}

func addTodo(text) {
    var id = length(todos) + 1
    todos.push({id: id, text: text, done: false})
    save()
    println("  Added: " + text)
}

func doneTodo(id) {
    foreach (todo in todos) {
        if (todo.id == id) {
            todo.done = true
            save()
            println("  Completed: " + todo.text)
            return null
        }
    }
    println("  Todo #" + toString(id) + " not found")
}

func removeTodo(id) {
    var newTodos = []
    foreach (todo in todos) {
        if (todo.id != id) {
            newTodos.push(todo)
        }
    }
    todos = newTodos
    save()
    println("  Removed todo #" + toString(id))
}

// Main loop
println("=== Todo List ===")
println("Commands: list, add <task>, done <id>, remove <id>, quit")
println("")

forever {
    var cmd = input("> ")
    if (cmd == "quit" or cmd == "exit") {
        break
    } elseif (cmd == "list") {
        showTodos()
    } elseif (string.startsWith(cmd, "add ")) {
        addTodo(string.trim(cmd.substring(4)))
    } elseif (string.startsWith(cmd, "done ")) {
        doneTodo(toInt(cmd.substring(5)))
    } elseif (string.startsWith(cmd, "remove ")) {
        removeTodo(toInt(cmd.substring(7)))
    } else {
        println("  Unknown command. Try: list, add, done, remove, quit")
    }
}
