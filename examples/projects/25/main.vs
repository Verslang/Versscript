<settings: commentMode=javascript>
// Project 25: Task Scheduler
import time
import json
import file
import string as str
import math

var tasksFile = "scheduled.json"

func loadTasks() {
    if (file.exists(tasksFile)) { return json.parse(file.read(tasksFile)) }
    return []
}

func saveTasks(tasks) { file.write(tasksFile, json.stringify(tasks, 2)) }

func parseTime(timeStr) {
    var parts = str.split(timeStr, ":")
    return { hours: toNumber(parts[0]), minutes: toNumber(parts[1]) }
}

func currentTime() {
    return time.format(time.now(), "HH:mm")
}

func runTask(task) {
    println("[" + currentTime() + "] Running: " + task.name)
    if (task.type == "command") {
        println("  > " + task.action)
    } else if (task.type == "script") {
        println("  > Executing: " + task.action)
    } else if (task.type == "message") {
        println("  📢 " + task.action)
    }
    println("  ✅ Complete")
}

println("=== Task Scheduler ===")
println("")
println("Modes:")
println("  1. Add task")
println("  2. List tasks")
println("  3. Run scheduler (daemon)")
println("  4. Run once now")
println("  5. Remove task")
println("")

var tasks = loadTasks()

forever {
    var choice = prompt("scheduler> ")

    if (choice == "exit" || choice == "quit") { break }

    else if (choice == "1" || choice == "add") {
        var name = prompt("Task name: ")
        var schedTime = prompt("Time (HH:MM): ")
        var type = prompt("Type (command/script/message): ")
        var action = prompt("Action: ")
        var repeat = prompt("Repeat daily? (y/n): ") == "y"

        tasks = tasks.concat([{
            name: name,
            time: schedTime,
            type: type,
            action: action,
            repeat: repeat,
            enabled: true
        }])
        saveTasks(tasks)
        println("Task '" + name + "' scheduled for " + schedTime)
    }

    else if (choice == "2" || choice == "list") {
        if (length(tasks) == 0) { println("No tasks scheduled.") }
        else {
            println("")
            println(string.padEnd("#", 4) + string.padEnd("Name", 20) + string.padEnd("Time", 8) + string.padEnd("Type", 10) + string.padEnd("Repeat", 8) + "Action")
            println(str.repeat("-", 70))
            for (var i = 0; i < length(tasks); i++) {
                var t = tasks[i]
                var status = t.enabled ? "✅" : "❌"
                println(string.padEnd(toString(i + 1), 4) + string.padEnd(t.name, 20) + string.padEnd(t.time, 8) + string.padEnd(t.type, 10) + string.padEnd(t.repeat ? "Yes" : "No", 8) + t.action)
            }
            println("")
        }
    }

    else if (choice == "3" || choice == "run") {
        println("Scheduler running. Checking every 30 seconds. Ctrl+C to stop.")
        var executed = {}
        forever {
            var now = currentTime()
            for (var i = 0; i < length(tasks); i++) {
                var t = tasks[i]
                if (t.enabled && t.time == now && executed[t.name] != now) {
                    runTask(t)
                    executed[t.name] = now
                    if (!t.repeat) {
                        tasks[i].enabled = false
                        saveTasks(tasks)
                    }
                }
            }
            time.sleep(30000)
        }
    }

    else if (choice == "4" || choice == "now") {
        println("Running all enabled tasks now:")
        foreach (t in tasks) {
            if (t.enabled) { runTask(t) }
        }
    }

    else if (choice == "5" || choice == "remove") {
        var idx = toNumber(prompt("Task number to remove: ")) - 1
        if (idx >= 0 && idx < length(tasks)) {
            println("Removed: " + tasks[idx].name)
            var newTasks = []
            for (var i = 0; i < length(tasks); i++) {
                if (i != idx) { newTasks = newTasks.concat([tasks[i]]) }
            }
            tasks = newTasks
            saveTasks(tasks)
        }
    }
}
