<settings: commentMode=javascript>
// Project 35: File Watcher
import file
import time
import json
import string as str

var watchDir = "."
var interval = 2000
var snapshots = {}
var rules = []
var logFile = "watcher.log"

func getSnapshot(dir) {
    var snap = {}
    var items = file.list(dir)
    foreach (item in items) {
        var path = dir + "/" + item
        try {
            var info = file.stat(path)
            snap[path] = { size: info.size, modified: info.modified }
        } catch(e) {}
    }
    return snap
}

func log(msg) {
    var ts = time.format(time.now(), "HH:mm:ss")
    var line = "[" + ts + "] " + msg
    println(line)
    file.append(logFile, line + "\n")
}

func addRule(pattern, action) {
    rules = rules.concat([{ pattern: pattern, action: action }])
    println("Rule added: " + pattern + " → " + action)
}

func matchRule(filename) {
    foreach (rule in rules) {
        if (str.includes(filename, rule.pattern)) {
            return rule
        }
    }
    return null
}

func compareSnapshots(oldSnap, newSnap) {
    var changes = []
    var oldKeys = object.keys(oldSnap)
    var newKeys = object.keys(newSnap)

    // Check for new and modified files
    foreach (key in newKeys) {
        if (oldSnap[key] == null) {
            changes = changes.concat([{ type: "created", path: key }])
        } else if (oldSnap[key].modified != newSnap[key].modified) {
            changes = changes.concat([{ type: "modified", path: key }])
        } else if (oldSnap[key].size != newSnap[key].size) {
            changes = changes.concat([{ type: "modified", path: key }])
        }
    }

    // Check for deleted files
    foreach (key in oldKeys) {
        if (newSnap[key] == null) {
            changes = changes.concat([{ type: "deleted", path: key }])
        }
    }
    return changes
}

func handleChanges(changes) {
    foreach (change in changes) {
        var icon = "?"
        if (change.type == "created") { icon = "+" }
        else if (change.type == "modified") { icon = "~" }
        else if (change.type == "deleted") { icon = "-" }

        log("[" + icon + "] " + change.type + ": " + change.path)

        var rule = matchRule(change.path)
        if (rule != null) {
            log("  → Rule matched: " + rule.action)
        }
    }
}

println("=== File Watcher ===")
println("Monitor directory changes in real-time.")
println("")
println("Commands:")
println("  watch <dir>       Set watch directory")
println("  rule <pat> <act>  Add a pattern rule")
println("  start             Start watching")
println("  status            Show current config")
println("  help              Show commands")
println("")

forever {
    var input = prompt("watcher> ")
    var parts = str.split(input, " ")
    var cmd = parts[0]

    if (cmd == "exit") { break }
    else if (cmd == "watch") {
        watchDir = parts[1]
        println("Watch directory: " + watchDir)
    }
    else if (cmd == "rule") {
        addRule(parts[1], str.join(parts.slice(2), " "))
    }
    else if (cmd == "interval") {
        interval = toNumber(parts[1])
        println("Interval: " + toString(interval) + "ms")
    }
    else if (cmd == "status") {
        println("  Directory: " + watchDir)
        println("  Interval:  " + toString(interval) + "ms")
        println("  Rules:     " + toString(length(rules)))
        foreach (r in rules) {
            println("    " + r.pattern + " → " + r.action)
        }
    }
    else if (cmd == "start") {
        println("Watching " + watchDir + " (Ctrl+C to stop)...")
        snapshots = getSnapshot(watchDir)
        var count = 0
        forever {
            time.sleep(interval)
            var newSnap = getSnapshot(watchDir)
            var changes = compareSnapshots(snapshots, newSnap)
            if (length(changes) > 0) {
                handleChanges(changes)
                count = count + length(changes)
            }
            snapshots = newSnap
        }
    }
    else if (cmd == "scan") {
        var snap = getSnapshot(watchDir)
        var keys = object.keys(snap)
        println("Files in " + watchDir + ": " + toString(length(keys)))
        foreach (k in keys) {
            println("  " + k + " (" + toString(snap[k].size) + " bytes)")
        }
    }
}
